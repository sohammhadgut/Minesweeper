#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace ds {

/**
 * Purpose: a hand-written hash table with separate chaining for themes,
 * save slots, and statistics.
 * Invariants: every node is in the bucket selected by its hash, keys are
 * unique, and size_ counts all nodes.
 * Public complexity: insert_or_assign/find/contains/erase are average O(1)
 * and worst-case O(n), clear is O(n), and for_each is O(n); storage is O(n).
 * Rehashing keeps the average bucket load bounded and costs O(n) occasionally.
 * Syllabus unit: Unit 6.
 */
template <typename Key, typename Value, typename Hash = std::hash<Key>>
class HashMap {
public:
    HashMap() : buckets_(kInitialBuckets) {}

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0U; }

    void insert_or_assign(const Key& key, const Value& value) {
        Node* node = find_node(key);
        if (node != nullptr) {
            node->value = value;
            return;
        }
        ensure_capacity();
        const std::size_t bucket = bucket_for(key);
        buckets_[bucket] = std::make_unique<Node>(key, value, std::move(buckets_[bucket]));
        ++size_;
    }

    Value* find(const Key& key) noexcept {
        Node* node = find_node(key);
        return node == nullptr ? nullptr : &node->value;
    }

    const Value* find(const Key& key) const noexcept {
        const Node* node = find_node(key);
        return node == nullptr ? nullptr : &node->value;
    }

    [[nodiscard]] bool contains(const Key& key) const noexcept { return find_node(key) != nullptr; }

    bool erase(const Key& key) {
        const std::size_t bucket = bucket_for(key);
        std::unique_ptr<Node>* link = &buckets_[bucket];
        while (*link != nullptr) {
            if (equal_((*link)->key, key)) {
                *link = std::move((*link)->next);
                --size_;
                return true;
            }
            link = &(*link)->next;
        }
        return false;
    }

    template <typename Function>
    void for_each(Function function) const {
        for (const auto& bucket : buckets_) {
            for (const Node* node = bucket.get(); node != nullptr; node = node->next.get()) {
                function(node->key, node->value);
            }
        }
    }

    void clear() noexcept {
        for (auto& bucket : buckets_) {
            bucket.reset();
        }
        size_ = 0U;
    }

private:
    static constexpr std::size_t kInitialBuckets = 16U;
    static constexpr std::size_t kMaxLoadNumerator = 3U;
    static constexpr std::size_t kMaxLoadDenominator = 4U;

    struct Node {
        Node(const Key& item_key, const Value& item_value, std::unique_ptr<Node> item_next)
            : key(item_key), value(item_value), next(std::move(item_next)) {}
        Key key;
        Value value;
        std::unique_ptr<Node> next;
    };

    std::vector<std::unique_ptr<Node>> buckets_;
    std::size_t size_ = 0U;
    Hash hash_;
    std::equal_to<Key> equal_;

    [[nodiscard]] std::size_t bucket_for(const Key& key) const noexcept {
        return hash_(key) % buckets_.size();
    }

    Node* find_node(const Key& key) noexcept {
        for (Node* node = buckets_[bucket_for(key)].get(); node != nullptr; node = node->next.get()) {
            if (equal_(node->key, key)) {
                return node;
            }
        }
        return nullptr;
    }

    const Node* find_node(const Key& key) const noexcept {
        for (const Node* node = buckets_[bucket_for(key)].get(); node != nullptr; node = node->next.get()) {
            if (equal_(node->key, key)) {
                return node;
            }
        }
        return nullptr;
    }

    void ensure_capacity() {
        if ((size_ + 1U) * kMaxLoadDenominator <= buckets_.size() * kMaxLoadNumerator) {
            return;
        }
        std::vector<std::unique_ptr<Node>> replacement(buckets_.size() * 2U);
        for (auto& bucket : buckets_) {
            while (bucket != nullptr) {
                auto node = std::move(bucket);
                bucket = std::move(node->next);
                const std::size_t target = hash_(node->key) % replacement.size();
                node->next = std::move(replacement[target]);
                replacement[target] = std::move(node);
            }
        }
        buckets_ = std::move(replacement);
    }
};

}  // namespace ds
