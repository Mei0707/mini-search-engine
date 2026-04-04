#pragma once
#include <cstddef>
#include <new>
#include <stdexcept>
#include <utility>

// Hand-built resizable array — replaces std::vector.
// Doubles capacity on overflow; shrinks at 25% utilization.
template <typename T>
class DynamicArray {
public:
    DynamicArray() : data_(nullptr), size_(0), capacity_(0) {}

    explicit DynamicArray(size_t initial_capacity)
        : data_(nullptr), size_(0), capacity_(0) {
        reserve(initial_capacity);
    }

    ~DynamicArray() {
        clear();
        ::operator delete(data_);
    }

    // Non-copyable for simplicity; movable.
    DynamicArray(const DynamicArray&) = delete;
    DynamicArray& operator=(const DynamicArray&) = delete;

    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = other.capacity_ = 0;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this != &other) {
            clear();
            ::operator delete(data_);
            data_     = other.data_;
            size_     = other.size_;
            capacity_ = other.capacity_;
            other.data_ = nullptr;
            other.size_ = other.capacity_ = 0;
        }
        return *this;
    }

    // ── Capacity ────────────────────────────────────────────────────────────
    size_t size()     const { return size_; }
    size_t capacity() const { return capacity_; }
    bool   empty()    const { return size_ == 0; }

    void reserve(size_t new_cap) {
        if (new_cap <= capacity_) return;
        T* new_data = static_cast<T*>(::operator new(new_cap * sizeof(T)));
        for (size_t i = 0; i < size_; ++i) {
            new (new_data + i) T(std::move(data_[i]));
            data_[i].~T();
        }
        ::operator delete(data_);
        data_     = new_data;
        capacity_ = new_cap;
    }

    // ── Modifiers ───────────────────────────────────────────────────────────
    void push_back(const T& val) {
        grow_if_needed();
        new (data_ + size_) T(val);
        ++size_;
    }

    void push_back(T&& val) {
        grow_if_needed();
        new (data_ + size_) T(std::move(val));
        ++size_;
    }

    template <typename... Args>
    T& emplace_back(Args&&... args) {
        grow_if_needed();
        new (data_ + size_) T(std::forward<Args>(args)...);
        return data_[size_++];
    }

    void pop_back() {
        if (size_ == 0) throw std::underflow_error("pop_back on empty array");
        data_[--size_].~T();
        shrink_if_needed();
    }

    void clear() {
        for (size_t i = 0; i < size_; ++i) data_[i].~T();
        size_ = 0;
    }

    // ── Access ──────────────────────────────────────────────────────────────
    T& operator[](size_t idx) { return data_[idx]; }
    const T& operator[](size_t idx) const { return data_[idx]; }

    T& at(size_t idx) {
        if (idx >= size_) throw std::out_of_range("DynamicArray::at");
        return data_[idx];
    }

    T& front() { return data_[0]; }
    T& back()  { return data_[size_ - 1]; }

    // ── Iteration ───────────────────────────────────────────────────────────
    T* begin() { return data_; }
    T* end()   { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end()   const { return data_ + size_; }

private:
    T*     data_;
    size_t size_;
    size_t capacity_;

    static constexpr size_t kInitialCapacity = 8;

    void grow_if_needed() {
        if (size_ == capacity_)
            reserve(capacity_ == 0 ? kInitialCapacity : capacity_ * 2);
    }

    void shrink_if_needed() {
        if (capacity_ > kInitialCapacity && size_ < capacity_ / 4)
            reserve(capacity_ / 2);
    }
};
