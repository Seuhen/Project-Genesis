#ifndef GENESIS_DSA_STACK_HPP
#define GENESIS_DSA_STACK_HPP

#include <cstddef>
#include <memory>
#include <utility>

namespace genesis::dsa {

// Owns Capacity value-initialized slots. T must be default-constructible;
// push() and pop() use copy assignment. Popping or clearing does not destroy
// slots or release resources held by their values.
template <typename T, std::size_t Capacity>
class Stack {
    static_assert(Capacity > 0, "Stack capacity must be positive");

public:
    bool push(const T& value)
    {
        if (full()) {
            return false;
        }
        elements_[size_] = value;
        ++size_; // The slot becomes active only after assignment succeeds.
        return true;
    }

    // out must be outside this stack. On underflow it is unchanged. If its
    // assignment throws, it may change, but the stack remains unchanged.
    bool pop(T& out)
    {
        if (empty()) {
            return false;
        }
        out = std::as_const(elements_[size_ - 1]);
        --size_;
        return true;
    }

    // Borrow the top entry (nullptr when empty). Treat the pointer as invalid
    // once that entry is popped or the stack is cleared or destroyed.
    T* peek() noexcept
    {
        return empty() ? nullptr : std::addressof(elements_[size_ - 1]);
    }

    const T* peek() const noexcept
    {
        return empty() ? nullptr : std::addressof(elements_[size_ - 1]);
    }

    bool empty() const noexcept
    {
        return size_ == 0;
    }

    bool full() const noexcept
    {
        return size_ == Capacity;
    }

    std::size_t size() const noexcept
    {
        return size_;
    }

    static constexpr std::size_t capacity() noexcept
    {
        return Capacity;
    }

    void clear() noexcept
    {
        size_ = 0;
    }

private:
    T elements_[Capacity]{};
    std::size_t size_ = 0;
};

} // namespace genesis::dsa

#endif
