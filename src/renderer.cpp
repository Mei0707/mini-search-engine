#include "renderer.h"
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <unistd.h>

Renderer::Renderer(bool use_color) : use_color_(use_color) {
    // Auto-detect TTY when not explicitly set.
    if (use_color) use_color_ = isatty(STDOUT_FILENO);
}

// ── highlight ─────────────────────────────────────────────────────────────────
// Case-insensitive inline term highlighting via ANSI codes.
std::string Renderer::highlight(const std::string& text,
                                const std::vector<std::string>& query_terms) const {
    if (!use_color_ || query_terms.empty()) return text;

    // Build a copy and annotate match positions.
    // Simple linear scan per term.
    struct Mark { size_t start; size_t len; };
    std::vector<Mark> marks;

    for (const auto& term : query_terms) {
        std::string lower_text = text, lower_term = term;
        std::transform(lower_text.begin(), lower_text.end(), lower_text.begin(), ::tolower);
        std::transform(lower_term.begin(), lower_term.end(), lower_term.begin(), ::tolower);
        size_t pos = 0;
        while ((pos = lower_text.find(lower_term, pos)) != std::string::npos) {
            marks.push_back({pos, term.size()});
            pos += term.size();
        }
    }
    if (marks.empty()) return text;

    std::sort(marks.begin(), marks.end(), [](const Mark& a, const Mark& b){
        return a.start < b.start;
    });

    std::string result;
    result.reserve(text.size() + marks.size() * 16);
    size_t cur = 0;
    for (auto& m : marks) {
        if (m.start < cur) continue; // overlapping — skip
        result += text.substr(cur, m.start - cur);
        result += std::string("\033[1;33m") + text.substr(m.start, m.len) + "\033[0m";
        cur = m.start + m.len;
    }
    result += text.substr(cur);
    return result;
}

// ── render_results ────────────────────────────────────────────────────────────
void Renderer::render_results(const DynamicArray<SearchResult>& results,
                               const std::vector<std::string>&   query_terms) const {
    if (results.empty()) {
        printf("%sNo results found.%s\n", yellow(), reset());
        return;
    }
    printf("\n%s%s┌─ %zu result(s) ─────────────────────────────────────────────┐%s\n",
           bold(), cyan(), results.size(), reset());

    for (size_t i = 0; i < results.size(); ++i) {
        const SearchResult& r = results[i];
        printf("%s%s[%zu]%s %s%s%s  %s(score: %.4f)%s\n",
               bold(), green(), i + 1, reset(),
               bold(), r.title.c_str(), reset(),
               dim(), r.score, reset());

        if (!r.snippet.empty()) {
            std::string hl = highlight(r.snippet, query_terms);
            printf("    %s\n", hl.c_str());
        }
        printf("    %sDoc ID: %u%s\n\n", dim(), r.doc_id, reset());
    }
}

// ── render_tf ────────────────────────────────────────────────────────────────
void Renderer::render_tf(const std::string& term, uint32_t doc_id, uint32_t freq) const {
    printf("TF(%s%s%s, doc %u) = %s%u%s\n",
           bold(), term.c_str(), reset(), doc_id,
           green(), freq, reset());
}

// ── render_df ────────────────────────────────────────────────────────────────
void Renderer::render_df(const std::string& term, uint32_t df, uint32_t n_docs) const {
    double pct = n_docs ? 100.0 * df / n_docs : 0.0;
    printf("DF(%s%s%s) = %s%u%s / %u docs  (%.1f%%)\n",
           bold(), term.c_str(), reset(),
           green(), df, reset(), n_docs, pct);
}

// ── render_help ───────────────────────────────────────────────────────────────
void Renderer::render_help() const {
    printf("\n%s%sAvailable commands:%s\n", bold(), cyan(), reset());
    printf("  %s/search <query>%s   — ranked BM25 search\n",       green(), reset());
    printf("  %s/suggest <prefix>%s — autocomplete indexed terms\n", green(), reset());
    printf("  %s/tf <term> <doc_id>%s — term frequency in a doc\n", green(), reset());
    printf("  %s/df <term>%s        — document frequency of a term\n", green(), reset());
    printf("  %s/stats%s            — print index statistics\n",    green(), reset());
    printf("  %s/help%s             — show this message\n",         green(), reset());
    printf("  %s/exit%s             — quit\n\n",                    green(), reset());
}

// ── render_stats ──────────────────────────────────────────────────────────────
void Renderer::render_stats(uint32_t doc_count, size_t term_count, double avg_dl) const {
    printf("\n%s%s=== Index Statistics ===%s\n",       bold(), cyan(), reset());
    printf("  Documents indexed : %s%u%s\n",           green(), doc_count, reset());
    printf("  Unique terms      : %s%zu%s\n",          green(), term_count, reset());
    printf("  Avg document len  : %s%.1f tokens%s\n\n",green(), avg_dl,    reset());
}

void Renderer::render_suggestions(
    const std::string& prefix,
    const std::vector<std::pair<std::string, uint32_t>>& suggestions) const {
    if (suggestions.empty()) {
        printf("No suggestions for \"%s\".\n", prefix.c_str());
        return;
    }

    printf("\n%s%sSuggestions for \"%s\":%s\n", bold(), cyan(), prefix.c_str(), reset());
    for (size_t i = 0; i < suggestions.size(); ++i) {
        printf("  %s%s%s  %s(df: %u)%s\n",
               green(), suggestions[i].first.c_str(), reset(),
               dim(), suggestions[i].second, reset());
    }
    printf("\n");
}
