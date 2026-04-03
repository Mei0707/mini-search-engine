#include "posting_list.h"
#include <cassert>
#include <cstdio>

static int pass = 0, fail = 0;
#define ASSERT(cond, msg) \
    do { if (cond) { ++pass; printf("  PASS  %s\n", msg); } \
         else      { ++fail; printf("  FAIL  %s  [line %d]\n", msg, __LINE__); } } while(0)

int main() {
    printf("=== PostingList Tests ===\n");

    // ── Basic insertion & iteration ───────────────────────────────────────────
    {
        PostingList pl;
        pl.add(0, 10);
        pl.add(1, 20);
        pl.add(2, 30);
        pl.add(2, 50); // second occurrence in doc 2

        ASSERT(pl.length() == 3, "3 distinct documents");

        auto it = pl.begin();
        ASSERT(it.valid() && it.doc_id() == 0 && it.freq() == 1, "doc 0, freq 1");
        it.next();
        ASSERT(it.valid() && it.doc_id() == 1 && it.freq() == 1, "doc 1, freq 1");
        it.next();
        ASSERT(it.valid() && it.doc_id() == 2 && it.freq() == 2, "doc 2, freq 2 (two insertions)");
        it.next();
        ASSERT(!it.valid(), "iterator exhausted");
    }

    // ── Delta encoding: doc IDs recovered correctly ───────────────────────────
    {
        PostingList pl;
        pl.add(0,   0);
        pl.add(100, 0);
        pl.add(500, 0);
        pl.add(501, 0);

        auto it = pl.begin();
        ASSERT(it.doc_id() == 0,   "delta: first doc_id = 0");
        it.next();
        ASSERT(it.doc_id() == 100, "delta: second doc_id = 100");
        it.next();
        ASSERT(it.doc_id() == 500, "delta: third doc_id = 500");
        it.next();
        ASSERT(it.doc_id() == 501, "delta: fourth doc_id = 501");
    }

    // ── Positions stored correctly ────────────────────────────────────────────
    {
        PostingList pl;
        pl.add(0, 5);
        pl.add(0, 15);
        pl.add(0, 25);

        auto it = pl.begin();
        ASSERT(it.valid(),          "doc 0 entry exists");
        ASSERT(it.freq() == 3,      "doc 0 freq = 3");
        ASSERT(it.pos_count() == 3, "doc 0 has 3 positions");
        ASSERT(it.positions()[0] == 5,  "position[0] = 5");
        ASSERT(it.positions()[1] == 15, "position[1] = 15");
        ASSERT(it.positions()[2] == 25, "position[2] = 25");
    }

    // ── Single entry ─────────────────────────────────────────────────────────
    {
        PostingList pl;
        pl.add(42, 0);
        ASSERT(pl.length() == 1, "single entry length = 1");
        auto it = pl.begin();
        ASSERT(it.doc_id() == 42, "single entry doc_id = 42");
    }

    printf("\n%d passed, %d failed.\n", pass, fail);
    return fail ? 1 : 0;
}