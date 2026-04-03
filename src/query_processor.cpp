#include "query_processor.h"
#include <cstdlib>
#include <stdexcept>
#include <sstream>
#include <iostream>

#ifdef HAVE_CURL
#include <curl/curl.h>
// ── libcurl write callback ─────────────────────────────────────────────────
static size_t curl_write_cb(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t real = size * nmemb;
    static_cast<std::string*>(userp)->append(static_cast<char*>(contents), real);
    return real;
}
#endif

QueryProcessor::QueryProcessor(const InvertedIndex& index,
                               const BM25Ranker&    ranker,
                               Config               cfg)
    : index_(index), ranker_(ranker), cfg_(std::move(cfg)) {
    // If API key not set in config, try env.
    if (cfg_.use_ai_rewrite && cfg_.openai_api_key.empty()) {
        const char* env_key = std::getenv("OPENAI_API_KEY");
        if (env_key) cfg_.openai_api_key = env_key;
        else {
            std::cerr << "[QueryProcessor] OPENAI_API_KEY not set; "
                         "falling back to direct BM25 retrieval.\n";
            cfg_.use_ai_rewrite = false;
        }
    }
}

// ── tokenize_for_search ───────────────────────────────────────────────────────
std::vector<std::string> QueryProcessor::tokenize_for_search(const std::string& query) const {
    auto tokens = tokenizer_.tokenize_query(query);
    std::vector<std::string> terms;
    terms.reserve(tokens.size());
    for (size_t i = 0; i < tokens.size(); ++i)
        terms.push_back(tokens[i].term);
    return terms;
}

// ── rewrite_query ─────────────────────────────────────────────────────────────
std::string QueryProcessor::rewrite_query(const std::string& raw_query) const {
#ifdef HAVE_CURL
    if (!cfg_.use_ai_rewrite) return {};
    try {
        return call_openai(raw_query);
    } catch (const std::exception& e) {
        std::cerr << "[QueryProcessor] GPT-4 rewrite failed: " << e.what()
                  << ". Falling back to direct retrieval.\n";
        return {};
    }
#else
    (void)raw_query;
    return {};
#endif
}

// ── process ───────────────────────────────────────────────────────────────────
DynamicArray<SearchResult> QueryProcessor::process(const std::string& raw_query) const {
    std::string effective_query = raw_query;

    if (cfg_.use_ai_rewrite) {
        std::string rewritten = rewrite_query(raw_query);
        if (!rewritten.empty()) {
            std::cout << "[AI rewrite] \"" << raw_query
                      << "\" → \"" << rewritten << "\"\n";
            effective_query = rewritten;
        }
    }

    auto terms = tokenize_for_search(effective_query);
    if (terms.empty()) {
        std::cout << "No searchable terms found in query.\n";
        return {};
    }
    return ranker_.search(terms, cfg_.top_k);
}

// ── call_openai ───────────────────────────────────────────────────────────────
#ifdef HAVE_CURL
std::string QueryProcessor::call_openai(const std::string& raw_query) const {
    CURL* curl = curl_easy_init();
    if (!curl) throw std::runtime_error("curl_easy_init failed");

    // Build JSON payload
    std::string prompt =
        "You are a query expansion assistant for a keyword search engine. "
        "Given the user's query, correct spelling errors, expand abbreviations, "
        "and rephrase natural language questions as a concise list of search keywords. "
        "Return ONLY the rewritten keywords, nothing else.\n\nQuery: " + raw_query;

    std::ostringstream body_ss;
    body_ss << "{\"model\":\"" << cfg_.model << "\","
            << "\"temperature\":" << cfg_.temperature << ","
            << "\"messages\":[{\"role\":\"user\",\"content\":\""
            << prompt
            << "\"}]}";
    std::string body = body_ss.str();

    std::string response_buf;
    struct curl_slist* headers = nullptr;
    std::string auth_header    = "Authorization: Bearer " + cfg_.openai_api_key;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, auth_header.c_str());

    curl_easy_setopt(curl, CURLOPT_URL, "https://api.openai.com/v1/chat/completions");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curl_write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_buf);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);

    CURLcode rc = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (rc != CURLE_OK) throw std::runtime_error(curl_easy_strerror(rc));

    // Parse the "content" field from the JSON response (no external JSON lib needed).
    auto pos = response_buf.find("\"content\":");
    if (pos == std::string::npos) throw std::runtime_error("unexpected API response");
    pos += 10;
    while (pos < response_buf.size() && response_buf[pos] != '"') ++pos;
    ++pos; // skip opening quote
    std::string content;
    for (; pos < response_buf.size() && response_buf[pos] != '"'; ++pos) {
        if (response_buf[pos] == '\\' && pos + 1 < response_buf.size()) {
            ++pos;
            if (response_buf[pos] == 'n') content += '\n';
            else content += response_buf[pos];
        } else {
            content += response_buf[pos];
        }
    }
    return content;
}
#endif