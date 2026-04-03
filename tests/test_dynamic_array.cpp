#include "dynamic_array.h"
#include <cassert>
#include <cstdio>
#include <stdexcept>

static int pass = 0, fail = 0;
#define ASSERT(cond, msg) \
    do { if (cond) { ++pass; printf("  PASS  %s\n", msg); } \
         else      { ++fail; printf("  FAIL  %s  [line %d]\n", msg, __LINE__); } } while(0)

int main() {
    printf("=== DynamicArray Tests ===\n");

    // ── Push & size ───────────────────────────────────────────────────────────
    {
        DynamicArray<int> arr;
        ASSERT(arr.empty(),    "new array is empty");
        ASSERT(arr.size() == 0, "new array size = 0");
        arr.push_back(1);
        arr.push_back(2);
        arr.push_back(3);
        ASSERT(arr.size() == 3, "size = 3 after 3 push_backs");
        ASSERT(arr[0] == 1,     "arr[0] = 1");
        ASSERT(arr[1] == 2,     "arr[1] = 2");
        ASSERT(arr[2] == 3,     "arr[2] = 3");
    }

    // ── Resize / doubling ─────────────────────────────────────────────────────
    {
        DynamicArray<int> arr;
        for (int i = 0; i < 100; ++i) arr.push_back(i);
        ASSERT(arr.size() == 100,  "100 elements pushed");
        ASSERT(arr.capacity() >= 100, "capacity >= 100");
        for (int i = 0; i < 100; ++i)
            ASSERT(arr[i] == i, "element value preserved after resize");
    }

    // ── Pop & shrink ──────────────────────────────────────────────────────────
    {
        DynamicArray<int> arr;
        for (int i = 0; i < 10; ++i) arr.push_back(i);
        arr.pop_back();
        ASSERT(arr.size() == 9, "size = 9 after pop");
        ASSERT(arr.back() == 8, "back = 8 after pop");
    }

    // ── emplace_back ──────────────────────────────────────────────────────────
    {
        struct Pair { int a, b; };
        DynamicArray<Pair> arr;
        arr.emplace_back(Pair{1, 2});
        arr.emplace_back(Pair{3, 4});
        ASSERT(arr[0].a == 1 && arr[0].b == 2, "emplace_back: first pair correct");
        ASSERT(arr[1].a == 3 && arr[1].b == 4, "emplace_back: second pair correct");
    }

    // ── at() bounds check ─────────────────────────────────────────────────────
    {
        DynamicArray<int> arr;
        arr.push_back(42);
        bool threw = false;
        try { arr.at(10); } catch (const std::out_of_range&) { threw = true; }
        ASSERT(threw, "at() throws out_of_range for bad index");
    }

    // ── Iteration ────────────────────────────────────────────────────────────
    {
        DynamicArray<int> arr;
        for (int i = 0; i < 5; ++i) arr.push_back(i * 2);
        int sum = 0;
        for (int v : arr) sum += v;
        ASSERT(sum == 20, "range-for sum = 0+2+4+6+8 = 20");
    }

    // ── Move semantics ────────────────────────────────────────────────────────
    {
        DynamicArray<int> a;
        a.push_back(7);
        a.push_back(8);
        DynamicArray<int> b(std::move(a));
        ASSERT(b.size() == 2, "move ctor: b has 2 elements");
        ASSERT(a.size() == 0, "move ctor: a is empty after move");
    }

    // ── clear ────────────────────────────────────────────────────────────────
    {
        DynamicArray<int> arr;
        for (int i = 0; i < 5; ++i) arr.push_back(i);
        arr.clear();
        ASSERT(arr.empty(), "clear: array is empty");
        arr.push_back(99);
        ASSERT(arr[0] == 99, "push after clear works");
    }

    printf("\n%d passed, %d failed.\n", pass, fail);
    return fail ? 1 : 0;
}