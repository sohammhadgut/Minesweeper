#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>

namespace ds {

/**
 * Purpose: a singly linked list for move-log display and animation timelines.
 * Invariants: head_ is the first node, tail_ is the last node when non-empty,
 * tail_->next is null, and size_ equals the node count.
 * Public complexity: push_front/pop_front are O(1), push_back is O(1),
 * for_each and clear are O(n), and storage is O(n).
 * Syllabus unit: Unit 4.
 */
template <typename T>
class LinkedList {
public:
    LinkedList() = default;
    LinkedList(const LinkedList& other) {
        other.for_each([this](const T& value) { push_back(value); });
    }
    LinkedList& operator=(const LinkedList& other) {
        if (this != &other) {
            clear();
            other.for_each([this](const T& value) { push_back(value); });
        }
        return *this;
    }
    LinkedList(LinkedList&& other) noexcept
        : head_(std::move(other.head_)), tail_(other.tail_), size_(other.size_) {
        other.tail_ = nullptr;
        other.size_ = 0U;
    }
    LinkedList& operator=(LinkedList&& other) noexcept {
        if (this != &other) {
            clear();
            head_ = std::move(other.head_);
            tail_ = other.tail_;
            size_ = other.size_;
            other.tail_ = nullptr;
            other.size_ = 0U;
        }
        return *this;
    }
    ~LinkedList() = default;

    [[nodiscard]] bool empty() const noexcept { return size_ == 0U; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    void push_front(const T& value) {
        auto node = std::make_unique<Node>(value);
        node->next = std::move(head_);
        head_ = std::move(node);
        if (tail_ == nullptr) {
            tail_ = head_.get();
        }
        ++size_;
    }

    void push_back(const T& value) {
        auto node = std::make_unique<Node>(value);
        Node* new_tail = node.get();
        if (tail_ == nullptr) {
            head_ = std::move(node);
        } else {
            tail_->next = std::move(node);
        }
        tail_ = new_tail;
        ++size_;
    }

    void pop_front() {
        if (head_ == nullptr) {
            return;
        }
        head_ = std::move(head_->next);
        --size_;
        if (size_ == 0U) {
            tail_ = nullptr;
        }
    }

    T& front() { return head_->value; }
    const T& front() const { return head_->value; }
    T& back() { return tail_->value; }
    const T& back() const { return tail_->value; }

    template <typename Function>
    void for_each(Function function) const {
        for (const Node* node = head_.get(); node != nullptr; node = node->next.get()) {
            function(node->value);
        }
    }

    void clear() noexcept {
        head_.reset();
        tail_ = nullptr;
        size_ = 0U;
    }

private:
    struct Node {
        explicit Node(const T& item) : value(item) {}
        T value;
        std::unique_ptr<Node> next;
    };

    std::unique_ptr<Node> head_;
    Node* tail_ = nullptr;
    std::size_t size_ = 0U;
};

}  // namespace ds
