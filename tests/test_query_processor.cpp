#include "inverted_index.h"
#include "bm25.h"
#include "query_processor.h"
#include <cstdio>

static int pass = 0, fail = 0;
#define ASSERT(cond, msg) \
    do { if (cond) { ++pass; printf("  PASS  %s\n", msg); } \
         else      { ++fail; printf("  FAIL  %s  [line %d]\n", msg, __LINE__); } } while(0)

int main() {
    printf("=== Query Processor Tests ===\n");

    InvertedIndex idx;
    idx.add_document("Information Retrieval",
        "Information retrieval systems rank documents by relevance.");
    idx.add_document("Pasta Recipe",
        "A simple pasta recipe with tomato sauce.");

    BM25Ranker ranker(idx);
    QueryProcessor processor(idx, ranker);

    auto typo_results = processor.process("retrievl");
    ASSERT(!typo_results.empty(), "typo query returns results");
    ASSERT(typo_results[0].title == "Information Retrieval",
           "typo query ranks Information Retrieval first");

    auto exact_results = processor.process("retrieval");
    ASSERT(!exact_results.empty(), "exact query returns results");
    ASSERT(exact_results[0].title == "Information Retrieval",
           "exact query still ranks Information Retrieval first");

    auto transpose_results = processor.process("retireval");
    ASSERT(!transpose_results.empty(), "transposed typo query returns results");
    ASSERT(transpose_results[0].title == "Information Retrieval",
           "transposed typo query ranks Information Retrieval first");

    auto dropped_char_results = processor.process("retrieva");
    ASSERT(!dropped_char_results.empty(), "missing-character typo query returns results");
    ASSERT(dropped_char_results[0].title == "Information Retrieval",
           "missing-character typo query still finds the retrieval document");

    auto unrelated_results = processor.process("galaxy");
    ASSERT(unrelated_results.empty(), "unrelated query stays empty");

    printf("\n%d passed, %d failed.\n", pass, fail);
    return fail ? 1 : 0;
}
