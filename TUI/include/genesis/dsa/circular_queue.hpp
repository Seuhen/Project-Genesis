#ifndef GENESIS_DSA_CIRCULAR_QUEUE_HPP
#define GENESIS_DSA_CIRCULAR_QUEUE_HPP

#include <cstddef>
#include <memory>
#include <utility>

namespace genesis::dsa {

// Owns Capacity value-initialized slots. T must be default-constructible;
// enqueue() and dequeue() use copy assignment. Dequeueing or clearing does not
// destroy slots or release resources held by their values.
template <typename T, std::size_t Capacity>
class CircularQueue {
    static_assert(Capacity > 0, "CircularQueue capacity must be positive");

public:
    bool enqueue(const T& value)
    {
        if (full()) {
            return false;
        }
        // Assign before advancing so a failed assignment leaves the queue intact.
        elements_[next_insertion_index_] = value;
        next_insertion_index_ = (next_insertion_index_ + 1) % Capacity;
        ++size_;
        return true;
    }

    // out must be outside this queue. On underflow it is unchanged. If its
    // assignment throws, it may change, but the queue remains unchanged.
    bool dequeue(T& out)
    {
        if (empty()) {
            return false;
        }
        out = std::as_const(elements_[front_index_]);
        front_index_ = (front_index_ + 1) % Capacity;
        --size_;
        return true;
    }

    // Borrow the front entry (nullptr when empty). Treat the pointer as invalid
    // once that entry is dequeued or the queue is cleared or destroyed.
    T* front() noexcept
    {
        return empty() ? nullptr : std::addressof(elements_[front_index_]);
    }

    const T* front() const noexcept
    {
        return empty() ? nullptr : std::addressof(elements_[front_index_]);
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

    // Visit occupied slots from front to back. The callback must not change the queue.
    template <typename Visitor>
    void for_each(Visitor visit) const
    {
        for (std::size_t offset = 0; offset < size_; ++offset) {
            const std::size_t index = (front_index_ + offset) % Capacity;
            visit(index, elements_[index]);
        }
    }

    void clear() noexcept
    {
        front_index_ = 0;
        next_insertion_index_ = 0;
        size_ = 0;
    }

private:
    T elements_[Capacity]{};
    std::size_t front_index_ = 0;
    std::size_t next_insertion_index_ = 0;
    // The two indices coincide when either empty or full; size_ distinguishes them.
    std::size_t size_ = 0;
};

} // namespace genesis::dsa

#endif
