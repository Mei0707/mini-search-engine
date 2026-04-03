#pragma once
#include <cstdint>
#include <cstddef>

// ── PostingEntry ─────────────────────────────────────────────────────────────
// A single node in the posting list, storing:
//   doc_id   : delta-encoded document ID (decode by adding prev_id)
//   freq     : term frequency in this document
//   positions: sorted list of character offsets for query highlighting
struct PostingEntry {
    uint32_t doc_id_delta; // delta from previous doc_id (first entry stores raw id)
    uint32_t freq;
    PostingEntry* next;

    // Positional offsets for highlighting — stored as a compact inline array.
    // We allocate exactly `pos_count` slots after this struct in one malloc call.
    uint32_t  pos_count;
    uint32_t* positions; // pointer into extra allocation

    PostingEntry(uint32_t delta, uint32_t f)
        : doc_id_delta(delta), freq(f), next(nullptr),
          pos_count(0), positions(nullptr) {}
};

// ── PostingList ──────────────────────────────────────────────────────────────
// Singly-linked list of PostingEntry nodes, kept in doc_id order.
// Delta encoding: actual_doc_id[i] = sum of doc_id_delta[0..i].
class PostingList {
public:
    PostingList() : head_(nullptr), tail_(nullptr), length_(0), last_doc_id_(0) {}

    ~PostingList() {
        PostingEntry* cur = head_;
        while (cur) {
            PostingEntry* next = cur->next;
            delete[] reinterpret_cast<char*>(cur);
            cur = next;
        }
    }

    // Non-copyable; owned resource.
    PostingList(const PostingList&) = delete;
    PostingList& operator=(const PostingList&) = delete;

    // ── Insertion ────────────────────────────────────────────────────────────
    // Add an occurrence of this term in doc `doc_id` at character `pos`.
    // Documents MUST be added in ascending doc_id order.
    void add(uint32_t doc_id, uint32_t pos) {
        if (tail_ && resolve_id(tail_) == doc_id) {
            // Same document: increment freq and append position.
            tail_->freq++;
            append_position(tail_, pos);
            return;
        }
        uint32_t delta = doc_id - last_doc_id_;
        last_doc_id_   = doc_id;

        PostingEntry* entry = make_entry(delta, 1);
        append_position(entry, pos);

        if (!head_) { head_ = tail_ = entry; }
        else        { tail_->next = entry; tail_ = entry; }
        ++length_;
    }

    // ── Iteration ────────────────────────────────────────────────────────────
    struct Iterator {
        PostingEntry* node;
        uint32_t      cur_id;

        Iterator(PostingEntry* n, uint32_t base)
            : node(n), cur_id(base + (n ? n->doc_id_delta : 0)) {}

        bool valid() const { return node != nullptr; }

        uint32_t doc_id() const { return cur_id; }
        uint32_t freq()   const { return node->freq; }
        uint32_t pos_count() const { return node->pos_count; }
        const uint32_t* positions() const { return node->positions; }

        void next() {
            if (node) {
                PostingEntry* nxt = node->next;
                if (nxt) cur_id += nxt->doc_id_delta;
                node = nxt;
            }
        }
    };

    Iterator begin() const { return Iterator(head_, 0); }

    size_t length() const { return length_; }

private:
    PostingEntry* head_;
    PostingEntry* tail_;
    size_t        length_;
    uint32_t      last_doc_id_;

    // Resolve absolute doc_id for a given node by walking from head
    // (used only for tail_ lookup in add(), so it's O(1) amortized).
    uint32_t resolve_id(PostingEntry* /*node*/) const {
        return last_doc_id_;
    }

    static PostingEntry* make_entry(uint32_t delta, uint32_t freq) {
        PostingEntry* e = new PostingEntry(delta, freq);
        return e;
    }

    static void append_position(PostingEntry* entry, uint32_t pos) {
        // Reallocate positions array (simple doubling).
        uint32_t new_count = entry->pos_count + 1;
        uint32_t* new_pos  = new uint32_t[new_count];
        for (uint32_t i = 0; i < entry->pos_count; ++i)
            new_pos[i] = entry->positions[i];
        new_pos[new_count - 1] = pos;
        delete[] entry->positions;
        entry->positions = new_pos;
        entry->pos_count = new_count;
    }
};