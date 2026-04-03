#pragma once
#include "dynamic_array.h"
#include <cstdint>
#include <string>

// ── Token ─────────────────────────────────────────────────────────────────────
struct Token {
    std::string term;     // normalized (lowercased, stemmed) term
    uint32_t    position; // byte offset in original text
};

// ── Tokenizer ─────────────────────────────────────────────────────────────────
// Converts raw text into a sequence of normalized Tokens.
// Pipeline: lowercase → strip punctuation → stop-word removal → (optional) stemming
class Tokenizer {
public:
    // Tokenize `text`, returning tokens with their byte offsets.
    DynamicArray<Token> tokenize(const std::string& text) const;

    // Tokenize a query (same pipeline, no stop-word removal so short terms survive).
    DynamicArray<Token> tokenize_query(const std::string& text) const;

    // Returns true if `word` is a stop word.
    static bool is_stop_word(const std::string& word);

    // Simple Porter-inspired suffix stripping. Not a full Porter stemmer,
    // but good enough for IR purposes.
    static std::string stem(const std::string& word);

private:
    static std::string normalize(const std::string& raw);
};