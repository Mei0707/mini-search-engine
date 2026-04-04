#include "inverted_index.h"
#include "bm25.h"
#include <cassert>
#include <cstdio>
#include <cmath>

static int pass = 0, fail = 0;
#define ASSERT(cond, msg) \
    do { if (cond) { ++pass; printf("  PASS  %s\n", msg); } \
         else      { ++fail; printf("  FAIL  %s  [line %d]\n", msg, __LINE__); } } while(0)

int main() {
    printf("=== BM25 Ranker Tests ===\n");

    InvertedIndex idx;
    idx.add_document("C++ Systems",
        "C++ is a systems programming language that gives fine-grained control over memory.");
    idx.add_document("Python Scripting",
        "Python is an interpreted high-level programming language for general-purpose programming.");
    idx.add_document("Memory Management",
        "Memory management in C++ requires careful attention to heap allocation and deallocation.");
    idx.add_document("Search Engines",
        "A search engine indexes documents and retrieves the most relevant results for a query.");
    idx.add_document("BM25 Algorithm",
        "BM25 is a ranking function used by search engines to estimate the relevance of documents.");

    BM25Ranker ranker(idx);

    // ── IDF sanity ────────────────────────────────────────────────────────────
    // "memory" appears in docs 0 and 2; its IDF should be positive.
    double idf_memory = ranker.idf("memory");
    ASSERT(idf_memory > 0.0, "IDF for term 'memory' is positive");

    // A term not in the index should have IDF 0.
    double idf_missing = ranker.idf("zzz_missing_zzz");
    ASSERT(idf_missing == 0.0, "IDF for missing term is 0");

    // ── Search results ordering ───────────────────────────────────────────────
    auto results = ranker.search({"bm25", "search", "rank"}, 3);
    ASSERT(results.size() > 0, "search returns at least one result");

    // The BM25 document should rank highly for 'bm25'.
    bool bm25_doc_in_top3 = false;
    for (size_t i = 0; i < results.size(); ++i) {
        if (results[i].title == "BM25 Algorithm") { bm25_doc_in_top3 = true; break; }
    }
    ASSERT(bm25_doc_in_top3, "BM25 Algorithm doc appears in top-3 for 'bm25 search rank'");

    // Scores should be in descending order.
    bool descending = true;
    for (size_t i = 1; i < results.size(); ++i)
        if (results[i].score > results[i-1].score) { descending = false; break; }
    ASSERT(descending, "results are in descending score order");

    // ── Empty query ───────────────────────────────────────────────────────────
    auto empty = ranker.search({}, 10);
    ASSERT(empty.empty(), "empty query returns no results");

    // ── top_k respected ───────────────────────────────────────────────────────
    auto top2 = ranker.search({"programming", "language"}, 2);
    ASSERT(top2.size() <= 2, "top-2 search returns at most 2 results");

    printf("\n%d passed, %d failed.\n", pass, fail);
    return fail ? 1 : 0;
}
