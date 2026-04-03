#pragma once
#include "inverted_index.h"
#include "max_heap.h"
#include <string>
#include <vector>
#include <cmath>

// ── SearchResult ──────────────────────────────────────────────────────────────
struct SearchResult {
    uint32_t    doc_id;
    double      score;
    std::string title;
    std::string snippet;     // 200-char context window around first match
    std::vector<uint32_t> match_positions; // for highlighting

    // Comparator: lower score = lower priority (for max-heap).
    bool operator<(const SearchResult& o) const { return score < o.score; }
    bool operator>(const SearchResult& o) const { return score > o.score; }
};

// ── BM25Ranker ────────────────────────────────────────────────────────────────
// Implements the Okapi BM25 formula:
//
//   score(D, Q) = Σ_{t∈Q} IDF(t) × [TF(t,D) × (k1+1)] / [TF(t,D) + k1×(1-b+b×|D|/avgdl)]
//
// Parameters follow Elasticsearch defaults: k1=1.2, b=0.75.
class BM25Ranker {
public:
    // k1 and b are configurable; defaults match Elasticsearch.
    explicit BM25Ranker(const InvertedIndex& index,
                        double k1 = 1.2,
                        double b  = 0.75);

    // Return top-K results for the query terms.
    DynamicArray<SearchResult> search(const std::vector<std::string>& query_terms,
                                      size_t top_k = 10) const;

    // IDF for a single term: log((N - df + 0.5) / (df + 0.5) + 1)
    double idf(const std::string& term) const;

private:
    const InvertedIndex& index_;
    double k1_;
    double b_;

    // Build snippet: 200-char window centred on first match position.
    static std::string make_snippet(const std::string& body,
                                    const std::vector<uint32_t>& positions,
                                    size_t window = 200);

    // Accumulate BM25 scores into a flat score array indexed by doc_id.
    void accumulate_scores(const std::string& term,
                           double* scores,
                           uint32_t n_docs) const;
};