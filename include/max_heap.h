#pragma once
#include "dynamic_array.h"
#include <utility>
#include <stdexcept>

// ── MaxHeap ───────────────────────────────────────────────────────────────────
// Generic max-heap backed by DynamicArray.
// Used by the BM25 ranker to extract top-K results in O(n log K) time.
//
// Comparator defaults to std::less<T> (max at top).
// Provide std::greater<T> for a min-heap.
template <typename T, typename Compare = std::less<T>>
class MaxHeap {
public:
    explicit MaxHeap(Compare cmp = Compare()) : cmp_(cmp) {}

    void push(const T& val) {
        data_.push_back(val);
        sift_up(data_.size() - 1);
    }

    void push(T&& val) {
        data_.push_back(std::move(val));
        sift_up(data_.size() - 1);
    }

    const T& top() const {
        if (data_.empty()) throw std::underflow_error("heap is empty");
        return data_[0];
    }

    void pop() {
        if (data_.empty()) throw std::underflow_error("heap is empty");
        data_[0] = std::move(data_.back());
        data_.pop_back();
        if (!data_.empty()) sift_down(0);
    }

    bool   empty() const { return data_.empty(); }
    size_t size()  const { return data_.size(); }

    void clear() { data_.clear(); }

private:
    DynamicArray<T> data_;
    Compare         cmp_;

    void sift_up(size_t i) {
        while (i > 0) {
            size_t parent = (i - 1) / 2;
            if (cmp_(data_[parent], data_[i])) {
                swap(i, parent);
                i = parent;
            } else break;
        }
    }

    void sift_down(size_t i) {
        size_t n = data_.size();
        while (true) {
            size_t left  = 2 * i + 1;
            size_t right = 2 * i + 2;
            size_t best  = i;
            if (left  < n && cmp_(data_[best], data_[left]))  best = left;
            if (right < n && cmp_(data_[best], data_[right])) best = right;
            if (best == i) break;
            swap(i, best);
            i = best;
        }
    }

    void swap(size_t a, size_t b) {
        T tmp = std::move(data_[a]);
        data_[a] = std::move(data_[b]);
        data_[b] = std::move(tmp);
    }
};