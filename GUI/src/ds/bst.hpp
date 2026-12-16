// Manually implemented binary search tree keyed by int (insert, find, remove, in-order traversal).
#pragma once
namespace ds {
template <class V>
class BST {
public:
    struct Node { int key; V val; Node* left; Node* right; };
    BST() : root_(nullptr), n_(0) {}
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;
    ~BST() { destroy(root_); }

    void insert(int key, const V& v) { root_ = insertRec(root_, key, v); }
    V* find(int key) {
        Node* p = root_;
        while (p) { if (key == p->key) return &p->val; p = key < p->key ? p->left : p->right; }
        return nullptr;
    }
    const V* find(int key) const { return const_cast<BST*>(this)->find(key); }
    bool remove(int key) { bool removed = false; root_ = removeRec(root_, key, removed); if (removed) --n_; return removed; }
    template <class F> void inorder(F f) const { inorderRec(root_, f); }
    int size() const { return n_; }
    int height() const { return heightRec(root_); }
    const Node* root() const { return root_; }
private:
    Node* insertRec(Node* p, int key, const V& v) {
        if (!p) { ++n_; return new Node{key, v, nullptr, nullptr}; }
        if (key < p->key) p->left = insertRec(p->left, key, v);
        else if (key > p->key) p->right = insertRec(p->right, key, v);
        else p->val = v;
        return p;
    }
    Node* removeRec(Node* p, int key, bool& removed) {
        if (!p) return nullptr;
        if (key < p->key) p->left = removeRec(p->left, key, removed);
        else if (key > p->key) p->right = removeRec(p->right, key, removed);
        else {
            removed = true;
            if (!p->left) { Node* r = p->right; delete p; return r; }
            if (!p->right) { Node* l = p->left; delete p; return l; }
            Node* s = p->right; while (s->left) s = s->left;        // in-order successor
            p->key = s->key; p->val = s->val;
            bool dummy = false;
            p->right = removeRec(p->right, s->key, dummy);
        }
        return p;
    }
    template <class F> static void inorderRec(const Node* p, F& f) { if (!p) return; inorderRec(p->left, f); f(p->key, p->val); inorderRec(p->right, f); }
    static int heightRec(const Node* p) { if (!p) return 0; int a = heightRec(p->left), b = heightRec(p->right); return 1 + (a > b ? a : b); }
    static void destroy(Node* p) { if (!p) return; destroy(p->left); destroy(p->right); delete p; }
    Node* root_; int n_;
};
}
