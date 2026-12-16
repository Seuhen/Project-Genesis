#include "genesis/dsa/binary_search_tree.hpp"
#include "test_support.hpp"

#include <cstddef>
#include <functional>
#include <initializer_list>
#include <string>
#include <type_traits>

namespace {

using genesis::dsa::BinarySearchTree;
using genesis::test::TestChecks;

template <typename Tree>
void expect_order(TestChecks& checks, const Tree& tree, std::initializer_list<int> expected)
{
    auto next = expected.begin();
    tree.for_each_in_order([&](int key, const auto&) {
        checks.expect(next != expected.end() && key == *next, "in-order traversal visits expected keys");
        if (next != expected.end()) {
            ++next;
        }
    });
    checks.expect(next == expected.end(), "in-order traversal is complete");
}

void test_insert_and_find(TestChecks& checks)
{
    using Tree = BinarySearchTree<int, std::string>;
    static_assert(!std::is_copy_constructible_v<Tree> && !std::is_copy_assignable_v<Tree>);
    static_assert(!std::is_move_constructible_v<Tree> && !std::is_move_assignable_v<Tree>);
    Tree tree;
    checks.expect(tree.empty() && tree.size() == 0, "a new tree is empty");
    checks.expect(!tree.find(1) && !tree.erase(1), "search and removal fail on an empty tree");
    expect_order(checks, tree, {});
    tree.clear();
    checks.expect(tree.insert(8, "root") && tree.insert(3, "left") && tree.insert(10, "right"),
                  "insert keys on both sides");
    checks.expect(!tree.insert(3, "replacement") && tree.size() == 3, "duplicates do not replace values");
    std::string* left = tree.find(3);
    checks.expect_value(left, "left", "search returns the original value");
    if (left) {
        *left = "changed";
    }
    const auto& view = tree;
    static_assert(std::is_same_v<decltype(view.find(3)), const std::string*>);
    checks.expect_value(view.find(3), "changed", "const lookup sees the edited value");
    checks.expect(!view.find(7), "a missing key returns nullptr");
    expect_order(checks, tree, {3, 8, 10});

    BinarySearchTree<int, int, std::greater<int>> descending;
    checks.expect(descending.insert(2, 2) && descending.insert(1, 1) && descending.insert(3, 3),
                  "insert with a custom ordering");
    expect_order(checks, descending, {3, 2, 1});
    checks.expect_value(descending.find(3), 3, "search uses the custom ordering");
}

void test_deletion_cases(TestChecks& checks)
{
    BinarySearchTree<int, int> tree;
    for (const int key : {50, 30, 70, 20, 40, 60, 80, 55, 65, 57}) {
        checks.expect(tree.insert(key, key * 2), "insert deletion fixture key");
    }
    checks.expect(tree.erase(20) && !tree.find(20), "erase a leaf");
    checks.expect(tree.erase(30) && !tree.find(30), "erase a node with one right child");
    checks.expect_value(tree.find(40), 80, "the only child survives its parent's deletion");
    const int* successor = tree.find(55);
    const int* successor_child = tree.find(57);
    checks.expect(tree.erase(50) && !tree.find(50) && tree.size() == 7,
                  "erase the root using a deeper successor");
    checks.expect(successor && successor_child && tree.find(55) == successor && tree.find(57) == successor_child,
                  "the successor and its right child keep their addresses");
    expect_order(checks, tree, {40, 55, 57, 60, 65, 70, 80});
    checks.expect(tree.erase(70) && !tree.find(70), "erase a two-child node whose successor is its right child");
    expect_order(checks, tree, {40, 55, 57, 60, 65, 80});
    checks.expect(!tree.erase(99) && tree.size() == 6, "missing removal leaves the tree unchanged");

    tree.clear();
    checks.expect(tree.empty() && !tree.find(55), "clear releases all nodes and resets the root");
    checks.expect(tree.insert(2, 2) && tree.insert(1, 1) && tree.erase(2),
                  "replace a root with its sole left child");
    expect_order(checks, tree, {1});
    checks.expect(tree.erase(1) && tree.empty(), "remove a leaf root and empty the tree");
    checks.expect(tree.insert(2, 2) && tree.insert(3, 3) && tree.erase(2),
                  "replace a root with its sole right child");
    expect_order(checks, tree, {3});
}

struct CopyFailed {};

struct TrackedValue {
    explicit TrackedValue(bool reject_copy = false) : reject_copy(reject_copy)
    {
        ++live;
    }

    TrackedValue(const TrackedValue& other) : reject_copy(other.reject_copy)
    {
        if (reject_copy) {
            throw CopyFailed{};
        }
        ++live;
    }

    TrackedValue& operator=(const TrackedValue&) = delete;

    ~TrackedValue() { --live; }

    bool reject_copy;
    inline static int live = 0;
};

void test_lifetimes(TestChecks& checks)
{
    const TrackedValue value;
    const TrackedValue rejected(true);
    const int baseline = TrackedValue::live;
    {
        BinarySearchTree<int, TrackedValue> tree;
        checks.expect(tree.insert(2, value) && tree.insert(1, value) && tree.insert(3, value),
                      "tree copies its stored values");
        checks.expect(TrackedValue::live == baseline + 3, "the tree owns three live records");
        bool threw = false;
        try {
            tree.insert(4, rejected);
        } catch (const CopyFailed&) {
            threw = true;
        }
        checks.expect(threw && tree.size() == 3 && !tree.find(4) && TrackedValue::live == baseline + 3,
                      "a throwing insertion leaves no partial node");
        checks.expect(tree.erase(2) && TrackedValue::live == baseline + 2,
                      "deleting a two-child node releases only its value without assignment");
        tree.clear();
        tree.clear();
        checks.expect(tree.empty() && TrackedValue::live == baseline, "clear destroys each remaining record once");
        checks.expect(tree.insert(5, value), "the cleared tree can be reused");
    }
    checks.expect(TrackedValue::live == baseline, "the destructor releases an uncleared tree");
}

void test_skew(TestChecks& checks)
{
    constexpr int count = 2048;
    BinarySearchTree<int, int> tree;
    for (int key = 0; key < count; ++key) {
        checks.expect(tree.insert(key, key), "sorted input builds a skewed tree");
    }
    checks.expect_value(tree.find(count - 1), count - 1, "find the deepest node in a skewed tree");
    int next = 0;
    tree.for_each_in_order([&](int key, int) {
        checks.expect(key == next, "skewed traversal stays sorted");
        ++next;
    });
    checks.expect(next == count, "skewed traversal visits every node");
    tree.clear();
    checks.expect(tree.empty() && tree.insert(0, 0), "iterative clear frees a skewed tree for reuse");
}

} // namespace

int run_binary_search_tree_suite()
{
    TestChecks checks;
    test_insert_and_find(checks);
    test_deletion_cases(checks);
    test_lifetimes(checks);
    test_skew(checks);
    return checks.finish("Binary search tree");
}
