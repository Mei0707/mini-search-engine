#include "tokenizer.h"
#include <cassert>
#include <cstdio>
#include <string>

static int pass = 0, fail = 0;
#define ASSERT(cond, msg) \
    do { if (cond) { ++pass; printf("  PASS  %s\n", msg); } \
         else      { ++fail; printf("  FAIL  %s  [line %d]\n", msg, __LINE__); } } while(0)

int main() {
    printf("=== Tokenizer Tests ===\n");

    Tokenizer tok;

    // ── Basic tokenization ───────────────────────────────────────────────────
    {
        auto tokens = tok.tokenize("Hello, World! This is a test.");
        // "hello" → stemmed, "world" → stemmed; stop words "this","is","a" removed
        bool found_hello = false, found_world = false;
        for (size_t i = 0; i < tokens.size(); ++i) {
            if (tokens[i].term == "hello") found_hello = true;
            if (tokens[i].term == "world") found_world = true;
        }
        ASSERT(found_hello, "tokenize finds 'hello'");
        ASSERT(found_world, "tokenize finds 'world'");
    }

    // ── Stop word removal ────────────────────────────────────────────────────
    {
        auto tokens = tok.tokenize("the quick brown fox");
        bool found_the = false;
        for (size_t i = 0; i < tokens.size(); ++i)
            if (tokens[i].term == "the") found_the = true;
        ASSERT(!found_the, "stop word 'the' is removed");
    }

    // ── Stemming ─────────────────────────────────────────────────────────────
    {
        ASSERT(Tokenizer::stem("running") == "runn",  "stem: running → runn");
        ASSERT(Tokenizer::stem("indexed") == "index", "stem: indexed → index");
        ASSERT(Tokenizer::stem("quickly") == "quick", "stem: quickly → quick");
        ASSERT(Tokenizer::stem("searches") == "search", "stem: searches → search (plural -s)");
        ASSERT(Tokenizer::stem("cat") == "cat",       "stem: short word unchanged");
    }

    // ── Stop word check ───────────────────────────────────────────────────────
    {
        ASSERT(Tokenizer::is_stop_word("the"),    "is_stop_word: the");
        ASSERT(Tokenizer::is_stop_word("and"),    "is_stop_word: and");
        ASSERT(!Tokenizer::is_stop_word("trie"),  "is_stop_word: trie is NOT a stop word");
        ASSERT(!Tokenizer::is_stop_word("bm25"),  "is_stop_word: bm25 is NOT a stop word");
    }

    // ── Query tokenization keeps stop words ──────────────────────────────────
    {
        auto tokens = tok.tokenize_query("the cat");
        bool found_the = false;
        for (size_t i = 0; i < tokens.size(); ++i)
            if (tokens[i].term == "the") found_the = true;
        // tokenize_query skips stop-word removal
        ASSERT(found_the, "tokenize_query keeps stop word 'the'");
    }

    // ── Positions preserved ───────────────────────────────────────────────────
    {
        auto tokens = tok.tokenize("apple banana cherry");
        ASSERT(tokens.size() == 3, "three tokens found");
        ASSERT(tokens[0].position == 0,  "apple starts at 0");
        ASSERT(tokens[1].position == 6,  "banana starts at 6");
        ASSERT(tokens[2].position == 13, "cherry starts at 13");
    }

    // ── Punctuation stripped ──────────────────────────────────────────────────
    {
        auto tokens = tok.tokenize("it's a well-known fact");
        // "it's" → "it" (apostrophe stripped, short → filtered) or kept as "it"
        // "well-known" → normalized
        bool found_wellknown = false;
        for (size_t i = 0; i < tokens.size(); ++i)
            if (tokens[i].term.find("well") != std::string::npos) found_wellknown = true;
        ASSERT(found_wellknown, "hyphenated term 'well-known' tokenized");
    }

    printf("\n%d passed, %d failed.\n", pass, fail);
    return fail ? 1 : 0;
}