#ifndef GENESIS_GAME_INVENTORY_HPP
#define GENESIS_GAME_INVENTORY_HPP

#include "genesis/dsa/singly_linked_list.hpp"

#include <cstddef>
#include <string_view>

namespace genesis::game {

enum class ItemId {
    Bread = 0, Wood = 1, Stone = 2, OakWood = 3, PineWood = 4, MahoganyWood = 5,
    Granite = 6, Limestone = 7, Berries = 8, Chamomile = 9, Lavender = 10,
    TrailRation = 11, StoneMarker = 12, HerbSachet = 13, StoneHatchet = 14, WoodenStaff = 15,
    HerbalPoultice = 16, ReinforcedHatchet = 17, WoodenBowl = 18, CarvedTalisman = 19, HerbalRation = 20,
    StonePickaxe = 21, Moonstone = 22, Silverleaf = 23, WayfinderLantern = 24,
    IronOre = 25, IronIngot = 26, Charcoal = 27, Linen = 28, Glass = 29, Dye = 30,
    OakChair = 31, PineShelf = 32, MahoganyChest = 33, WoodenToy = 34, Barrel = 35,
    GraniteStatue = 36, StoneLamp = 37, Whetstone = 38, Chisel = 39,
    LavenderOil = 40, ChamomileTea = 41, HealingSalve = 42, ScentedCandle = 43,
    LinenCloak = 44, GlassVase = 45, IronHatchet = 46, IronPickaxe = 47,
    MoonstonePendant = 48, MerchantSeal = 49, Count
};

std::string_view item_name(ItemId id) noexcept;
// Static trade value used by merchants and contracts. Invalid items return 0.
int item_base_value(ItemId id) noexcept;

struct ItemAmount {
    ItemId item = ItemId::Bread;
    int quantity = 0;
};

struct IngredientList {
    static constexpr std::size_t capacity = 4;

    ItemAmount entries[capacity]{};
    std::size_t count = 0;
};

// Validate, sort by item ID, and merge repeated quantities. Failure leaves output unchanged.
bool canonicalize_ingredients(const IngredientList& input, IngredientList& output) noexcept;

enum class ExchangeResult { Exchanged, InvalidAmounts, InsufficientItems, OutputOverflow, AllocationFailed };

struct ItemStack {
    ItemId id;
    std::string_view name; // Views a static item name. The node owns the quantity.
    int quantity;
};

class Inventory {
public:
    bool add(ItemId id, int quantity);
    bool remove(ItemId id, int quantity);

    // Atomically consume the inputs and add the output, including overlapping items.
    ExchangeResult exchange(const IngredientList& inputs, ItemAmount output) noexcept;

    // Borrows a read-only item until its entry is removed or the inventory is destroyed.
    const ItemStack* find(ItemId id) const noexcept;

    // The visitor must not change this inventory during traversal.
    template <typename Visitor>
    void for_each(Visitor visit) const
    {
        items_.for_each(visit);
    }

private:
    dsa::SinglyLinkedList<ItemStack> items_;
};

} // namespace genesis::game

#endif
