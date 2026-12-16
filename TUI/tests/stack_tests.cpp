#include "genesis/dsa/stack.hpp"
#include "test_support.hpp"

#include <string>
#include <type_traits>

namespace {

using genesis::dsa::Stack;
using genesis::test::AssignmentProbe;
using genesis::test::TestChecks;

void test_lifo_and_limits(TestChecks& checks)
{
    Stack<int, 3> stack;
    static_assert(stack.capacity() == 3);
    int out = -1;
    checks.expect(stack.empty() && !stack.full() && stack.size() == 0, "stack starts empty");
    checks.expect(stack.peek() == nullptr, "peek returns null when empty");
    checks.expect(!stack.pop(out) && out == -1, "underflow does not change the output");
    checks.expect(stack.empty() && stack.size() == 0, "underflow does not change the stack");

    checks.expect(stack.push(1), "push the bottom entry");
    checks.expect(stack.push(2), "push the middle entry");
    checks.expect(stack.push(3), "push the top entry");
    checks.expect(stack.full() && stack.size() == 3, "all three slots can be filled");
    checks.expect(!stack.push(4) && stack.full() && stack.size() == 3,
                  "overflow leaves size and full state unchanged");
    checks.expect_value(stack.peek(), 3, "overflow does not replace the top");
    for (int expected = 3; expected > 0; --expected) {
        checks.expect(stack.pop(out) && out == expected, "pop follows LIFO order after overflow");
    }
    checks.expect(stack.empty() && stack.peek() == nullptr, "popping all entries empties the stack");
}

void test_capacity_one_and_reuse(TestChecks& checks)
{
    Stack<int, 1> stack;
    int out = -1;
    checks.expect(stack.push(7) && stack.full(), "the only slot can be filled");
    checks.expect(!stack.push(8), "capacity-one stack rejects a second entry");
    checks.expect(stack.pop(out) && out == 7 && stack.empty(), "the only entry can be popped");
    checks.expect(stack.push(9) && stack.full(), "the only slot can be reused after pop");
    stack.clear();
    stack.clear();
    checks.expect(stack.empty() && !stack.full() && stack.size() == 0 && stack.peek() == nullptr,
                  "clear is repeatable and resets access and count");
    checks.expect(!stack.pop(out) && out == 7, "a cleared stack does not return an old value");
    checks.expect(stack.push(10) && stack.pop(out) && out == 10, "stack can be reused after clear");
}

void test_const_access_and_non_integer(TestChecks& checks)
{
    Stack<std::string, 2> stack;
    const auto& view = stack;
    static_assert(std::is_same_v<decltype(view.peek()), const std::string*>);
    static_assert(std::is_same_v<decltype(stack.peek()), std::string*>);
    checks.expect(view.peek() == nullptr, "const peek returns null when empty");
    checks.expect(stack.push("wood"), "push a string");
    auto* value = stack.peek();
    checks.expect_value(value, "wood", "mutable peek returns the pushed string");
    if (value != nullptr) {
        *value = "stone";
    }
    checks.expect_value(view.peek(), "stone", "const peek sees the updated string");
    std::string out;
    checks.expect(stack.pop(out) && out == "stone", "pop copies the updated string");
}

void test_slot_lifetime(TestChecks& checks)
{
    AssignmentProbe out;
    const int baseline = AssignmentProbe::live_count;
    {
        Stack<AssignmentProbe, 2> stack;
        checks.expect(AssignmentProbe::live_count == baseline + 2, "both slots start alive");
        checks.expect(stack.push(out) && stack.push(out), "push into both existing slots");
        checks.expect(stack.pop(out), "pop a payload for the lifetime check");
        checks.expect(AssignmentProbe::live_count == baseline + 2, "pop keeps all slots alive");
        stack.clear();
        checks.expect(AssignmentProbe::live_count == baseline + 2, "clear keeps all slots alive");
    }
    checks.expect(AssignmentProbe::live_count == baseline, "stack destruction destroys its slots");
}

void test_throwing_assignments(TestChecks& checks)
{
    Stack<AssignmentProbe, 2> stack;
    AssignmentProbe input;
    input.value = 4;
    checks.expect(stack.push(input), "push a value before testing exceptions");
    const auto* top = stack.peek();

    input.value = 5;
    input.reject_assignment = true;
    checks.expect_assignment_failure([&] { stack.push(input); }, "push propagates assignment failure");
    checks.expect(stack.size() == 1 && top && stack.peek() == top && top->value == 4,
                  "failed push preserves the active top and count");

    AssignmentProbe out;
    out.reject_assignment = true;
    checks.expect_assignment_failure([&] { stack.pop(out); }, "pop propagates assignment failure");
    checks.expect(stack.size() == 1 && top && stack.peek() == top && top->value == 4,
                  "failed pop preserves the active top and count");

    input.reject_assignment = false;
    out.reject_assignment = false;
    checks.expect(stack.push(input) && stack.full(), "retry fills the stack");
    checks.expect(stack.pop(out) && out.value == 5, "retry keeps the new value on top");
    checks.expect(stack.pop(out) && out.value == 4 && stack.empty(), "retry keeps the original value");
}

} // namespace

int run_stack_suite()
{
    TestChecks checks;
    test_lifo_and_limits(checks);
    test_capacity_one_and_reuse(checks);
    test_const_access_and_non_integer(checks);
    test_slot_lifetime(checks);
    test_throwing_assignments(checks);
    return checks.finish("Stack");
}
