#include "genesis/dsa/array_2d.hpp"
#include "test_support.hpp"

#include <cstddef>
#include <limits>
#include <string>
#include <type_traits>

namespace {

using genesis::dsa::Array2D;
using genesis::test::AssignmentProbe;
using genesis::test::TestChecks;

void test_initialization_and_fill(TestChecks& checks)
{
    Array2D<int, 2, 3> array;
    static_assert(array.rows() == 2 && array.columns() == 3);
    for (std::ptrdiff_t row = 0; row < 2; ++row) {
        for (std::ptrdiff_t column = 0; column < 3; ++column) {
            checks.expect_value(array.get(row, column), 0, "each cell starts value-initialized");
        }
    }

    checks.expect(array.set(0, 1, 4), "set an individual cell");
    checks.expect_value(array.get(0, 1), 4, "get the updated cell");
    checks.expect_value(array.get(1, 0), 0, "a set leaves other cells alone");
    array.fill(7);
    for (std::ptrdiff_t row = 0; row < 2; ++row) {
        for (std::ptrdiff_t column = 0; column < 3; ++column) {
            checks.expect_value(array.get(row, column), 7, "fill assigns every cell");
        }
    }
    checks.expect(array.set(1, 2, 8), "set can reuse a filled cell");
    checks.expect_value(array.get(1, 2), 8, "get a cell after fill and set");
}

void test_boundaries(TestChecks& checks)
{
    Array2D<int, 2, 3> array;
    const auto& view = array;
    array.fill(9);
    checks.expect(array.in_bounds(0, 0) && array.in_bounds(1, 2),
                  "origin and last cell are in bounds");
    const std::ptrdiff_t invalid[][2] = {
        {-1, 0}, {0, -1}, {2, 0}, {0, 3}, {2, 3},
        {std::numeric_limits<std::ptrdiff_t>::min(), 0},
        {0, std::numeric_limits<std::ptrdiff_t>::max()}
    };
    for (const auto& coordinates : invalid) {
        const auto row = coordinates[0];
        const auto column = coordinates[1];
        checks.expect(!array.in_bounds(row, column), "reject an out-of-range coordinate");
        checks.expect(array.get(row, column) == nullptr && view.get(row, column) == nullptr,
                      "mutable and const get reject an out-of-range coordinate");
        checks.expect(!array.set(row, column, 0), "set fails for an out-of-range coordinate");
    }
    for (std::ptrdiff_t row = 0; row < 2; ++row) {
        for (std::ptrdiff_t column = 0; column < 3; ++column) {
            checks.expect_value(view.get(row, column), 9, "failed sets leave cells untouched");
        }
    }
}

void test_const_access_and_non_integer(TestChecks& checks)
{
    Array2D<std::string, 1, 1> array;
    auto* cell = array.get(0, 0);
    static_assert(std::is_same_v<decltype(cell), std::string*>);
    checks.expect_value(cell, "", "a string cell starts empty");
    if (cell != nullptr) {
        *cell = "wood";
    }
    const auto& view = array;
    const auto* read_only_cell = view.get(0, 0);
    static_assert(std::is_same_v<decltype(view.get(0, 0)), const std::string*>);
    checks.expect_value(read_only_cell, "wood", "const access sees the mutable update");
    array.fill("stone");
    checks.expect(view.get(0, 0) == read_only_cell, "fill preserves the borrowed cell address");
    checks.expect_value(read_only_cell, "stone", "a borrowed cell reflects fill");
}

void test_throwing_fill(TestChecks& checks)
{
    Array2D<AssignmentProbe, 1, 3> array;
    auto* first = array.get(0, 0);
    auto* second = array.get(0, 1);
    auto* third = array.get(0, 2);
    checks.expect(first && second && third, "all three cells are accessible before fill");
    if (!first || !second || !third) {
        return;
    }
    AssignmentProbe source;
    source.value = 5;
    second->reject_assignment = true;
    checks.expect_assignment_failure([&] { array.fill(source); }, "fill propagates assignment failure");
    checks.expect(first->value == 5 && third->value == 0,
                  "failed fill leaves the assigned prefix and does not reach the final cell");
    second->reject_assignment = false;
    checks.expect(array.set(0, 1, source), "the array can be reused after a failed fill");
}

} // namespace

int run_array_2d_suite()
{
    TestChecks checks;
    test_initialization_and_fill(checks);
    test_boundaries(checks);
    test_const_access_and_non_integer(checks);
    test_throwing_fill(checks);
    return checks.finish("Array2D");
}
