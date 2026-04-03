#include "inverted_index.h"
#include <cstdio>
#include <stdexcept>

InvertedIndex::InvertedIndex() : total_tokens_(0) {}

uint32_t InvertedIndex::add_document(const std::string& title, const std::string& body) {
    uint32_t doc_id = (uint32_t)docs_.size();

    Document doc;
    doc.id    = doc_id;
    doc.title = title;
    doc.body  = body;

    // Tokenize the combined field: title tokens get a boost via repeated insertion.
    DynamicArray<Token> title_tokens = tokenizer_.tokenize(title);
    DynamicArray<Token> body_tokens  = tokenizer_.tokenize(body);

    // Insert title tokens twice to give them an implicit TF boost.
    for (size_t i = 0; i < title_tokens.size(); ++i) {
        trie_.insert(title_tokens[i].term.c_str(), doc_id, title_tokens[i].position);
        trie_.insert(title_tokens[i].term.c_str(), doc_id, title_tokens[i].position);
    }
    for (size_t i = 0; i < body_tokens.size(); ++i) {
        trie_.insert(body_tokens[i].term.c_str(), doc_id, body_tokens[i].position);
    }

    uint32_t token_count = (uint32_t)(title_tokens.size() * 2 + body_tokens.size());
    doc.token_count = token_count;
    total_tokens_  += token_count;

    docs_.push_back(std::move(doc));
    return doc_id;
}

const PostingList* InvertedIndex::find(const std::string& term) const {
    return trie_.find(term.c_str());
}

double InvertedIndex::avg_doc_length() const {
    if (docs_.empty()) return 0.0;
    return (double)total_tokens_ / (double)docs_.size();
}

uint32_t InvertedIndex::document_frequency(const std::string& term) const {
    const PostingList* pl = find(term);
    if (!pl) return 0;
    return (uint32_t)pl->length();
}

void InvertedIndex::print_stats() const {
    printf("=== Index Stats ===\n");
    printf("  Documents : %u\n",   (unsigned)docs_.size());
    printf("  Terms     : %zu\n",  trie_.term_count());
    printf("  Avg length: %.1f tokens\n", avg_doc_length());
}