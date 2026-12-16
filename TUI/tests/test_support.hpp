#ifndef GENESIS_TEST_SUPPORT_HPP
#define GENESIS_TEST_SUPPORT_HPP

#include <iostream>

namespace genesis::test {

struct AssignmentFailure {};

// Tracks native slot lifetimes and can throw after changing the destination.
struct AssignmentProbe {
    AssignmentProbe()
    {
        ++live_count;
    }

    AssignmentProbe(const AssignmentProbe&) = delete;

    AssignmentProbe& operator=(const AssignmentProbe& other)
    {
        value = other.value;
        if (reject_assignment || other.reject_assignment) {
            throw AssignmentFailure{};
        }
        return *this;
    }

    ~AssignmentProbe()
    {
        --live_count;
    }

    int value = 0;
    bool reject_assignment = false;
    inline static int live_count = 0;
};

class TestChecks {
public:
    void expect(bool condition, const char* message)
    {
        if (!condition) {
            std::cerr << "FAIL: " << message << '\n';
            ++failures_;
        }
    }

    template <typename T, typename Expected>
    void expect_value(const T* found, const Expected& expected, const char* message)
    {
        expect(found != nullptr && *found == expected, message);
    }

    template <typename Operation>
    void expect_assignment_failure(Operation operation, const char* message)
    {
        try {
            operation();
        } catch (const AssignmentFailure&) {
            return;
        }
        expect(false, message);
    }

    int finish(const char* suite_name) const
    {
        if (failures_ != 0) {
            std::cerr << suite_name << ": " << failures_ << " check(s) failed.\n";
            return 1;
        }
        std::cout << suite_name << ": all checks passed.\n";
        return 0;
    }

private:
    int failures_ = 0;
};

} // namespace genesis::test

#endif
