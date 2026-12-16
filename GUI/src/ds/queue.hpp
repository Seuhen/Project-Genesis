// Manually implemented circular-buffer queue (FIFO) that grows on demand.
#pragma once
namespace ds {
template <class T>
class Queue {
public:
    Queue() : d_(nullptr), head_(0), n_(0), cap_(0) {}
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
    ~Queue() { delete[] d_; }
    void enqueue(const T& v) {
        if (n_ == cap_) grow(cap_ ? cap_ * 2 : 8);
        d_[(head_ + n_) % cap_] = v; ++n_;
    }
    bool dequeue(T& out) {
        if (!n_) return false;
        out = d_[head_]; head_ = (head_ + 1) % cap_; --n_;
        return true;
    }
    T* front() { return n_ ? &d_[head_] : nullptr; }
    const T* front() const { return n_ ? &d_[head_] : nullptr; }
    bool empty() const { return n_ == 0; }
    int size() const { return n_; }
    int capacity() const { return cap_; }
    void clear() { head_ = 0; n_ = 0; }
    // i = 0 is the front of the queue.
    const T& at(int i) const { return d_[(head_ + i) % cap_]; }
    T& at(int i) { return d_[(head_ + i) % cap_]; }
private:
    void grow(int c) {
        T* nd = new T[c];
        for (int i = 0; i < n_; ++i) nd[i] = d_[(head_ + i) % cap_];
        delete[] d_; d_ = nd; cap_ = c; head_ = 0;
    }
    T* d_; int head_; int n_; int cap_;
};
}
