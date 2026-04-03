#include "trie.h"
#include <cassert>
#include <cstdio>
#include <cstring>

static int pass = 0, fail = 0;
#define ASSERT(cond, msg) \
    do { if (cond) { ++pass; printf("  PASS  %s\n", msg); } \
         else      { ++fail; printf("  FAIL  %s  [line %d]\n", msg, __LINE__); } } while(0)

int main() {
    printf("=== Trie Tests ===\n");

    // ── Insert & find ────────────────────────────────────────────────────────
    {
        Trie t;
        t.insert("hello", 0, 0);
        t.insert("hello", 0, 6);
        t.insert("hello", 1, 0);
        t.insert("world", 0, 12);

        ASSERT(t.find("hello") != nullptr,        "find existing term");
        ASSERT(t.find("world") != nullptr,        "find second term");
        ASSERT(t.find("xyz")   == nullptr,        "find missing term returns null");
        ASSERT(t.find("hell")  == nullptr,        "prefix without leaf returns null");
        ASSERT(t.term_count()  == 2,              "term count after 2 distinct terms");
    }

    // ── Posting list correctness ─────────────────────────────────────────────
    {
        Trie t;
        t.insert("cat", 0, 5);
        t.insert("cat", 1, 10);
        t.insert("cat", 1, 20); // second occurrence in doc 1

        const PostingList* pl = t.find("cat");
        ASSERT(pl != nullptr,                      "cat posting list exists");
        ASSERT(pl->length() == 2,                  "posting list has 2 entries (2 docs)");

        auto it = pl->begin();
        ASSERT(it.doc_id() == 0 && it.freq() == 1, "first posting: doc 0, freq 1");
        it.next();
        ASSERT(it.doc_id() == 1 && it.freq() == 2, "second posting: doc 1, freq 2");
        it.next();
        ASSERT(!it.valid(),                         "iterator exhausted after 2 entries");
    }

    // ── Prefix walk ──────────────────────────────────────────────────────────
    {
        Trie t;
        t.insert("apple",  0, 0);
        t.insert("apply",  0, 6);
        t.insert("apt",    0, 12);
        t.insert("banana", 0, 18);

        int count = 0;
        t.prefix_walk("app", [&](const char*, const PostingList&) { ++count; });
        ASSERT(count == 2, "prefix_walk 'app' finds 2 terms (apple, apply)");

        count = 0;
        t.prefix_walk("ap", [&](const char*, const PostingList&) { ++count; });
        ASSERT(count == 3, "prefix_walk 'ap' finds 3 terms");

        count = 0;
        t.prefix_walk("z", [&](const char*, const PostingList&) { ++count; });
        ASSERT(count == 0, "prefix_walk 'z' finds nothing");
    }

    printf("\n%d passed, %d failed.\n", pass, fail);
    return fail ? 1 : 0;
}