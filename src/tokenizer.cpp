#include "tokenizer.h"
#include <algorithm>
#include <cctype>
#include <unordered_set>
#include <string>

// ── Stop words ────────────────────────────────────────────────────────────────
static const std::unordered_set<std::string> kStopWords = {
    "a","an","the","and","or","but","in","on","at","to","for","of","with",
    "by","from","is","was","are","were","be","been","being","have","has",
    "had","do","does","did","will","would","could","should","may","might",
    "shall","can","need","dare","ought","used","it","its","this","that",
    "these","those","i","me","my","we","our","you","your","he","his","she",
    "her","they","their","them","what","which","who","whom","when","where",
    "why","how","all","each","every","both","few","more","most","other",
    "some","such","no","not","only","same","so","than","too","very","just",
    "also","as","into","through","during","before","after","above","below",
    "between","out","up","down","off","over","under","again","then","once"
};

bool Tokenizer::is_stop_word(const std::string& word) {
    return kStopWords.count(word) > 0;
}

// ── Simple suffix stemmer ─────────────────────────────────────────────────────
std::string Tokenizer::stem(const std::string& word) {
    std::string w = word;
    size_t n = w.size();
    if (n <= 3) return w;

    // -ing → remove if stem >= 3 chars
    if (n > 5 && w.substr(n-3) == "ing") {
        std::string stem = w.substr(0, n-3);
        if (stem.size() >= 3) return stem;
    }
    // -tion / -ations → base
    if (n > 5 && w.substr(n-4) == "tion")  return w.substr(0, n-4);
    if (n > 7 && w.substr(n-6) == "ations") return w.substr(0, n-6);
    // -ness → base
    if (n > 5 && w.substr(n-4) == "ness") return w.substr(0, n-4);
    // -ment → base
    if (n > 5 && w.substr(n-4) == "ment") return w.substr(0, n-4);
    // -ly → base
    if (n > 4 && w.substr(n-2) == "ly")   return w.substr(0, n-2);
    // -er / -ed
    if (n > 4 && w.substr(n-2) == "er")   return w.substr(0, n-2);
    if (n > 4 && w.substr(n-2) == "ed")   return w.substr(0, n-2);
    // Common plural -es endings: searches -> search, boxes -> box
    if (n > 4) {
        std::string tail4 = w.substr(n - 4);
        if (tail4 == "ches" || tail4 == "shes") return w.substr(0, n - 2);
    }
    if (n > 3) {
        std::string tail3 = w.substr(n - 3);
        if (tail3 == "xes" || tail3 == "zes" || tail3 == "ses" || tail3 == "oes")
            return w.substr(0, n - 2);
    }
    // -s plural (simple)
    if (n > 3 && w.back() == 's' && w[n-2] != 's') return w.substr(0, n-1);

    return w;
}

// ── Normalization ─────────────────────────────────────────────────────────────
std::string Tokenizer::normalize(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (char c : raw) {
        if (std::isalpha(c)) out += (char)std::tolower(c);
        else if (std::isdigit(c)) out += c;
        else if (c == '-' || c == '\'') out += c;
        // strip everything else
    }
    // strip leading/trailing hyphens/apostrophes
    while (!out.empty() && (out.front() == '-' || out.front() == '\'')) out.erase(0,1);
    while (!out.empty() && (out.back()  == '-' || out.back()  == '\'')) out.pop_back();
    return out;
}

// ── tokenize ─────────────────────────────────────────────────────────────────
DynamicArray<Token> Tokenizer::tokenize(const std::string& text) const {
    DynamicArray<Token> tokens;
    size_t i = 0, n = text.size();
    while (i < n) {
        // Skip non-alnum
        while (i < n && !std::isalnum(text[i])) ++i;
        if (i >= n) break;

        size_t start = i;
        while (i < n && (std::isalnum(text[i]) || text[i] == '-' || text[i] == '\'')) ++i;

        std::string raw  = text.substr(start, i - start);
        std::string norm = normalize(raw);
        if (norm.size() < 2) continue;
        if (is_stop_word(norm)) continue;

        Token tok;
        tok.term     = stem(norm);
        tok.position = (uint32_t)start;
        tokens.push_back(std::move(tok));
    }
    return tokens;
}

// ── tokenize_query ────────────────────────────────────────────────────────────
// Same pipeline but skip stop-word removal so the user's intent is preserved.
DynamicArray<Token> Tokenizer::tokenize_query(const std::string& text) const {
    DynamicArray<Token> tokens;
    size_t i = 0, n = text.size();
    while (i < n) {
        while (i < n && !std::isalnum(text[i])) ++i;
        if (i >= n) break;

        size_t start = i;
        while (i < n && (std::isalnum(text[i]) || text[i] == '-' || text[i] == '\'')) ++i;

        std::string raw  = text.substr(start, i - start);
        std::string norm = normalize(raw);
        if (norm.empty()) continue;

        Token tok;
        tok.term     = stem(norm);
        tok.position = (uint32_t)start;
        tokens.push_back(std::move(tok));
    }
    return tokens;
}
