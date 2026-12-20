#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace ds {

/**
 * Purpose: an ordered binary-search tree for leaderboard times and in-order
 * extraction of the best records.
 * Invariants: every key in a node's left subtree compares less than the node,
 * and every key in its right subtree compares greater; duplicate keys are
 * ignored so each key appears once.
 * Public complexity: insert/find are O(h), in_order is O(n), and clear is
 * O(n), where h is height; storage is O(n). This basic BST is intentionally
 * not self-balancing, so ordered inserts can produce a height of n.
 * Syllabus unit: Unit 5.
 */
template <typename Key, typename Compare = std::less<Key>>
class BinarySearchTree {
public:
    BinarySearchTree() = default;
    BinarySearchTree(const BinarySearchTree& other)
        : root_(clone(other.root_)), size_(other.size_), compare_(other.compare_) {}
    BinarySearchTree& operator=(const BinarySearchTree& other) {
        if (this != &other) {
            clear();
            compare_ = other.compare_;
            root_ = clone(other.root_);
            size_ = other.size_;
        }
        return *this;
    }
    BinarySearchTree(BinarySearchTree&&) noexcept = default;
    BinarySearchTree& operator=(BinarySearchTree&&) noexcept = default;
    ~BinarySearchTree() = default;

    void insert(const Key& key) { root_ = insert_node(std::move(root_), key); }

    [[nodiscard]] bool contains(const Key& key) const {
        const Node* node = root_.get();
        while (node != nullptr) {
            if (compare_(key, node->key)) {
                node = node->left.get();
            } else if (compare_(node->key, key)) {
                node = node->right.get();
            } else {
                return true;
            }
        }
        return false;
    }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0U; }

    [[nodiscard]] std::vector<Key> in_order() const {
        std::vector<Key> result;
        result.reserve(size_);
        in_order_node(root_.get(), result);
        return result;
    }

    void clear() noexcept {
        root_.reset();
        size_ = 0U;
    }

private:
    struct Node {
        explicit Node(const Key& value) : key(value) {}
        Key key;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
    };

    std::unique_ptr<Node> root_;
    std::size_t size_ = 0U;
    Compare compare_;

    std::unique_ptr<Node> insert_node(std::unique_ptr<Node> node, const Key& key) {
        if (node == nullptr) {
            ++size_;
            return std::make_unique<Node>(key);
        }
        if (compare_(key, node->key)) {
            node->left = insert_node(std::move(node->left), key);
        } else if (compare_(node->key, key)) {
            node->right = insert_node(std::move(node->right), key);
        }
        return node;
    }

    static void in_order_node(const Node* node, std::vector<Key>& result) {
        if (node == nullptr) {
            return;
        }
        in_order_node(node->left.get(), result);
        result.push_back(node->key);
        in_order_node(node->right.get(), result);
    }

    static std::unique_ptr<Node> clone(const std::unique_ptr<Node>& node) {
        if (node == nullptr) {
            return nullptr;
        }
        auto copy = std::make_unique<Node>(node->key);
        copy->left = clone(node->left);
        copy->right = clone(node->right);
        return copy;
    }
};

}  // namespace ds
