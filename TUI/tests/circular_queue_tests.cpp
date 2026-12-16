#include "genesis/dsa/circular_queue.hpp"
#include "test_support.hpp"

#include <string>
#include <type_traits>

namespace {

using genesis::dsa::CircularQueue;
using genesis::test::AssignmentProbe;
using genesis::test::TestChecks;

void test_fifo_and_limits(TestChecks& checks)
{
    CircularQueue<int, 3> queue;
    static_assert(queue.capacity() == 3);
    int out = -1;
    checks.expect(queue.empty() && !queue.full() && queue.size() == 0, "queue starts empty");
    checks.expect(queue.front() == nullptr, "front returns null when empty");
    checks.expect(!queue.dequeue(out) && out == -1, "underflow does not change the output");
    checks.expect(queue.empty() && queue.size() == 0, "underflow does not change the queue");

    checks.expect(queue.enqueue(1), "enqueue the first entry");
    checks.expect(queue.enqueue(2), "enqueue the second entry");
    checks.expect(queue.enqueue(3), "enqueue the third entry");
    checks.expect(queue.full() && queue.size() == 3, "all three slots can be filled");
    checks.expect(!queue.enqueue(4) && queue.full() && queue.size() == 3,
                  "overflow leaves size and full state unchanged");
    checks.expect_value(queue.front(), 1, "overflow does not replace the front");
    for (int expected = 1; expected <= 3; ++expected) {
        checks.expect(queue.dequeue(out) && out == expected, "dequeue follows FIFO order after overflow");
    }
    checks.expect(queue.empty() && queue.front() == nullptr, "dequeueing all entries empties the queue");
}

void test_repeated_wraparound(TestChecks& checks)
{
    CircularQueue<int, 3> queue;
    checks.expect(queue.enqueue(0) && queue.enqueue(1) && queue.enqueue(2), "fill the ring");
    int out = -1;
    for (int next = 3; next < 21; ++next) {
        checks.expect_value(queue.front(), next - 3, "front follows FIFO while wrapping");
        checks.expect(queue.dequeue(out) && out == next - 3, "dequeue the oldest entry while wrapping");
        checks.expect(!queue.full() && queue.size() == 2, "dequeue reopens one ring slot");
        checks.expect(queue.enqueue(next) && queue.full(), "enqueue reuses the free ring slot");
    }
    for (int expected = 18; expected < 21; ++expected) {
        checks.expect(queue.dequeue(out) && out == expected, "drain the wrapped ring in FIFO order");
    }
    checks.expect(queue.empty() && queue.size() == 0, "drained ring is empty");
}

void test_capacity_one_and_clear(TestChecks& checks)
{
    CircularQueue<int, 1> single;
    int out = -1;
    checks.expect(single.enqueue(7) && single.full(), "the only queue slot can be filled");
    checks.expect(!single.enqueue(8), "capacity-one queue rejects a second entry");
    checks.expect(single.dequeue(out) && out == 7 && single.empty(), "the only entry can be dequeued");
    checks.expect(single.enqueue(9) && single.full(), "the only slot can be reused");
    single.clear();
    checks.expect(!single.dequeue(out) && out == 7, "a cleared queue does not return an old value");

    CircularQueue<int, 3> queue;
    checks.expect(queue.enqueue(1) && queue.enqueue(2), "seed a queue before clearing");
    checks.expect(queue.dequeue(out) && out == 1, "advance the front before clearing");
    checks.expect(queue.enqueue(3) && queue.enqueue(4), "wrap the insertion index before clearing");
    queue.clear();
    queue.clear();
    checks.expect(queue.empty() && !queue.full() && queue.size() == 0 && queue.front() == nullptr,
                  "clear is repeatable and resets access and count");
    checks.expect(queue.enqueue(5) && queue.enqueue(6) && queue.enqueue(7) && queue.full(),
                  "the cleared ring can reuse all slots");
    for (int expected = 5; expected <= 7; ++expected) {
        checks.expect(queue.dequeue(out) && out == expected, "the reused ring retains FIFO order");
    }
}

void test_const_access_and_non_integer(TestChecks& checks)
{
    CircularQueue<std::string, 2> queue;
    const auto& view = queue;
    static_assert(std::is_same_v<decltype(view.front()), const std::string*>);
    static_assert(std::is_same_v<decltype(queue.front()), std::string*>);
    checks.expect(view.front() == nullptr, "const front returns null when empty");
    checks.expect(queue.enqueue("wood"), "enqueue a string");
    auto* value = queue.front();
    checks.expect_value(value, "wood", "mutable front returns the enqueued string");
    if (value != nullptr) {
        *value = "stone";
    }
    checks.expect(queue.enqueue("water"), "enqueue after borrowing the front");
    checks.expect(view.front() == value, "enqueue preserves the borrowed front address");
    checks.expect_value(view.front(), "stone", "const front sees the updated string");
    std::string out;
    checks.expect(queue.dequeue(out) && out == "stone", "dequeue copies the updated string first");
    checks.expect(queue.dequeue(out) && out == "water", "dequeue copies the second string next");
}

void test_slot_lifetime(TestChecks& checks)
{
    AssignmentProbe out;
    const int baseline = AssignmentProbe::live_count;
    {
        CircularQueue<AssignmentProbe, 2> queue;
        checks.expect(AssignmentProbe::live_count == baseline + 2, "both queue slots start alive");
        checks.expect(queue.enqueue(out) && queue.enqueue(out), "enqueue into both existing slots");
        checks.expect(queue.dequeue(out), "dequeue a payload for the lifetime check");
        checks.expect(AssignmentProbe::live_count == baseline + 2, "dequeue keeps all slots alive");
        queue.clear();
        checks.expect(AssignmentProbe::live_count == baseline + 2, "clear keeps all slots alive");
    }
    checks.expect(AssignmentProbe::live_count == baseline, "queue destruction destroys its slots");
}

void test_throwing_assignments(TestChecks& checks)
{
    CircularQueue<AssignmentProbe, 2> queue;
    AssignmentProbe input;
    input.value = 4;
    checks.expect(queue.enqueue(input), "enqueue a value before testing exceptions");
    const auto* front = queue.front();

    input.value = 5;
    input.reject_assignment = true;
    checks.expect_assignment_failure([&] { queue.enqueue(input); }, "enqueue propagates assignment failure");
    checks.expect(queue.size() == 1 && front && queue.front() == front && front->value == 4,
                  "failed enqueue preserves the front and count");

    AssignmentProbe out;
    out.reject_assignment = true;
    checks.expect_assignment_failure([&] { queue.dequeue(out); }, "dequeue propagates assignment failure");
    checks.expect(queue.size() == 1 && front && queue.front() == front && front->value == 4,
                  "failed dequeue preserves the front and count");

    input.reject_assignment = false;
    out.reject_assignment = false;
    checks.expect(queue.enqueue(input) && queue.full(), "retry fills the queue");
    checks.expect(queue.dequeue(out) && out.value == 4, "retry keeps the original entry first");
    checks.expect(queue.dequeue(out) && out.value == 5 && queue.empty(), "retry keeps the new entry second");
}

} // namespace

int run_circular_queue_suite()
{
    TestChecks checks;
    test_fifo_and_limits(checks);
    test_repeated_wraparound(checks);
    test_capacity_one_and_clear(checks);
    test_const_access_and_non_integer(checks);
    test_slot_lifetime(checks);
    test_throwing_assignments(checks);
    return checks.finish("CircularQueue");
}
