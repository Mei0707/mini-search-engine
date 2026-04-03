#include "bm25.h"
#include <cmath>
#include <cstring>
#include <algorithm>

BM25Ranker::BM25Ranker(const InvertedIndex& index, double k1, double b)
    : index_(index), k1_(k1), b_(b) {}

double BM25Ranker::idf(const std::string& term) const {
    uint32_t N  = index_.doc_count();
    uint32_t df = index_.document_frequency(term);
    if (df == 0) return 0.0;
    // Robertson IDF with smoothing to avoid negative values.
    return std::log((N - df + 0.5) / (df + 0.5) + 1.0);
}

void BM25Ranker::accumulate_scores(const std::string& term,
                                   double* scores,
                                   uint32_t n_docs) const {
    const PostingList* pl = index_.find(term);
    if (!pl) return;

    double   term_idf = idf(term);
    double   avgdl    = index_.avg_doc_length();

    for (auto it = pl->begin(); it.valid(); it.next()) {
        uint32_t doc_id = it.doc_id();
        if (doc_id >= n_docs) continue;

        double   tf      = (double)it.freq();
        uint32_t doc_len = index_.get_doc(doc_id).token_count;

        // BM25 TF component with length normalization.
        double tf_norm = tf * (k1_ + 1.0)
                       / (tf + k1_ * (1.0 - b_ + b_ * doc_len / avgdl));

        scores[doc_id] += term_idf * tf_norm;
    }
}

// ── search ────────────────────────────────────────────────────────────────────
DynamicArray<SearchResult> BM25Ranker::search(const std::vector<std::string>& query_terms,
                                               size_t top_k) const {
    uint32_t n_docs = index_.doc_count();
    if (n_docs == 0 || query_terms.empty()) return {};

    // Flat score array on the heap — avoids dynamic allocation per term.
    double* scores = new double[n_docs]();
    memset(scores, 0, sizeof(double) * n_docs);

    for (const auto& term : query_terms)
        accumulate_scores(term, scores, n_docs);

    // Use a fixed-size min-heap of capacity top_k to extract top-K efficiently.
    // We maintain a min-heap so we can evict the smallest score cheaply.
    MaxHeap<SearchResult, std::greater<SearchResult>> min_heap;

    for (uint32_t i = 0; i < n_docs; ++i) {
        if (scores[i] <= 0.0) continue;

        SearchResult sr;
        sr.doc_id = i;
        sr.score  = scores[i];
        sr.title  = index_.get_doc(i).title;

        // Collect match positions from each query term's posting list.
        for (const auto& term : query_terms) {
            const PostingList* pl = index_.find(term);
            if (!pl) continue;
            for (auto it = pl->begin(); it.valid(); it.next()) {
                if (it.doc_id() == i) {
                    for (uint32_t p = 0; p < it.pos_count(); ++p)
                        sr.match_positions.push_back(it.positions()[p]);
                    break;
                }
            }
        }
        std::sort(sr.match_positions.begin(), sr.match_positions.end());
        sr.snippet = make_snippet(index_.get_doc(i).body, sr.match_positions);

        if (min_heap.size() < top_k) {
            min_heap.push(std::move(sr));
        } else if (sr.score > min_heap.top().score) {
            min_heap.pop();
            min_heap.push(std::move(sr));
        }
    }

    delete[] scores;

    // Drain the min-heap into a result array (results come out ascending; we reverse).
    DynamicArray<SearchResult> results;
    while (!min_heap.empty()) {
        results.push_back(min_heap.top());
        min_heap.pop();
    }
    // Reverse so index 0 = best score
    size_t lo = 0, hi = results.size();
    while (lo < hi) {
        --hi;
        SearchResult tmp = std::move(results[lo]);
        results[lo]      = std::move(results[hi]);
        results[hi]      = std::move(tmp);
        ++lo;
    }
    return results;
}

// ── make_snippet ──────────────────────────────────────────────────────────────
std::string BM25Ranker::make_snippet(const std::string& body,
                                     const std::vector<uint32_t>& positions,
                                     size_t window) {
    if (body.empty()) return {};
    size_t centre = positions.empty() ? 0 : positions[0];
    size_t half   = window / 2;
    size_t start  = centre > half ? centre - half : 0;
    size_t end    = std::min(start + window, body.size());
    start         = start > 0 ? start : 0; // re-anchor after clamp
    std::string snippet = (start > 0 ? "…" : "") + body.substr(start, end - start)
                        + (end < body.size() ? "…" : "");
    return snippet;
}