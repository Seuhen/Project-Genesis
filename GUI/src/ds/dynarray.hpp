// Manually implemented growable array (replacement for std::vector in assessed code).
#pragma once
namespace ds {
template <class T>
class DynArray {
public:
    DynArray() : d_(nullptr), n_(0), cap_(0) {}
    DynArray(const DynArray& o) : d_(nullptr), n_(0), cap_(0) { copyFrom(o); }
    DynArray& operator=(const DynArray& o) { if (this != &o) copyFrom(o); return *this; }
    ~DynArray() { delete[] d_; }

    void push_back(const T& v) { if (n_ == cap_) grow(cap_ ? cap_ * 2 : 8); d_[n_++] = v; }
    bool pop_back(T& out) { if (!n_) return false; out = d_[--n_]; return true; }
    void removeAt(int i) { for (int k = i; k < n_ - 1; ++k) d_[k] = d_[k + 1]; --n_; }
    void swapRemove(int i) { d_[i] = d_[n_ - 1]; --n_; }
    void clear() { n_ = 0; }
    int size() const { return n_; }
    bool empty() const { return n_ == 0; }
    T& operator[](int i) { return d_[i]; }
    const T& operator[](int i) const { return d_[i]; }
    T* data() { return d_; }
    const T* data() const { return d_; }
private:
    void grow(int c) {
        T* nd = new T[c];
        for (int i = 0; i < n_; ++i) nd[i] = d_[i];
        delete[] d_; d_ = nd; cap_ = c;
    }
    void copyFrom(const DynArray& o) {
        if (o.n_ > cap_) { delete[] d_; d_ = new T[o.n_]; cap_ = o.n_; }
        for (int i = 0; i < o.n_; ++i) d_[i] = o.d_[i];
        n_ = o.n_;
    }
    T* d_; int n_; int cap_;
};
}
