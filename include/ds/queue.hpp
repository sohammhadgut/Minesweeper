#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ds {

/**
 * Purpose: a FIFO circular queue for flood-fill and solver worklists.
 * Invariants: front_ identifies the oldest item, size_ counts live items, and
 * indices wrap modulo buffer_.size(); capacity always exceeds the number of
 * stored items after growth.
 * Public complexity: push/pop/front/size/empty are amortized O(1) time and
 * O(1) extra space; a growth is O(n) time; clear is O(n) time.
 * Syllabus unit: Unit 3.
 */
template <typename T>
class CircularQueue {
public:
    CircularQueue() : buffer_(8U) {}

    [[nodiscard]] bool empty() const noexcept { return size_ == 0U; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    void push(const T& value) { enqueue(value); }
    void push(T&& value) { enqueue(std::move(value)); }

    template <typename U>
    void enqueue(U&& value) {
        if (size_ == buffer_.size()) {
            grow();
        }
        buffer_[(front_ + size_) % buffer_.size()] = std::forward<U>(value);
        ++size_;
    }

    void pop() {
        if (empty()) {
            throw std::out_of_range("cannot pop an empty queue");
        }
        front_ = (front_ + 1U) % buffer_.size();
        --size_;
    }

    T& front() {
        if (empty()) {
            throw std::out_of_range("cannot read an empty queue");
        }
        return buffer_[front_];
    }

    const T& front() const {
        if (empty()) {
            throw std::out_of_range("cannot read an empty queue");
        }
        return buffer_[front_];
    }

    void clear() noexcept {
        front_ = 0U;
        size_ = 0U;
    }

private:
    std::vector<T> buffer_;
    std::size_t front_ = 0U;
    std::size_t size_ = 0U;

    void grow() {
        std::vector<T> replacement(buffer_.size() * 2U);
        for (std::size_t i = 0U; i < size_; ++i) {
            replacement[i] = std::move(buffer_[(front_ + i) % buffer_.size()]);
        }
        buffer_ = std::move(replacement);
        front_ = 0U;
    }
};

}  // namespace ds
