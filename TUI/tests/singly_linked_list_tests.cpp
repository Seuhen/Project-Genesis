#include "genesis/dsa/singly_linked_list.hpp"

#include <cstddef>
#include <initializer_list>
#include <iostream>
#include <string>
#include <type_traits>

namespace {

using genesis::dsa::SinglyLinkedList;

static_assert(!std::is_copy_constructible_v<SinglyLinkedList<int>>);
static_assert(!std::is_copy_assignable_v<SinglyLinkedList<int>>);
static_assert(!std::is_move_constructible_v<SinglyLinkedList<int>>);
static_assert(!std::is_move_assignable_v<SinglyLinkedList<int>>);

struct TestChecks {
    void expect(bool condition, const char* message)
    {
        if (!condition) {
            std::cerr << "FAIL: " << message << '\n';
            ++failures;
        }
    }

    int failures = 0;
};

auto equals(int expected)
{
    return [expected](const int& value) { return value == expected; };
}

void expect_values(TestChecks& checks, const SinglyLinkedList<int>& list,
                   std::initializer_list<int> expected, const char* message)
{
    auto next = expected.begin();
    bool matches = true;
    list.for_each([&](const int& value) {
        if (next == expected.end()) {
            matches = false;
        } else {
            matches = matches && value == *next;
            ++next;
        }
    });
    checks.expect(matches && next == expected.end(), message);
}

void test_empty_list(TestChecks& checks)
{
    SinglyLinkedList<int> list;
    checks.expect(list.empty() && list.size() == 0, "new list is empty");
    checks.expect(list.find_if(equals(1)) == nullptr, "empty lookup returns null");
    checks.expect(!list.erase_first_if(equals(1)), "empty removal returns false");
    expect_values(checks, list, {}, "empty traversal visits nothing");
    list.clear();
    list.clear();
    checks.expect(list.empty() && list.size() == 0, "clearing an empty list is repeatable");
}

void test_insertion_and_reuse(TestChecks& checks)
{
    SinglyLinkedList<int> list;
    list.push_back(3);
    checks.expect(!list.empty() && list.size() == 1, "first insertion makes a singleton");
    expect_values(checks, list, {3}, "first insertion is visible to traversal");
    list.push_back(1);
    list.push_back(2);
    checks.expect(list.size() == 3, "appending updates the count");
    expect_values(checks, list, {3, 1, 2}, "traversal follows insertion order");

    list.clear();
    checks.expect(list.empty() && list.size() == 0, "clear resets the count");
    expect_values(checks, list, {}, "clear removes the entire chain");
    list.push_back(4);
    list.push_back(5);
    checks.expect(list.size() == 2, "append after clear restarts the count");
    expect_values(checks, list, {4, 5}, "append after clear rebuilds both ends");
}

void test_removal_positions(TestChecks& checks)
{
    SinglyLinkedList<int> list;
    list.push_back(1);
    list.push_back(2);
    list.push_back(3);
    list.push_back(4);
    checks.expect(list.erase_first_if(equals(1)), "remove the head");
    expect_values(checks, list, {2, 3, 4}, "head removal advances the head");
    checks.expect(list.erase_first_if(equals(3)), "remove a middle node");
    expect_values(checks, list, {2, 4}, "middle removal reconnects its neighbors");
    checks.expect(list.erase_first_if(equals(4)), "remove the tail");
    expect_values(checks, list, {2}, "tail removal leaves the predecessor");
    checks.expect(list.size() == 1, "successful removals update the count");

    list.push_back(5);
    expect_values(checks, list, {2, 5}, "append after tail removal uses the new tail");
    checks.expect(list.erase_first_if(equals(2)), "remove the remaining old node");
    checks.expect(list.erase_first_if(equals(5)), "remove the only node");
    checks.expect(list.empty() && list.size() == 0, "singleton removal empties the list");
    expect_values(checks, list, {}, "singleton removal leaves no reachable nodes");
    list.push_back(6);
    expect_values(checks, list, {6}, "append after singleton removal resets both ends");
}

void test_duplicates_and_missing(TestChecks& checks)
{
    SinglyLinkedList<int> list;
    list.push_back(7);
    list.push_back(8);
    list.push_back(7);
    int* first = list.find_if(equals(7));
    checks.expect(first != nullptr, "find a duplicate value");
    if (first != nullptr) {
        *first = 9;
    }
    expect_values(checks, list, {9, 8, 7}, "mutable lookup finds the first duplicate");
    if (first != nullptr) {
        *first = 7;
    }

    checks.expect(list.erase_first_if(equals(7)), "erase a duplicate value");
    expect_values(checks, list, {8, 7}, "only the first duplicate was erased");
    checks.expect(list.find_if(equals(7)) != nullptr, "the other duplicate remains");
    checks.expect(list.find_if(equals(99)) == nullptr, "missing lookup returns null");
    checks.expect(!list.erase_first_if(equals(99)), "missing removal returns false");
    checks.expect(list.size() == 2, "missing removal leaves the count alone");
    expect_values(checks, list, {8, 7}, "missing removal leaves the links alone");
}

void test_const_lookup(TestChecks& checks)
{
    SinglyLinkedList<std::string> list;
    std::string source = "wood";
    list.push_back(source);
    source = "changed";
    const auto& const_list = list;
    const auto is_wood = [](const std::string& value) { return value == "wood"; };
    auto* found = const_list.find_if(is_wood);
    static_assert(std::is_same_v<decltype(found), const std::string*>);
    checks.expect(found != nullptr && *found == "wood", "const lookup finds an owned string copy");
    checks.expect(const_list.find_if([](const std::string&) { return false; }) == nullptr,
                  "const lookup on a missing value returns null");
}

struct CopyFailure {};

struct TrackedValue {
    explicit TrackedValue(int id, bool reject_copy = false)
        : id(id), reject_copy(reject_copy)
    {
        ++live_count;
    }

    TrackedValue(const TrackedValue& other)
        : id(other.id), reject_copy(other.reject_copy)
    {
        if (reject_copy) {
            throw CopyFailure{};
        }
        ++live_count;
    }

    ~TrackedValue()
    {
        --live_count;
    }

    int id;
    bool reject_copy;
    inline static int live_count = 0;
};

auto has_id(int id)
{
    return [id](const TrackedValue& value) { return value.id == id; };
}

void test_payload_lifetime(TestChecks& checks)
{
    const TrackedValue source{1};
    const int baseline = TrackedValue::live_count;
    {
        SinglyLinkedList<TrackedValue> list;
        list.push_back(source);
        list.push_back(source);
        checks.expect(TrackedValue::live_count == baseline + 2, "each node owns a payload");
        checks.expect(list.erase_first_if(has_id(1)), "remove a tracked payload");
        checks.expect(TrackedValue::live_count == baseline + 1, "erase destroys one payload");
        list.push_back(source);
        list.clear();
        checks.expect(TrackedValue::live_count == baseline, "clear destroys all remaining payloads");
        list.push_back(source);
        list.push_back(source);
    }
    checks.expect(TrackedValue::live_count == baseline, "list destruction frees its payloads");
}

void test_throwing_copy(TestChecks& checks)
{
    const TrackedValue valid{1};
    const TrackedValue rejected{2, true};
    const int baseline = TrackedValue::live_count;
    SinglyLinkedList<TrackedValue> list;

    const auto try_rejected_append = [&]() {
        try {
            list.push_back(rejected);
        } catch (const CopyFailure&) {
            return true;
        }
        return false;
    };

    checks.expect(try_rejected_append(), "copy failure propagates on an empty list");
    checks.expect(list.empty() && list.size() == 0, "failed first append leaves the list empty");
    checks.expect(list.find_if(has_id(2)) == nullptr, "failed first append leaves no node");
    checks.expect(TrackedValue::live_count == baseline, "failed first append leaves no live payload");

    list.push_back(valid);
    const auto* head = list.find_if(has_id(1));
    checks.expect(try_rejected_append(), "copy failure propagates on a nonempty list");
    checks.expect(list.size() == 1 && head != nullptr && list.find_if(has_id(1)) == head,
                  "failed append preserves the existing node and count");
    checks.expect(list.find_if(has_id(2)) == nullptr, "failed append does not link a new node");
    checks.expect(TrackedValue::live_count == baseline + 1, "failed append preserves live payloads");

    const TrackedValue last{3};
    list.push_back(last);
    const int expected_ids[] = {1, 3};
    std::size_t index = 0;
    list.for_each([&](const TrackedValue& value) {
        checks.expect(index < 2 && value.id == expected_ids[index],
                      "append after copy failure preserves order");
        ++index;
    });
    checks.expect(list.size() == 2 && index == 2, "append after copy failure leaves two nodes");
}

} // namespace

int run_singly_linked_list_suite()
{
    TestChecks checks;
    test_empty_list(checks);
    test_insertion_and_reuse(checks);
    test_removal_positions(checks);
    test_duplicates_and_missing(checks);
    test_const_lookup(checks);
    test_payload_lifetime(checks);
    test_throwing_copy(checks);

    if (checks.failures != 0) {
        std::cerr << checks.failures << " linked-list check(s) failed.\n";
        return 1;
    }
    std::cout << "All 7 singly linked list test cases passed.\n";
    return 0;
}
