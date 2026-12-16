// Manually implemented array-backed stack (LIFO) with optional bounded capacity.
// When bounded and full, the oldest (bottom) element is discarded on push.
#pragma once
namespace ds {
template <class T>
class Stack {
public:
    explicit Stack(int maxCapacity = 0) : d_(nullptr), n_(0), cap_(0), max_(maxCapacity) {}
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;
    ~Stack() { delete[] d_; }
    void push(const T& v) {
        if (max_ > 0 && n_ == max_) { for (int i = 1; i < n_; ++i) d_[i - 1] = d_[i]; --n_; }
        if (n_ == cap_) grow(cap_ ? cap_ * 2 : 8);
        d_[n_++] = v;
    }
    bool pop(T& out) { if (!n_) return false; out = d_[--n_]; return true; }
    T* peek() { return n_ ? &d_[n_ - 1] : nullptr; }
    const T* peek() const { return n_ ? &d_[n_ - 1] : nullptr; }
    bool empty() const { return n_ == 0; }
    int size() const { return n_; }
    int capacity() const { return cap_; }
    void clear() { n_ = 0; }
    // i = 0 is the top of the stack.
    const T& fromTop(int i) const { return d_[n_ - 1 - i]; }
private:
    void grow(int c) { T* nd = new T[c]; for (int i = 0; i < n_; ++i) nd[i] = d_[i]; delete[] d_; d_ = nd; cap_ = c; }
    T* d_; int n_; int cap_; int max_;
};
}
