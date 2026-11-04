#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ds {

/**
 * Purpose: a LIFO container used by future undo/redo and solver backtracking.
 * Invariants: data_ contains live objects in insertion order and its last
 * object is the top; no operation exposes storage ownership.
 * Public complexity: size/empty/top are O(1) time and O(1) extra space;
 * push/pop are amortized O(1) time (O(size) when growing) and O(1) extra
 * space apart from growth; clear is O(size) time and O(1) extra space.
 * Syllabus unit: Unit 3.
 */
template <typename T>
class Stack {
public:
    Stack() = default;
    Stack(const Stack&) = default;
    Stack& operator=(const Stack&) = default;
    Stack(Stack&&) noexcept = default;
    Stack& operator=(Stack&&) noexcept = default;
    ~Stack() = default;

    [[nodiscard]] bool empty() const noexcept { return data_.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return data_.size(); }

    void push(const T& value) { emplace(value); }
    void push(T&& value) { emplace(std::move(value)); }

    template <typename... Args>
    void emplace(Args&&... args) {
        data_.emplace_back(std::forward<Args>(args)...);
    }

    void pop() {
        if (empty()) {
            throw std::out_of_range("cannot pop an empty stack");
        }
        data_.pop_back();
    }

    T& top() {
        if (empty()) {
            throw std::out_of_range("cannot read an empty stack");
        }
        return data_.back();
    }

    const T& top() const {
        if (empty()) {
            throw std::out_of_range("cannot read an empty stack");
        }
        return data_.back();
    }

    void clear() noexcept {
        data_.clear();
    }

private:
    std::vector<T> data_;
};

}  // namespace ds
