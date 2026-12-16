// Manually implemented hash table: djb2 string hash, separate chaining, automatic rehash.
#pragma once
#include <string>
namespace ds {
template <class V>
class HashTable {
public:
    struct Node { std::string key; V val; Node* next; };
    explicit HashTable(int buckets = 11) : b_(nullptr), nb_(buckets), n_(0) { alloc(nb_); }
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    ~HashTable() { freeAll(); }

    static unsigned long hashString(const std::string& s) {
        unsigned long h = 5381;
        for (unsigned char c : s) h = ((h << 5) + h) + c;
        return h;
    }
    void put(const std::string& key, const V& v) {
        int i = (int)(hashString(key) % nb_);
        for (Node* p = b_[i]; p; p = p->next) if (p->key == key) { p->val = v; return; }
        b_[i] = new Node{key, v, b_[i]}; ++n_;
        if (n_ * 4 > nb_ * 3) rehash(nb_ * 2 + 1);
    }
    V* get(const std::string& key) {
        int i = (int)(hashString(key) % nb_);
        for (Node* p = b_[i]; p; p = p->next) if (p->key == key) return &p->val;
        return nullptr;
    }
    const V* get(const std::string& key) const { return const_cast<HashTable*>(this)->get(key); }
    bool contains(const std::string& key) const { return get(key) != nullptr; }
    bool remove(const std::string& key) {
        int i = (int)(hashString(key) % nb_);
        Node* prev = nullptr;
        for (Node* p = b_[i]; p; prev = p, p = p->next) {
            if (p->key != key) continue;
            if (prev) prev->next = p->next; else b_[i] = p->next;
            delete p; --n_; return true;
        }
        return false;
    }
    void clear() { freeAll(); nb_ = 11; alloc(nb_); n_ = 0; }
    int size() const { return n_; }
    int bucketCount() const { return nb_; }
    const Node* bucketHead(int i) const { return b_[i]; }
    int bucketLength(int i) const { int c = 0; for (Node* p = b_[i]; p; p = p->next) ++c; return c; }
    // Entries that share a bucket with an earlier entry (a measure of collisions).
    int collisions() const { int c = 0; for (int i = 0; i < nb_; ++i) { int l = bucketLength(i); if (l > 1) c += l - 1; } return c; }
    template <class F> void forEach(F f) const { for (int i = 0; i < nb_; ++i) for (Node* p = b_[i]; p; p = p->next) f(p->key, p->val); }
private:
    void alloc(int n) { b_ = new Node*[n]; for (int i = 0; i < n; ++i) b_[i] = nullptr; }
    void freeAll() {
        for (int i = 0; i < nb_; ++i) { Node* p = b_[i]; while (p) { Node* nx = p->next; delete p; p = nx; } }
        delete[] b_; b_ = nullptr;
    }
    void rehash(int newNb) {
        Node** old = b_; int oldN = nb_;
        nb_ = newNb; alloc(nb_);
        for (int i = 0; i < oldN; ++i) {
            Node* p = old[i];
            while (p) { Node* nx = p->next; int j = (int)(hashString(p->key) % nb_); p->next = b_[j]; b_[j] = p; p = nx; }
        }
        delete[] old;
    }
    Node** b_; int nb_; int n_;
};
}
