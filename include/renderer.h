#pragma once
#include "bm25.h"
#include <string>
#include <vector>
#include <cstdio>

// ── Renderer ──────────────────────────────────────────────────────────────────
// Formats and prints search results, TF/DF stats, and help text to stdout.
// Applies ANSI colour codes when writing to a TTY.
class Renderer {
public:
    explicit Renderer(bool use_color = true);

    // Print ranked results list.
    void render_results(const DynamicArray<SearchResult>& results,
                        const std::vector<std::string>&   query_terms) const;

    // Print term frequency for a term in a specific document.
    void render_tf(const std::string& term, uint32_t doc_id, uint32_t freq) const;

    // Print document frequency for a term.
    void render_df(const std::string& term, uint32_t df, uint32_t n_docs) const;

    // Print help / command listing.
    void render_help() const;

    // Print index statistics.
    void render_stats(uint32_t doc_count, size_t term_count, double avg_dl) const;

    // Print autocomplete suggestions for a prefix.
    void render_suggestions(const std::string& prefix,
                            const std::vector<std::pair<std::string, uint32_t>>& suggestions) const;

private:
    bool use_color_;

    // Highlight occurrences of query_terms in text using ANSI bold+yellow.
    std::string highlight(const std::string& text,
                          const std::vector<std::string>& query_terms) const;

    // ANSI helpers
    const char* bold()   const { return use_color_ ? "\033[1m"    : ""; }
    const char* yellow() const { return use_color_ ? "\033[33m"   : ""; }
    const char* cyan()   const { return use_color_ ? "\033[36m"   : ""; }
    const char* green()  const { return use_color_ ? "\033[32m"   : ""; }
    const char* dim()    const { return use_color_ ? "\033[2m"    : ""; }
    const char* reset()  const { return use_color_ ? "\033[0m"    : ""; }
};
