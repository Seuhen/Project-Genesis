#ifndef GENESIS_DSA_BINARY_SEARCH_TREE_HPP
#define GENESIS_DSA_BINARY_SEARCH_TREE_HPP

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>

namespace genesis::dsa {

// An unbalanced tree. Compare defines a strict weak ordering; equivalent keys
// are rejected. The tree exclusively owns its nodes and copies keys and values on insert.
template <typename Key, typename Value, typename Compare = std::less<Key>>
class BinarySearchTree {
public:
    explicit BinarySearchTree(Compare compare = Compare{}) : compare_(std::move(compare)) {}

    ~BinarySearchTree()
    {
        clear();
    }

    BinarySearchTree(const BinarySearchTree&) = delete;
    BinarySearchTree& operator=(const BinarySearchTree&) = delete;
    BinarySearchTree(BinarySearchTree&&) = delete;
    BinarySearchTree& operator=(BinarySearchTree&&) = delete;

    bool insert(const Key& key, const Value& value)
    {
        Node** link = &root_;
        Node* parent = nullptr;
        while (*link) {
            parent = *link;
            if (compare_(key, parent->key)) {
                link = &parent->left;
            } else if (compare_(parent->key, key)) {
                link = &parent->right;
            } else {
                return false;
            }
        }

        // Allocation or copying can fail before assigning to the owning link.
        *link = new Node{key, value, parent};
        ++size_;
        return true;
    }

    // Borrow the value until its key is erased or the tree is cleared or destroyed.
    Value* find(const Key& key)
    {
        Node* node = find_node(root_, key);
        return node ? std::addressof(node->value) : nullptr;
    }

    const Value* find(const Key& key) const
    {
        const Node* node = find_node(static_cast<const Node*>(root_), key);
        return node ? std::addressof(node->value) : nullptr;
    }

    bool erase(const Key& key)
    {
        Node* node = find_node(root_, key);
        if (!node) {
            return false;
        }

        if (!node->left) {
            replace(node, node->right);
        } else if (!node->right) {
            replace(node, node->left);
        } else {
            // Move the successor node itself so surviving values keep their addresses.
            Node* successor = leftmost(node->right);
            if (successor->parent != node) {
                replace(successor, successor->right);
                successor->right = node->right;
                successor->right->parent = successor;
            }
            replace(node, successor);
            successor->left = node->left;
            successor->left->parent = successor;
        }
        delete node;
        --size_;
        return true;
    }

    // The visitor receives const references and must not structurally modify the tree.
    template <typename Visitor>
    void for_each_in_order(Visitor visit) const
    {
        const Node* node = leftmost(static_cast<const Node*>(root_));
        while (node) {
            visit(node->key, node->value);
            node = successor(node);
        }
    }

    // Borrow read-only keys for the links; absent children are nullptr.
    template <typename Visitor>
    void for_each_link(Visitor visit) const
    {
        for (const Node* node = leftmost(static_cast<const Node*>(root_)); node; node = successor(node)) {
            visit(node->key, node->value, node == root_,
                  node->left ? std::addressof(node->left->key) : nullptr,
                  node->right ? std::addressof(node->right->key) : nullptr);
        }
    }

    bool empty() const noexcept
    {
        return size_ == 0;
    }

    std::size_t size() const noexcept
    {
        return size_;
    }

    // Unlink leaves and resume at their parents. No recursion, even on a skewed tree.
    void clear() noexcept
    {
        Node* node = root_;
        while (node) {
            if (node->left) {
                node = node->left;
            } else if (node->right) {
                node = node->right;
            } else {
                Node* parent = node->parent;
                replace(node, nullptr);
                delete node;
                node = parent;
            }
        }
        size_ = 0;
    }

private:
    struct Node {
        const Key key;
        Value value;
        Node* parent;
        Node* left = nullptr;
        Node* right = nullptr;
    };

    template <typename NodePointer>
    NodePointer find_node(NodePointer node, const Key& key) const
    {
        while (node) {
            if (compare_(key, node->key)) {
                node = node->left;
            } else if (compare_(node->key, key)) {
                node = node->right;
            } else {
                break;
            }
        }
        return node;
    }

    static const Node* successor(const Node* node) noexcept
    {
        if (node->right) {
            return leftmost(static_cast<const Node*>(node->right));
        }
        const Node* parent = node->parent;
        while (parent && parent->right == node) {
            node = parent;
            parent = parent->parent;
        }
        return parent;
    }

    template <typename NodePointer>
    static NodePointer leftmost(NodePointer node) noexcept
    {
        while (node && node->left) {
            node = node->left;
        }
        return node;
    }

    void replace(Node* node, Node* replacement) noexcept
    {
        Node* parent = node->parent;
        if (!parent) {
            root_ = replacement;
        } else if (parent->left == node) {
            parent->left = replacement;
        } else {
            parent->right = replacement;
        }
        if (replacement) {
            replacement->parent = parent;
        }
    }

    Compare compare_;
    Node* root_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace genesis::dsa

#endif
