#include "genesis/game/inventory.hpp"

#include <exception>
#include <limits>
#include <new>

namespace genesis::game {

std::string_view item_name(ItemId id) noexcept
{
    switch (id) {
    case ItemId::Bread: return "Bread";
    case ItemId::Wood: return "Wood";
    case ItemId::Stone: return "Stone";
    case ItemId::OakWood: return "Oak Wood";
    case ItemId::PineWood: return "Pine Wood";
    case ItemId::MahoganyWood: return "Mahogany Wood";
    case ItemId::Granite: return "Granite";
    case ItemId::Limestone: return "Limestone";
    case ItemId::Berries: return "Berries";
    case ItemId::Chamomile: return "Chamomile";
    case ItemId::Lavender: return "Lavender";
    case ItemId::TrailRation: return "Berry Ration";
    case ItemId::StoneMarker: return "Quarry Wedge";
    case ItemId::HerbSachet: return "Herb Sachet";
    case ItemId::StoneHatchet: return "Stone Hatchet";
    case ItemId::WoodenStaff: return "Wooden Staff";
    case ItemId::HerbalPoultice: return "Herbal Poultice";
    case ItemId::ReinforcedHatchet: return "Reinforced Hatchet";
    case ItemId::WoodenBowl: return "Wooden Bowl";
    case ItemId::CarvedTalisman: return "Carved Talisman";
    case ItemId::HerbalRation: return "Herbal Ration";
    case ItemId::StonePickaxe: return "Stone Pickaxe";
    case ItemId::Moonstone: return "Moonstone";
    case ItemId::Silverleaf: return "Silverleaf";
    case ItemId::WayfinderLantern: return "Wayfinder Lantern";
    case ItemId::IronOre: return "Iron Ore";
    case ItemId::IronIngot: return "Iron Ingot";
    case ItemId::Charcoal: return "Charcoal";
    case ItemId::Linen: return "Linen";
    case ItemId::Glass: return "Glass";
    case ItemId::Dye: return "Dye";
    case ItemId::OakChair: return "Oak Chair";
    case ItemId::PineShelf: return "Pine Shelf";
    case ItemId::MahoganyChest: return "Mahogany Chest";
    case ItemId::WoodenToy: return "Wooden Toy";
    case ItemId::Barrel: return "Barrel";
    case ItemId::GraniteStatue: return "Granite Statue";
    case ItemId::StoneLamp: return "Stone Lamp";
    case ItemId::Whetstone: return "Whetstone";
    case ItemId::Chisel: return "Chisel";
    case ItemId::LavenderOil: return "Lavender Oil";
    case ItemId::ChamomileTea: return "Chamomile Tea";
    case ItemId::HealingSalve: return "Healing Salve";
    case ItemId::ScentedCandle: return "Scented Candle";
    case ItemId::LinenCloak: return "Linen Cloak";
    case ItemId::GlassVase: return "Glass Vase";
    case ItemId::IronHatchet: return "Iron Hatchet";
    case ItemId::IronPickaxe: return "Iron Pickaxe";
    case ItemId::MoonstonePendant: return "Moonstone Pendant";
    case ItemId::MerchantSeal: return "Merchant's Seal";
    case ItemId::Count: break;
    }
    return {};
}

int item_base_value(ItemId id) noexcept
{
    switch (id) {
    case ItemId::Bread: return 3;
    case ItemId::Wood: return 2;
    case ItemId::Stone: return 2;
    case ItemId::OakWood: return 4;
    case ItemId::PineWood: return 3;
    case ItemId::MahoganyWood: return 8;
    case ItemId::Granite: return 4;
    case ItemId::Limestone: return 4;
    case ItemId::Berries: return 3;
    case ItemId::Chamomile: return 5;
    case ItemId::Lavender: return 5;
    case ItemId::TrailRation: return 10;
    case ItemId::StoneMarker: return 8;
    case ItemId::HerbSachet: return 14;
    case ItemId::StoneHatchet: return 30;
    case ItemId::WoodenStaff: return 25;
    case ItemId::HerbalPoultice: return 18;
    case ItemId::ReinforcedHatchet: return 55;
    case ItemId::WoodenBowl: return 16;
    case ItemId::CarvedTalisman: return 40;
    case ItemId::HerbalRation: return 22;
    case ItemId::StonePickaxe: return 40;
    case ItemId::Moonstone: return 60;
    case ItemId::Silverleaf: return 25;
    case ItemId::WayfinderLantern: return 200;
    case ItemId::IronOre: return 6;
    case ItemId::IronIngot: return 18;
    case ItemId::Charcoal: return 6;
    case ItemId::Linen: return 10;
    case ItemId::Glass: return 12;
    case ItemId::Dye: return 14;
    case ItemId::OakChair: return 60;
    case ItemId::PineShelf: return 45;
    case ItemId::MahoganyChest: return 150;
    case ItemId::WoodenToy: return 40;
    case ItemId::Barrel: return 90;
    case ItemId::GraniteStatue: return 100;
    case ItemId::StoneLamp: return 75;
    case ItemId::Whetstone: return 35;
    case ItemId::Chisel: return 40;
    case ItemId::LavenderOil: return 55;
    case ItemId::ChamomileTea: return 35;
    case ItemId::HealingSalve: return 45;
    case ItemId::ScentedCandle: return 55;
    case ItemId::LinenCloak: return 100;
    case ItemId::GlassVase: return 120;
    case ItemId::IronHatchet: return 110;
    case ItemId::IronPickaxe: return 120;
    case ItemId::MoonstonePendant: return 300;
    case ItemId::MerchantSeal: return 1000;
    case ItemId::Count: break;
    }
    return 0;
}

namespace {

auto has_id(ItemId id) noexcept
{
    return [id](const ItemStack& item) { return item.id == id; };
}

} // namespace

bool canonicalize_ingredients(const IngredientList& input, IngredientList& output) noexcept
{
    if (input.count == 0 || input.count > IngredientList::capacity) {
        return false;
    }

    ItemAmount ordered[IngredientList::capacity]{};
    for (std::size_t index = 0; index < input.count; ++index) {
        const ItemAmount ingredient = input.entries[index];
        if (ingredient.quantity <= 0 || item_name(ingredient.item).empty()) {
            return false;
        }

        // Insertion sort: shift larger item IDs right and insert into the sorted prefix.
        std::size_t position = index;
        while (position > 0 && ingredient.item < ordered[position - 1].item) {
            ordered[position] = ordered[position - 1];
            --position;
        }
        ordered[position] = ingredient;
    }

    IngredientList canonical;
    for (std::size_t index = 0; index < input.count; ++index) {
        const ItemAmount ingredient = ordered[index];
        if (canonical.count == 0 || canonical.entries[canonical.count - 1].item != ingredient.item) {
            canonical.entries[canonical.count++] = ingredient;
            continue;
        }
        int& previous_quantity = canonical.entries[canonical.count - 1].quantity;
        if (ingredient.quantity > std::numeric_limits<int>::max() - previous_quantity) {
            return false;
        }
        previous_quantity += ingredient.quantity;
    }
    output = canonical;
    return true;
}

bool Inventory::add(ItemId id, int quantity)
{
    const auto name = item_name(id);
    if (quantity <= 0 || name.empty()) {
        return false;
    }

    if (ItemStack* item = items_.find_if(has_id(id))) {
        if (quantity > std::numeric_limits<int>::max() - item->quantity) {
            return false;
        }
        item->quantity += quantity;
    } else {
        items_.push_back({id, name, quantity});
    }
    return true;
}

bool Inventory::remove(ItemId id, int quantity)
{
    if (quantity <= 0) {
        return false;
    }
    const auto matches = has_id(id);
    ItemStack* item = items_.find_if(matches);
    if (!item || quantity > item->quantity) {
        return false;
    }
    if (quantity == item->quantity) {
        return items_.erase_first_if(matches);
    }
    item->quantity -= quantity;
    return true;
}

ExchangeResult Inventory::exchange(const IngredientList& inputs, ItemAmount output) noexcept
{
    IngredientList needed;
    const auto name = item_name(output.item);
    if (output.quantity <= 0 || name.empty() || !canonicalize_ingredients(inputs, needed)) {
        return ExchangeResult::InvalidAmounts;
    }

    int consumed_output = 0;
    for (std::size_t index = 0; index < needed.count; ++index) {
        const auto& ingredient = needed.entries[index];
        const auto* stack = find(ingredient.item);
        if (!stack || stack->quantity < ingredient.quantity) {
            return ExchangeResult::InsufficientItems;
        }
        if (ingredient.item == output.item) {
            consumed_output = ingredient.quantity;
        }
    }

    ItemStack* output_stack = items_.find_if(has_id(output.item));
    if (output_stack) {
        // Use the post-consumption quantity. Keeping the existing node avoids
        // reallocation even when all units of the overlapping input are consumed.
        const int remainder = output_stack->quantity - consumed_output;
        if (output.quantity > std::numeric_limits<int>::max() - remainder) {
            return ExchangeResult::OutputOverflow;
        }
        output_stack->quantity = remainder + output.quantity;
    } else {
        // This is the only allocation; the list links the new node only after construction.
        try {
            items_.push_back({output.item, name, output.quantity});
        } catch (const std::bad_alloc&) {
            return ExchangeResult::AllocationFailed;
        }
    }

    // Every remaining input is distinct and was checked before modifying the list.
    for (std::size_t index = 0; index < needed.count; ++index) {
        const auto& ingredient = needed.entries[index];
        if (ingredient.item != output.item && !remove(ingredient.item, ingredient.quantity)) {
            std::terminate();
        }
    }
    return ExchangeResult::Exchanged;
}

const ItemStack* Inventory::find(ItemId id) const noexcept
{
    return items_.find_if(has_id(id));
}

} // namespace genesis::game
