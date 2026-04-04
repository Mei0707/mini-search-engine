#pragma once
#include "bm25.h"
#include "tokenizer.h"
#include <string>
#include <vector>

// ── QueryProcessor ─────────────────────────────────────────────────────────────
// Sits in front of BM25Ranker.
// Pipeline:
//   raw_query → [GPT-4 rewrite] → tokenize → BM25Ranker::search → results
//
// GPT-4 rewriting is optional; compiled in only when HAVE_CURL is defined.
// Falls back gracefully to direct BM25 retrieval if the API is unavailable.
class QueryProcessor {
public:
    struct Config {
        bool        use_ai_rewrite;
        std::string openai_api_key;
        std::string model;
        double      temperature;
        size_t      top_k;

        Config()
            : use_ai_rewrite(false),
              model("gpt-4o-mini"),
              temperature(0.0),
              top_k(10) {}
    };

    QueryProcessor(const InvertedIndex& index,
                   const BM25Ranker&    ranker,
                   Config               cfg = Config());

    // Process a raw query string, returning top-K ranked results.
    DynamicArray<SearchResult> process(const std::string& raw_query) const;

    // Expose the AI-rewritten version of a query (empty string if AI disabled).
    std::string rewrite_query(const std::string& raw_query) const;

    const Config& config() const { return cfg_; }

private:
    const InvertedIndex& index_;
    const BM25Ranker&    ranker_;
    Config               cfg_;
    Tokenizer            tokenizer_;

    std::vector<std::string> tokenize_for_search(const std::string& query) const;
    std::vector<std::string> apply_typo_tolerance(const std::vector<std::string>& terms,
                                                  std::string* corrected_query = nullptr) const;
    std::string find_typo_correction(const std::string& term) const;
    static size_t damerau_levenshtein_bounded(const std::string& a,
                                              const std::string& b,
                                              size_t max_distance);

#ifdef HAVE_CURL
    std::string call_openai(const std::string& prompt) const;
#endif
};
