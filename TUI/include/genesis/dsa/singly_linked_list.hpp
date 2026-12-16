#ifndef GENESIS_DSA_SINGLY_LINKED_LIST_HPP
#define GENESIS_DSA_SINGLY_LINKED_LIST_HPP

#include <cstddef>
#include <memory>
#include <utility>

namespace genesis::dsa {

// The list owns its nodes and stores each value by copy. Callbacks must not
// structurally modify the list, and stored values must not throw on destruction.
template <typename T>
class SinglyLinkedList {
public:
    SinglyLinkedList() = default;

    ~SinglyLinkedList()
    {
        clear();
    }

    // A shallow copy or move would leave two lists owning the same nodes.
    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;
    SinglyLinkedList(SinglyLinkedList&&) = delete;
    SinglyLinkedList& operator=(SinglyLinkedList&&) = delete;

    void push_back(const T& value)
    {
        // Construct before touching the links so a failed copy leaves them intact.
        Node* new_node = new Node{value, nullptr};
        if (tail_ == nullptr) {
            head_ = new_node;
        } else {
            tail_->next = new_node;
        }
        tail_ = new_node;
        ++size_;
    }

    // Returned pointers borrow a value for as long as its node remains in the list.
    template <typename Predicate>
    T* find_if(Predicate matches)
    {
        for (Node* node = head_; node != nullptr; node = node->next) {
            if (matches(std::as_const(node->value))) {
                return std::addressof(node->value);
            }
        }
        return nullptr;
    }

    template <typename Predicate>
    const T* find_if(Predicate matches) const
    {
        for (const Node* node = head_; node != nullptr; node = node->next) {
            if (matches(node->value)) {
                return std::addressof(node->value);
            }
        }
        return nullptr;
    }

    template <typename Predicate>
    bool erase_first_if(Predicate matches)
    {
        Node* previous = nullptr;
        Node* node = head_;
        while (node != nullptr && !matches(std::as_const(node->value))) {
            previous = node;
            node = node->next;
        }
        if (node == nullptr) {
            return false;
        }

        // Bypass the removed node through its predecessor, or move the head.
        if (previous == nullptr) {
            head_ = node->next;
        } else {
            previous->next = node->next;
        }
        if (node == tail_) {
            tail_ = previous; // Null when removing the only node.
        }
        --size_;
        delete node;
        return true;
    }

    template <typename Visitor>
    void for_each(Visitor visit) const
    {
        for (const Node* node = head_; node != nullptr; node = node->next) {
            visit(node->value);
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

    void clear() noexcept
    {
        Node* node = head_;
        head_ = nullptr;
        tail_ = nullptr;
        size_ = 0;
        while (node != nullptr) {
            Node* next = node->next; // Save the next link before freeing this node.
            delete node;
            node = next;
        }
    }

private:
    struct Node {
        T value;
        Node* next;
    };

    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace genesis::dsa

#endif
