#include "genesis/dsa/hash_table.hpp"
#include "test_support.hpp"

#include <cstddef>
#include <string>
#include <type_traits>

namespace {

using genesis::dsa::HashInsertResult;
using genesis::dsa::HashTable;
using genesis::test::TestChecks;

struct LastBucket {
    std::size_t operator()(int) const noexcept { return 4; }
};

void test_collision_and_capacity(TestChecks& checks)
{
    using Table = HashTable<int, std::string, 5, LastBucket>;
    static_assert(!std::is_copy_constructible_v<Table> && !std::is_move_constructible_v<Table>);
    static_assert(Table::capacity() == 5);
    Table table;
    checks.expect(table.empty() && table.size() == 0 && table.load_factor() == 0,
                  "the new table is empty");
    checks.expect(!table.find(1) && !table.erase(1), "missing operations on an empty table are safe");
    checks.expect(table.insert(1, "first") == HashInsertResult::Inserted
                      && table.insert(2, "second") == HashInsertResult::Inserted
                      && table.insert(3, "third") == HashInsertResult::Inserted,
                  "colliding inserts wrap around from the last bucket");
    const auto& view = table;
    static_assert(std::is_same_v<decltype(view.find(2)), const std::string*>);
    checks.expect_value(view.find(2), "second", "look up a wrapped key");
    checks.expect(table.erase(1) && !table.find(1), "deletion leaves a tombstone");
    checks.expect_value(table.find(3), "third", "search continues across a tombstone");
    checks.expect(table.insert(3, "duplicate") == HashInsertResult::DuplicateKey,
                  "insertion probes past the tombstone before rejecting a duplicate");
    checks.expect_value(table.find(3), "third", "a rejected duplicate leaves the value alone");
    checks.expect(table.insert(4, "reuse") == HashInsertResult::Inserted
                      && table.insert(5, "five") == HashInsertResult::Inserted
                      && table.insert(6, "six") == HashInsertResult::Inserted,
                  "reuse the deleted slot and fill every bucket");
    checks.expect(table.size() == 5 && table.load_factor() == 1, "the table reports its full load");
    checks.expect(table.insert(3, "duplicate") == HashInsertResult::DuplicateKey
                      && table.insert(7, "full") == HashInsertResult::Full,
                  "distinguish duplicate and full results in a full table");
    checks.expect(!table.find(99) && !table.erase(99) && table.size() == 5,
                  "a full-table miss stops after a complete probe");
    checks.expect(table.erase(2) && table.insert(7, "reused again") == HashInsertResult::Inserted,
                  "reuse a tombstone even when no never-used bucket remains");
    checks.expect_value(table.find(6), "six", "later entries remain searchable after reuse");
    checks.expect_value(table.find(7), "reused again", "new entry is reachable after wraparound");
    table.clear();
    checks.expect(table.empty() && !table.find(7) && table.load_factor() == 0, "clear removes all entries");
    checks.expect(table.insert(3, "new") == HashInsertResult::Inserted, "the cleared table is reusable");
    checks.expect_value(table.find(3), "new", "reinserted keys have new values");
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
        HashTable<int, TrackedValue, 1, LastBucket> table;
        checks.expect(TrackedValue::live == baseline, "unused slots do not create payloads");
        checks.expect(table.insert(1, value) == HashInsertResult::Inserted && TrackedValue::live == baseline + 1,
                      "insertion constructs the owned value");
        checks.expect(table.erase(1) && table.empty() && TrackedValue::live == baseline,
                      "a tombstone does not keep a deleted record alive");
        bool threw = false;
        try {
            table.insert(2, rejected);
        } catch (const CopyFailed&) {
            threw = true;
        }
        checks.expect(threw && table.empty() && !table.find(2) && TrackedValue::live == baseline,
                      "throwing copy into a tombstone leaves it reusable and empty");
        checks.expect(table.insert(2, value) == HashInsertResult::Inserted, "reuse a tombstone after failure");
        table.clear();
        table.clear();
        checks.expect(table.empty() && TrackedValue::live == baseline, "clear destroys live records once");
        checks.expect(table.insert(3, value) == HashInsertResult::Inserted, "capacity-one table is reusable");
    }
    checks.expect(TrackedValue::live == baseline, "destruction releases remaining records");
}

} // namespace

int run_hash_table_suite()
{
    TestChecks checks;
    test_collision_and_capacity(checks);
    test_lifetimes(checks);
    return checks.finish("Linear probing hash table");
}
