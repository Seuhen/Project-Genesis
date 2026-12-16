#ifndef GENESIS_DSA_HASH_TABLE_HPP
#define GENESIS_DSA_HASH_TABLE_HPP

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <utility>

namespace genesis::dsa {

enum class HashInsertResult { Inserted, DuplicateKey, Full };
enum class HashSlotState { Empty, Occupied, Tombstone };

// Fixed-capacity open addressing. Equivalent keys must hash to the same value;
// equality still compares the actual keys. There is no automatic resizing.
template <typename Key, typename Value, std::size_t Capacity, typename Hash,
          typename KeyEqual = std::equal_to<Key>>
class HashTable {
    static_assert(Capacity > 0, "Hash table capacity must be positive");

public:
    explicit HashTable(Hash hash = Hash{}, KeyEqual equal = KeyEqual{})
        : hash_(std::move(hash)), equal_(std::move(equal)) {}

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    HashTable(HashTable&&) = delete;
    HashTable& operator=(HashTable&&) = delete;

    HashInsertResult insert(const Key& key, const Value& value)
    {
        const auto result = probe(key);
        if (result.match != Capacity) {
            return HashInsertResult::DuplicateKey;
        }
        if (result.available == Capacity) {
            return HashInsertResult::Full;
        }

        Slot& slot = slots_[result.available];
        // Construct the entry before changing the slot's metadata.
        slot.entry.emplace(key, value);
        slot.was_used = true;
        ++size_;
        return HashInsertResult::Inserted;
    }

    // Borrow values until their key is erased or the table is cleared or destroyed.
    Value* find(const Key& key)
    {
        const auto index = probe(key).match;
        return index == Capacity ? nullptr : std::addressof(slots_[index].entry->value);
    }

    const Value* find(const Key& key) const
    {
        const auto index = probe(key).match;
        return index == Capacity ? nullptr : std::addressof(slots_[index].entry->value);
    }

    bool erase(const Key& key)
    {
        const auto index = probe(key).match;
        if (index == Capacity) {
            return false;
        }
        slots_[index].entry.reset(); // Destroy the record but leave a tombstone.
        --size_;
        return true;
    }

    bool empty() const noexcept
    {
        return size_ == 0;
    }

    std::size_t size() const noexcept
    {
        return size_;
    }

    static constexpr std::size_t capacity() noexcept
    {
        return Capacity;
    }

    double load_factor() const noexcept
    {
        return static_cast<double>(size_) / Capacity;
    }

    template <typename Visitor>
    void for_each_slot(Visitor visit) const
    {
        for (std::size_t index = 0; index < Capacity; ++index) {
            const auto& slot = slots_[index];
            if (slot.entry) {
                const std::size_t home = hash_(slot.entry->key) % Capacity;
                visit(index, HashSlotState::Occupied, home, (index + Capacity - home) % Capacity + 1,
                      std::addressof(slot.entry->value));
            } else {
                const auto state = slot.was_used ? HashSlotState::Tombstone : HashSlotState::Empty;
                visit(index, state, index, std::size_t{0}, static_cast<const Value*>(nullptr));
            }
        }
    }

    void clear() noexcept
    {
        for (auto& slot : slots_) {
            slot.entry.reset();
            slot.was_used = false;
        }
        size_ = 0;
    }

private:
    struct Entry {
        Entry(const Key& key, const Value& value) : key(key), value(value) {}

        const Key key;
        Value value;
    };

    struct Slot {
        std::optional<Entry> entry;
        // A disengaged entry is a tombstone only if the slot has been used.
        bool was_used = false;
    };

    struct ProbeResult {
        std::size_t match;
        std::size_t available;
    };

    ProbeResult probe(const Key& key) const
    {
        std::size_t index = hash_(key) % Capacity;
        std::size_t first_deleted = Capacity;
        for (std::size_t checked = 0; checked < Capacity; ++checked) {
            const Slot& slot = slots_[index];
            if (slot.entry) {
                if (equal_(slot.entry->key, key)) {
                    return {index, Capacity};
                }
            } else if (!slot.was_used) {
                return {Capacity, first_deleted == Capacity ? index : first_deleted};
            } else if (first_deleted == Capacity) {
                // Remember where to insert, but keep probing for a duplicate.
                first_deleted = index;
            }
            index = (index + 1) % Capacity;
        }
        return {Capacity, first_deleted};
    }

    Hash hash_;
    KeyEqual equal_;
    Slot slots_[Capacity]{};
    std::size_t size_ = 0;
};

} // namespace genesis::dsa

#endif
