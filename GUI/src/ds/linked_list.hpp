// Manually implemented singly linked list with tail pointer.
// Used by the player's Inventory. Supports insert, search, remove, traversal and merge sort.
#pragma once
namespace ds {
template <class T>
class LinkedList {
public:
    struct Node { T value; Node* next; };
    LinkedList() : head_(nullptr), tail_(nullptr), n_(0) {}
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;
    ~LinkedList() { clear(); }

    void pushFront(const T& v) { Node* nd = new Node{v, head_}; head_ = nd; if (!tail_) tail_ = nd; ++n_; }
    void pushBack(const T& v) {
        Node* nd = new Node{v, nullptr};
        if (tail_) tail_->next = nd; else head_ = nd;
        tail_ = nd; ++n_;
    }
    bool insertAt(int idx, const T& v) {
        if (idx < 0 || idx > n_) return false;
        if (idx == 0) { pushFront(v); return true; }
        if (idx == n_) { pushBack(v); return true; }
        Node* p = head_;
        for (int i = 0; i < idx - 1; ++i) p = p->next;
        p->next = new Node{v, p->next}; ++n_;
        return true;
    }
    template <class P> T* find(P pred) {
        for (Node* p = head_; p; p = p->next) if (pred(p->value)) return &p->value;
        return nullptr;
    }
    template <class P> const T* find(P pred) const {
        for (Node* p = head_; p; p = p->next) if (pred(p->value)) return &p->value;
        return nullptr;
    }
    // Removes the first node satisfying pred. Returns true if something was removed.
    template <class P> bool removeIf(P pred) {
        Node* prev = nullptr;
        for (Node* p = head_; p; prev = p, p = p->next) {
            if (!pred(p->value)) continue;
            if (prev) prev->next = p->next; else head_ = p->next;
            if (p == tail_) tail_ = prev;
            delete p; --n_;
            return true;
        }
        return false;
    }
    bool removeAt(int idx) {
        if (idx < 0 || idx >= n_) return false;
        Node* prev = nullptr; Node* p = head_;
        for (int i = 0; i < idx; ++i) { prev = p; p = p->next; }
        if (prev) prev->next = p->next; else head_ = p->next;
        if (p == tail_) tail_ = prev;
        delete p; --n_;
        return true;
    }
    T* at(int idx) { if (idx < 0 || idx >= n_) return nullptr; Node* p = head_; while (idx--) p = p->next; return &p->value; }
    template <class F> void forEach(F f) const { for (Node* p = head_; p; p = p->next) f(p->value); }
    void clear() { while (head_) { Node* nx = head_->next; delete head_; head_ = nx; } tail_ = nullptr; n_ = 0; }
    int size() const { return n_; }
    bool empty() const { return n_ == 0; }
    Node* head() const { return head_; }

    // Stable merge sort that relinks nodes (O(n log n), no allocation).
    template <class Less> void sort(Less less) {
        head_ = msort(head_, less);
        tail_ = head_;
        while (tail_ && tail_->next) tail_ = tail_->next;
    }
private:
    template <class Less> static Node* mergeLists(Node* a, Node* b, Less& less) {
        Node* head = nullptr; Node** tail = &head;
        while (a && b) {
            if (less(b->value, a->value)) { *tail = b; b = b->next; } else { *tail = a; a = a->next; }
            tail = &(*tail)->next;
        }
        *tail = a ? a : b;
        return head;
    }
    template <class Less> static Node* msort(Node* h, Less& less) {
        if (!h || !h->next) return h;
        Node* slow = h; Node* fast = h->next;
        while (fast && fast->next) { slow = slow->next; fast = fast->next->next; }
        Node* mid = slow->next; slow->next = nullptr;
        return mergeLists(msort(h, less), msort(mid, less), less);
    }
    Node* head_; Node* tail_; int n_;
};
}
