#include "query_processor.h"
#include <cstdlib>
#include <stdexcept>
#include <sstream>
#include <iostream>
#include <algorithm>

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

std::vector<std::string> QueryProcessor::apply_typo_tolerance(const std::vector<std::string>& terms,
                                                              std::string* corrected_query) const {
    std::vector<std::string> resolved = terms;
    bool changed = false;

    for (size_t i = 0; i < resolved.size(); ++i) {
        if (index_.find(resolved[i])) continue;

        std::string corrected = find_typo_correction(resolved[i]);
        if (!corrected.empty() && corrected != resolved[i]) {
            resolved[i] = corrected;
            changed = true;
        }
    }

    if (!changed) return terms;
    std::ostringstream suggestion;
    for (size_t i = 0; i < resolved.size(); ++i) {
        if (i) suggestion << ' ';
        suggestion << resolved[i];
    }
    if (corrected_query) *corrected_query = suggestion.str();
    return resolved;
}

std::string QueryProcessor::find_typo_correction(const std::string& term) const {
    if (term.size() < 3) return {};

    size_t max_distance = term.size() >= 7 ? 2 : 1;
    std::string best_term;
    size_t best_distance = max_distance + 1;
    uint32_t best_df = 0;
    bool best_same_initial = false;

    index_.prefix_walk("", [&](const char* candidate, const PostingList& posting) {
        std::string candidate_term(candidate);
        if (candidate_term == term) {
            best_term = candidate_term;
            best_distance = 0;
            best_df = static_cast<uint32_t>(posting.length());
            best_same_initial = true;
            return;
        }

        if (candidate_term.size() > term.size() + max_distance ||
            term.size() > candidate_term.size() + max_distance) {
            return;
        }

        size_t distance = damerau_levenshtein_bounded(term, candidate_term, max_distance);
        if (distance > max_distance) return;

        uint32_t df = static_cast<uint32_t>(posting.length());
        bool same_initial = !term.empty() && !candidate_term.empty() && term[0] == candidate_term[0];

        bool better = false;
        if (distance < best_distance) better = true;
        else if (distance == best_distance && same_initial && !best_same_initial) better = true;
        else if (distance == best_distance && same_initial == best_same_initial && df > best_df) better = true;
        else if (distance == best_distance && same_initial == best_same_initial &&
                 df == best_df && (best_term.empty() || candidate_term < best_term)) better = true;

        if (better) {
            best_distance = distance;
            best_df = df;
            best_same_initial = same_initial;
            best_term = std::move(candidate_term);
        }
    });

    return best_distance <= max_distance ? best_term : std::string{};
}

size_t QueryProcessor::damerau_levenshtein_bounded(const std::string& a,
                                                   const std::string& b,
                                                   size_t max_distance) {
    const size_t n = a.size();
    const size_t m = b.size();
    if (n > m + max_distance || m > n + max_distance) return max_distance + 1;

    std::vector<size_t> prev_prev(m + 1), prev(m + 1), cur(m + 1);
    for (size_t j = 0; j <= m; ++j) prev[j] = j;

    for (size_t i = 1; i <= n; ++i) {
        cur[0] = i;
        size_t row_min = cur[0];
        for (size_t j = 1; j <= m; ++j) {
            size_t cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            size_t deletion = prev[j] + 1;
            size_t insertion = cur[j - 1] + 1;
            size_t substitution = prev[j - 1] + cost;
            size_t best = std::min({deletion, insertion, substitution});

            if (i > 1 && j > 1 &&
                a[i - 1] == b[j - 2] &&
                a[i - 2] == b[j - 1]) {
                best = std::min(best, prev_prev[j - 2] + 1);
            }

            cur[j] = best;
            row_min = std::min(row_min, cur[j]);
        }
        if (row_min > max_distance) return max_distance + 1;
        prev_prev.swap(prev);
        prev.swap(cur);
    }

    return prev[m];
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

    std::string corrected_query;
    auto terms = apply_typo_tolerance(tokenize_for_search(effective_query), &corrected_query);
    if (terms.empty()) {
        std::cout << "No searchable terms found in query.\n";
        return {};
    }
    if (!corrected_query.empty()) {
        std::cout << "Did you mean: \"" << raw_query << "\" -> \"" << corrected_query << "\"?\n";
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
