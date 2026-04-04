#pragma once
#include "trie.h"
#include "tokenizer.h"
#include "dynamic_array.h"
#include <string>
#include <cstdint>
#include <functional>

// ── Document ──────────────────────────────────────────────────────────────────
struct Document {
    uint32_t    id;
    std::string title;
    std::string body;
    uint32_t    token_count; // total tokens — used by BM25 length normalization
};

// ── InvertedIndex ─────────────────────────────────────────────────────────────
// Owns the document store (DynamicArray<Document>) and the Trie.
// Exposes:
//   add_document()   — tokenize + insert into Trie
//   find()           — forward to Trie::find()
//   doc_count()      — N for IDF calculation
//   avg_doc_length() — avgdl for BM25
//   get_doc()        — random access by doc_id
class InvertedIndex {
public:
    InvertedIndex();

    // Add a document; returns the assigned doc_id.
    uint32_t add_document(const std::string& title, const std::string& body);

    // Lookup posting list for a term (nullptr if absent).
    const PostingList* find(const std::string& term) const;

    // Statistics
    uint32_t doc_count()      const { return docs_.size(); }
    double   avg_doc_length() const;

    const Document& get_doc(uint32_t doc_id) const { return docs_[doc_id]; }

    // Term-level stats
    uint32_t document_frequency(const std::string& term) const;

    // Visit terms that start with a prefix. Useful for autocomplete / typo recovery.
    void prefix_walk(const std::string& prefix,
                     const std::function<void(const char*, const PostingList&)>& cb) const {
        trie_.prefix_walk(prefix.c_str(), cb);
    }

    // Print index stats to stdout
    void print_stats() const;

private:
    Trie                    trie_;
    DynamicArray<Document>  docs_;
    Tokenizer               tokenizer_;
    uint64_t                total_tokens_;
};
