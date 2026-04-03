#include "inverted_index.h"
#include "bm25.h"
#include "tokenizer.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>

// ── Timer helper ─────────────────────────────────────────────────────────────
struct Timer {
    using Clock = std::chrono::steady_clock;
    Clock::time_point t0;
    void start() { t0 = Clock::now(); }
    double elapsed_ms() const {
        return std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
    }
    double elapsed_s() const { return elapsed_ms() / 1000.0; }
};

// ── Synthetic corpus ──────────────────────────────────────────────────────────
static void build_synthetic_corpus(InvertedIndex& idx, size_t n_docs) {
    const char* bodies[] = {
        "information retrieval ranking relevance query term frequency",
        "C++ systems programming memory heap allocation performance cache",
        "distributed database sharding replication consistency availability",
        "machine learning neural network gradient descent optimization",
        "search engine indexing inverted index trie posting list BM25",
        "operating system process scheduling virtual memory paging",
        "compiler lexer parser abstract syntax tree code generation",
        "network protocol TCP IP routing load balancer microservice",
    };
    const int n_bodies = 8;
    char title_buf[64];
    for (size_t i = 0; i < n_docs; ++i) {
        snprintf(title_buf, sizeof(title_buf), "Document %zu", i);
        idx.add_document(title_buf, bodies[i % n_bodies]);
    }
}

// ── Benchmark: index construction ────────────────────────────────────────────
static void bench_index_construction(size_t n_docs) {
    printf("\n[Bench] Index construction — %zu docs\n", n_docs);
    InvertedIndex idx;
    Timer t;
    t.start();
    build_synthetic_corpus(idx, n_docs);
    double ms = t.elapsed_ms();
    printf("  Time : %.2f ms  (%.0f docs/sec)\n", ms, n_docs / (ms / 1000.0));
    printf("  Docs : %u\n", idx.doc_count());
    printf("  AvgDL: %.1f tokens\n", idx.avg_doc_length());
}

// ── Benchmark: query throughput ───────────────────────────────────────────────
static void bench_query_throughput(size_t n_docs, size_t n_queries) {
    printf("\n[Bench] Query throughput — %zu docs, %zu queries\n", n_docs, n_queries);

    InvertedIndex idx;
    build_synthetic_corpus(idx, n_docs);
    BM25Ranker ranker(idx);

    // Representative query set
    const std::vector<std::vector<std::string>> queries = {
        {"search", "rank", "bm25"},
        {"memory", "heap", "c"},
        {"distribut", "databas", "consist"},
        {"neural", "network", "learn"},
        {"index", "trie", "post"},
        {"process", "schedul", "memori"},
        {"compil", "parser", "code"},
        {"network", "protocol", "rout"},
    };

    Timer t;
    t.start();
    size_t total_results = 0;
    for (size_t i = 0; i < n_queries; ++i) {
        const auto& q = queries[i % queries.size()];
        auto results = ranker.search(q, 10);
        total_results += results.size();
    }
    double ms = t.elapsed_ms();
    double qps = n_queries / (ms / 1000.0);

    printf("  Queries     : %zu\n", n_queries);
    printf("  Total time  : %.2f ms\n", ms);
    printf("  Throughput  : %.0f QPS\n", qps);
    printf("  Avg latency : %.3f ms/query\n", ms / n_queries);
    printf("  Results sum : %zu (anti-opt)\n", total_results);

    if (qps >= 1000.0)
        printf("  ✓  Target met (≥1000 QPS)\n");
    else
        printf("  ✗  Below target (1000 QPS)\n");
}

// ── Benchmark: single query latency (p50/p95/p99) ────────────────────────────
static void bench_latency_percentiles(size_t n_docs) {
    printf("\n[Bench] Latency percentiles — %zu docs\n", n_docs);

    InvertedIndex idx;
    build_synthetic_corpus(idx, n_docs);
    BM25Ranker ranker(idx);

    std::vector<std::string> query = {"search", "rank", "retrieval"};
    const size_t RUNS = 1000;
    std::vector<double> latencies;
    latencies.reserve(RUNS);

    for (size_t i = 0; i < RUNS; ++i) {
        Timer t;
        t.start();
        auto r = ranker.search(query, 10);
        (void)r;
        latencies.push_back(t.elapsed_ms());
    }

    std::sort(latencies.begin(), latencies.end());
    printf("  p50  : %.3f ms\n", latencies[RUNS * 50 / 100]);
    printf("  p95  : %.3f ms\n", latencies[RUNS * 95 / 100]);
    printf("  p99  : %.3f ms\n", latencies[RUNS * 99 / 100]);
    printf("  max  : %.3f ms\n", latencies.back());

    if (latencies[RUNS * 50 / 100] < 100.0)
        printf("  ✓  p50 under 100ms target\n");
}

// ── main ─────────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    size_t n_docs    = 50000;
    size_t n_queries = 10000;

    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--docs"    && i+1 < argc) n_docs    = atoi(argv[++i]);
        if (std::string(argv[i]) == "--queries" && i+1 < argc) n_queries = atoi(argv[++i]);
    }

    printf("╔═══════════════════════════════════════════╗\n");
    printf("║  Mini Search Engine — Benchmark Suite     ║\n");
    printf("╚═══════════════════════════════════════════╝\n");

    bench_index_construction(n_docs);
    bench_query_throughput(n_docs, n_queries);
    bench_latency_percentiles(n_docs);

    printf("\nDone.\n");
    return 0;
}