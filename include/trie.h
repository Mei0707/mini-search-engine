#pragma once
#include "posting_list.h"
#include <cstring>
#include <cstdint>
#include <functional>

// ── TrieNode ──────────────────────────────────────────────────────────────────
// Each node covers one character in the alphabet [a-z0-9_-].
// Children are stored in a fixed-size array of 40 slots (26 alpha + 10 digit + 4 special).
// This avoids any STL map while keeping O(1) child lookup.
struct TrieNode {
    static constexpr int kAlphabetSize = 40;

    TrieNode*    children[kAlphabetSize];
    PostingList* posting; // non-null only at word-end nodes
    bool         is_end;

    TrieNode() : posting(nullptr), is_end(false) {
        memset(children, 0, sizeof(children));
    }

    ~TrieNode() {
        delete posting;
        for (auto* child : children) delete child;
    }

    // Map character to child index.
    // Returns -1 for unsupported characters (caller should skip them).
    static int char_index(char c) {
        if (c >= 'a' && c <= 'z') return c - 'a';           // 0–25
        if (c >= '0' && c <= '9') return 26 + (c - '0');    // 26–35
        if (c == '-') return 36;
        if (c == '_') return 37;
        if (c == '\'') return 38;
        if (c == '.') return 39;
        return -1;
    }
};

// ── Trie ──────────────────────────────────────────────────────────────────────
// Prefix tree mapping terms → PostingLists.
// O(L) insert and lookup where L = term length.
class Trie {
public:
    Trie() : root_(new TrieNode()), term_count_(0) {}
    ~Trie() { delete root_; }

    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;

    // ── Insert ───────────────────────────────────────────────────────────────
    // Record an occurrence of `term` in document `doc_id` at character `pos`.
    void insert(const char* term, uint32_t doc_id, uint32_t pos) {
        TrieNode* cur = root_;
        for (const char* p = term; *p; ++p) {
            int idx = TrieNode::char_index(*p);
            if (idx < 0) continue; // skip unsupported chars
            if (!cur->children[idx])
                cur->children[idx] = new TrieNode();
            cur = cur->children[idx];
        }
        if (!cur->is_end) {
            cur->is_end  = true;
            cur->posting = new PostingList();
            ++term_count_;
        }
        cur->posting->add(doc_id, pos);
    }

    // ── Lookup ───────────────────────────────────────────────────────────────
    // Returns the PostingList for `term`, or nullptr if not found.
    const PostingList* find(const char* term) const {
        const TrieNode* cur = root_;
        for (const char* p = term; *p; ++p) {
            int idx = TrieNode::char_index(*p);
            if (idx < 0 || !cur->children[idx]) return nullptr;
            cur = cur->children[idx];
        }
        return cur->is_end ? cur->posting : nullptr;
    }

    // ── Prefix walk ──────────────────────────────────────────────────────────
    // Visits every term that starts with `prefix`, calling cb(term, posting_list).
    // Useful for autocomplete / prefix queries.
    void prefix_walk(const char* prefix,
                     const std::function<void(const char*, const PostingList&)>& cb) const {
        const TrieNode* cur = root_;
        for (const char* p = prefix; *p; ++p) {
            int idx = TrieNode::char_index(*p);
            if (idx < 0 || !cur->children[idx]) return;
            cur = cur->children[idx];
        }
        // DFS from here
        char buf[256];
        size_t prefix_len = strlen(prefix);
        strncpy(buf, prefix, prefix_len);
        buf[prefix_len] = '\0';
        dfs(cur, buf, prefix_len, cb);
    }

    size_t term_count() const { return term_count_; }

private:
    TrieNode* root_;
    size_t    term_count_;

    static void dfs(const TrieNode* node, char* buf, size_t depth,
                    const std::function<void(const char*, const PostingList&)>& cb) {
        if (node->is_end) cb(buf, *node->posting);
        for (int i = 0; i < TrieNode::kAlphabetSize; ++i) {
            if (!node->children[i]) continue;
            buf[depth] = index_to_char(i);
            buf[depth + 1] = '\0';
            dfs(node->children[i], buf, depth + 1, cb);
        }
        buf[depth] = '\0';
    }

    static char index_to_char(int idx) {
        if (idx < 26) return 'a' + idx;
        if (idx < 36) return '0' + (idx - 26);
        if (idx == 36) return '-';
        if (idx == 37) return '_';
        if (idx == 38) return '\'';
        return '.';
    }
};