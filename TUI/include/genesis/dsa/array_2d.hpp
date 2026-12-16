#ifndef GENESIS_DSA_ARRAY_2D_HPP
#define GENESIS_DSA_ARRAY_2D_HPP

#include <cstddef>
#include <memory>

namespace genesis::dsa {

// Owns Rows * Columns value-initialized elements for its entire lifetime.
// T must be default-constructible and copy-assignable for set() and fill().
template <typename T, std::size_t Rows, std::size_t Columns>
class Array2D {
    static_assert(Rows > 0 && Columns > 0, "Array2D dimensions must be positive");

public:
    static constexpr std::size_t rows() noexcept
    {
        return Rows;
    }

    static constexpr std::size_t columns() noexcept
    {
        return Columns;
    }

    static constexpr bool in_bounds(std::ptrdiff_t row, std::ptrdiff_t column) noexcept
    {
        // Reject negative coordinates before converting to unsigned dimension types.
        return row >= 0 && column >= 0
            && static_cast<std::size_t>(row) < Rows
            && static_cast<std::size_t>(column) < Columns;
    }

    // Invalid coordinates return nullptr. Borrowed cells stay at the same address
    // until this array is destroyed, but their values can change.
    T* get(std::ptrdiff_t row, std::ptrdiff_t column) noexcept
    {
        return in_bounds(row, column) ? std::addressof(elements_[row][column]) : nullptr;
    }

    const T* get(std::ptrdiff_t row, std::ptrdiff_t column) const noexcept
    {
        return in_bounds(row, column) ? std::addressof(elements_[row][column]) : nullptr;
    }

    // An invalid coordinate changes nothing. A throwing assignment may modify the
    // target cell; fill() may also leave cells updated before that assignment.
    bool set(std::ptrdiff_t row, std::ptrdiff_t column, const T& value)
    {
        T* element = get(row, column);
        if (element == nullptr) {
            return false;
        }
        *element = value;
        return true;
    }

    void fill(const T& value)
    {
        for (auto& row : elements_) {
            for (T& element : row) {
                element = value;
            }
        }
    }

private:
    T elements_[Rows][Columns]{};
};

} // namespace genesis::dsa

#endif
