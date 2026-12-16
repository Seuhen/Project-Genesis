// Manually implemented 2D array stored in one contiguous block (row-major).
#pragma once
namespace ds {
template <class T>
class Grid2D {
public:
    Grid2D() : w_(0), h_(0), d_(nullptr) {}
    Grid2D(int w, int h, const T& fill = T()) : w_(0), h_(0), d_(nullptr) { resize(w, h, fill); }
    Grid2D(const Grid2D&) = delete;
    Grid2D& operator=(const Grid2D&) = delete;
    ~Grid2D() { delete[] d_; }
    void resize(int w, int h, const T& fill = T()) {
        delete[] d_; w_ = w; h_ = h; d_ = new T[(size_t)w * h];
        for (int i = 0; i < w * h; ++i) d_[i] = fill;
    }
    void fill(const T& v) { for (int i = 0; i < w_ * h_; ++i) d_[i] = v; }
    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < w_ && y < h_; }
    T& at(int x, int y) { return d_[y * w_ + x]; }
    const T& at(int x, int y) const { return d_[y * w_ + x]; }
    T& flat(int i) { return d_[i]; }
    int w() const { return w_; }
    int h() const { return h_; }
private:
    int w_, h_; T* d_;
};
}
