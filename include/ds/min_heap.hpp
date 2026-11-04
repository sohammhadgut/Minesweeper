#pragma once

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ds {

/**
 * Purpose: an array-backed min-priority queue for lowest-risk cells and
 * constrained frontier work.
 * Invariants: for every parent i, Compare(data_[i + 1], data_[parent]) is
 * false; the root is the next minimum according to Compare.
 * Public complexity: push is O(log n), pop is O(log n), top/empty/size are
 * O(1), and clear is O(n); storage is O(n).
 * Syllabus unit: Units 3 and 5.
 */
template <typename T, typename Compare = std::less<T>>
class MinHeap {
public:
    [[nodiscard]] bool empty() const noexcept { return data_.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return data_.size(); }

    void push(const T& value) {
        data_.push_back(value);
        sift_up(data_.size() - 1U);
    }

    void push(T&& value) {
        data_.push_back(std::move(value));
        sift_up(data_.size() - 1U);
    }

    const T& top() const {
        if (empty()) {
            throw std::out_of_range("cannot read an empty heap");
        }
        return data_.front();
    }

    void pop() {
        if (empty()) {
            throw std::out_of_range("cannot pop an empty heap");
        }
        data_.front() = std::move(data_.back());
        data_.pop_back();
        if (!empty()) {
            sift_down(0U);
        }
    }

    void clear() noexcept { data_.clear(); }

private:
    std::vector<T> data_;
    Compare compare_;

    void sift_up(std::size_t index) {
        while (index > 0U) {
            const std::size_t parent = (index - 1U) / 2U;
            if (!compare_(data_[index], data_[parent])) {
                break;
            }
            std::swap(data_[index], data_[parent]);
            index = parent;
        }
    }

    void sift_down(std::size_t index) {
        while (true) {
            const std::size_t left = index * 2U + 1U;
            const std::size_t right = left + 1U;
            std::size_t smallest = index;
            if (left < data_.size() && compare_(data_[left], data_[smallest])) {
                smallest = left;
            }
            if (right < data_.size() && compare_(data_[right], data_[smallest])) {
                smallest = right;
            }
            if (smallest == index) {
                return;
            }
            std::swap(data_[index], data_[smallest]);
            index = smallest;
        }
    }
};

}  // namespace ds
