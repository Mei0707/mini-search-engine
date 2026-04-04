#include "inverted_index.h"
#include "bm25.h"
#include "query_processor.h"
#include "renderer.h"

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <iostream>
#include <vector>
#include <chrono>
#include <algorithm>

// ── Wikipedia TSV loader ───────────────────────────────────────────────────────
// Expects tab-separated rows: <title>\t<body>
// Supports an optional doc_limit to index a subset of the corpus.
static void load_tsv(InvertedIndex& index, const std::string& path,
                     size_t doc_limit = SIZE_MAX) {
    std::ifstream fin(path);
    if (!fin.is_open()) {
        fprintf(stderr, "Error: cannot open file '%s'\n", path.c_str());
        std::exit(1);
    }

    auto t0 = std::chrono::steady_clock::now();
    size_t count = 0;
    std::string line;
    while (std::getline(fin, line) && count < doc_limit) {
        size_t tab = line.find('\t');
        if (tab == std::string::npos) continue;
        std::string title = line.substr(0, tab);
        std::string body  = line.substr(tab + 1);
        index.add_document(title, body);
        ++count;
        if (count % 10000 == 0) {
            printf("\r  Indexed %zu documents…", count);
            fflush(stdout);
        }
    }
    auto t1 = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(t1 - t0).count();
    printf("\r  Indexed %zu documents in %.2f seconds.\n", count, elapsed);
}

// ── REPL ──────────────────────────────────────────────────────────────────────
static void run_repl(QueryProcessor& processor,
                     const InvertedIndex& index,
                     const Renderer& renderer) {
    renderer.render_help();

    std::string line;
    while (true) {
        printf("%ssearch> %s", "\033[36m", "\033[0m");
        fflush(stdout);
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) continue;

        if (line == "/exit" || line == "/quit") {
            printf("Goodbye!\n");
            break;
        }

        if (line == "/help") {
            renderer.render_help();
            continue;
        }

        if (line.substr(0, 8) == "/suggest" && line.size() > 9) {
            std::string prefix = line.substr(9);
            while (!prefix.empty() && prefix.front() == ' ') prefix.erase(0, 1);

            Tokenizer tok;
            auto tokens = tok.tokenize_query(prefix);
            if (tokens.empty()) { printf("Usage: /suggest <prefix>\n"); continue; }

            std::string normalized_prefix = tokens[tokens.size() - 1].term;
            std::vector<std::pair<std::string, uint32_t>> suggestions;
            index.prefix_walk(normalized_prefix, [&](const char* term, const PostingList& posting) {
                suggestions.push_back({term, static_cast<uint32_t>(posting.length())});
            });

            std::sort(suggestions.begin(), suggestions.end(),
                      [](const auto& a, const auto& b) {
                          if (a.second != b.second) return a.second > b.second;
                          return a.first < b.first;
                      });
            if (suggestions.size() > 5) suggestions.resize(5);

            renderer.render_suggestions(normalized_prefix, suggestions);
            continue;
        }

        if (line == "/stats") {
            renderer.render_stats(index.doc_count(),
                                  index.doc_count(),  // trie term_count not exposed here
                                  index.avg_doc_length());
            continue;
        }

        if (line.substr(0, 3) == "/tf" && line.size() > 4) {
            // /tf <term> <doc_id>
            std::istringstream ss(line.substr(4));
            std::string term; uint32_t doc_id = 0;
            ss >> term >> doc_id;
            if (term.empty()) { printf("Usage: /tf <term> <doc_id>\n"); continue; }
            const PostingList* pl = index.find(term);
            uint32_t freq = 0;
            if (pl) {
                for (auto it = pl->begin(); it.valid(); it.next())
                    if (it.doc_id() == doc_id) { freq = it.freq(); break; }
            }
            renderer.render_tf(term, doc_id, freq);
            continue;
        }

        if (line.substr(0, 3) == "/df" && line.size() > 4) {
            // /df <term>
            std::string term = line.substr(4);
            while (!term.empty() && term.front() == ' ') term.erase(0, 1);
            uint32_t df = index.document_frequency(term);
            renderer.render_df(term, df, index.doc_count());
            continue;
        }

        // Default: treat the whole line as a search query (with or without /search prefix)
        std::string query = line;
        if (line.substr(0, 7) == "/search") query = line.size() > 8 ? line.substr(8) : "";
        if (query.empty()) { printf("Usage: /search <query>\n"); continue; }

        auto t0      = std::chrono::steady_clock::now();
        auto results = processor.process(query);
        auto t1      = std::chrono::steady_clock::now();
        double ms    = std::chrono::duration<double, std::milli>(t1 - t0).count();

        // Collect query terms for highlighting
        Tokenizer tok;
        auto tokens = tok.tokenize_query(query);
        std::vector<std::string> terms;
        for (size_t i = 0; i < tokens.size(); ++i) terms.push_back(tokens[i].term);

        renderer.render_results(results, terms);
        printf("  %.2f ms\n", ms);
    }
}

// ── main ──────────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    printf("\033[1m\033[36m");
    printf("┌─────────────────────────────────────────────┐\n");
    printf("│   Mini Search Engine — BM25 + AI Rewriting  │\n");
    printf("│   Quinn | Northeastern University, M.S. CS   │\n");
    printf("└─────────────────────────────────────────────┘\n");
    printf("\033[0m");

    // ── Parse arguments ──────────────────────────────────────────────────────
    std::string  data_file;
    size_t       doc_limit  = SIZE_MAX;
    bool         use_ai     = false;
    size_t       top_k      = 10;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--data") == 0 && i + 1 < argc)
            data_file = argv[++i];
        else if (strcmp(argv[i], "--limit") == 0 && i + 1 < argc)
            doc_limit = (size_t)atoi(argv[++i]);
        else if (strcmp(argv[i], "--ai") == 0)
            use_ai = true;
        else if (strcmp(argv[i], "--top-k") == 0 && i + 1 < argc)
            top_k = (size_t)atoi(argv[++i]);
        else if (strcmp(argv[i], "--help") == 0) {
            printf("Usage: search_engine [--data <file.tsv>] [--limit N] [--ai] [--top-k K]\n");
            return 0;
        }
    }

    // ── Build index ──────────────────────────────────────────────────────────
    InvertedIndex index;

    if (data_file.empty()) {
        printf("No --data file provided. Loading demo documents.\n\n");
        // Demo corpus
        index.add_document("Okapi BM25",
            "BM25 is a bag-of-words retrieval function that ranks documents based on "
            "the query terms appearing in each document, regardless of their proximity. "
            "It uses term frequency, inverse document frequency, and document length normalization.");
        index.add_document("Inverted Index",
            "An inverted index is a data structure used to map content to its location in a database "
            "file or document. It is the most popular data structure used in document retrieval systems.");
        index.add_document("Trie Data Structure",
            "A trie is a tree-like data structure whose nodes store the letters of an alphabet. "
            "By traversing from the root to a particular node, one can build up an associated string.");
        index.add_document("C++ Memory Management",
            "Dynamic memory allocation in C++ is performed using new and delete operators. "
            "Understanding the heap, stack, and cache-friendly memory layout is essential for "
            "high-performance systems programming.");
        index.add_document("Information Retrieval",
            "Information retrieval is the process of obtaining information system resources relevant "
            "to an information need from a collection of resources. Searches can be based on metadata "
            "or full-text indexing.");
        index.add_document("Wikipedia Summary Dataset",
            "The Wikipedia Summary Dataset contains over 300,000 article summaries scraped from "
            "Wikipedia. Each record contains an article title and its introductory paragraph, "
            "making it ideal for benchmarking search engines.");
        printf("Demo corpus loaded (%u documents).\n\n", index.doc_count());
    } else {
        printf("Loading corpus from '%s'", data_file.c_str());
        if (doc_limit != SIZE_MAX) printf(" (limit: %zu)", doc_limit);
        printf("…\n");
        load_tsv(index, data_file, doc_limit);
    }

    index.print_stats();
    printf("\n");

    // ── Build ranker + query processor ──────────────────────────────────────
    BM25Ranker ranker(index);

    QueryProcessor::Config cfg;
    cfg.use_ai_rewrite = use_ai;
    cfg.top_k          = top_k;

    QueryProcessor processor(index, ranker, cfg);
    Renderer       renderer(true);

    // ── REPL ────────────────────────────────────────────────────────────────
    run_repl(processor, index, renderer);
    return 0;
}
