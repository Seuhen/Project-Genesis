#include "genesis/game/economy.hpp"

#include "genesis/game/game.hpp"

#include <algorithm>
#include <limits>
#include <new>

namespace genesis::game {
namespace {

using M = MerchantId;

constexpr MerchantOffer mira_offers[] = {
    {ItemId::Charcoal, RecipeId::Invalid, 8, -1, false},
    {ItemId::Linen, RecipeId::Invalid, 13, -1, false},
    {ItemId::Glass, RecipeId::Invalid, 16, -1, false},
    {ItemId::Dye, RecipeId::Dye, 80, 1, true},
    {ItemId::ChamomileTea, RecipeId::ChamomileTea, 90, 1, true},
    {ItemId::HealingSalve, RecipeId::HealingSalve, 120, 1, true},
    {ItemId::ScentedCandle, RecipeId::ScentedCandle, 150, 1, true},
};

constexpr MerchantOffer rowan_offers[] = {
    {ItemId::PineWood, RecipeId::Invalid, 4, -1, false},
    {ItemId::OakWood, RecipeId::Invalid, 5, -1, false},
    {ItemId::Charcoal, RecipeId::Invalid, 9, -1, false},
    {ItemId::OakChair, RecipeId::OakChair, 100, 1, true},
    {ItemId::PineShelf, RecipeId::PineShelf, 90, 1, true},
    {ItemId::WoodenToy, RecipeId::WoodenToy, 110, 1, true},
    {ItemId::Barrel, RecipeId::Barrel, 140, 1, true},
};

constexpr MerchantOffer tamsin_offers[] = {
    {ItemId::IronIngot, RecipeId::Invalid, 22, -1, false},
    {ItemId::Charcoal, RecipeId::Invalid, 8, -1, false},
    {ItemId::Glass, RecipeId::Invalid, 17, -1, false},
    {ItemId::IronIngot, RecipeId::IronIngot, 200, 1, true},
    {ItemId::Whetstone, RecipeId::Whetstone, 120, 1, true},
    {ItemId::Chisel, RecipeId::Chisel, 130, 1, true},
    {ItemId::IronHatchet, RecipeId::IronHatchet, 260, 1, true},
    {ItemId::IronPickaxe, RecipeId::IronPickaxe, 280, 1, true},
    {ItemId::MerchantSeal, RecipeId::Invalid, 1000, 1, false},
};

constexpr MerchantOffer elin_offers[] = {
    {ItemId::Linen, RecipeId::Invalid, 13, -1, false},
    {ItemId::Glass, RecipeId::Invalid, 18, -1, false},
    {ItemId::Silverleaf, RecipeId::Invalid, 32, -1, false},
    {ItemId::LavenderOil, RecipeId::LavenderOil, 140, 1, true},
    {ItemId::LinenCloak, RecipeId::LinenCloak, 180, 1, true},
    {ItemId::GlassVase, RecipeId::GlassVase, 220, 1, true},
    {ItemId::MoonstonePendant, RecipeId::MoonstonePendant, 500, 1, true},
    {ItemId::GraniteStatue, RecipeId::GraniteStatue, 160, 1, true},
    {ItemId::StoneLamp, RecipeId::StoneLamp, 170, 1, true},
    {ItemId::MahoganyChest, RecipeId::MahoganyChest, 240, 1, true},
};

constexpr MerchantDefinition merchants[] = {
    {M::Mira, "Mira", 70, {ItemId::ChamomileTea, ItemId::HealingSalve}, mira_offers,
     sizeof(mira_offers) / sizeof(*mira_offers)},
    {M::Rowan, "Rowan", 70, {ItemId::OakChair, ItemId::Barrel}, rowan_offers,
     sizeof(rowan_offers) / sizeof(*rowan_offers)},
    {M::Tamsin, "Tamsin", 70, {ItemId::IronHatchet, ItemId::IronPickaxe}, tamsin_offers,
     sizeof(tamsin_offers) / sizeof(*tamsin_offers)},
    {M::Elin, "Elin", 70, {ItemId::GlassVase, ItemId::MoonstonePendant}, elin_offers,
     sizeof(elin_offers) / sizeof(*elin_offers)},
};

static_assert(sizeof(merchants) / sizeof(*merchants) == static_cast<std::size_t>(MerchantId::Count));

constexpr ContractDefinition contracts[] = {
    {1, M::Mira, ItemId::ChamomileTea, 3, 120, "Three cups of chamomile tea for the evening trade."},
    {2, M::Rowan, ItemId::OakChair, 2, 180, "Two oak chairs for the Elderwood lodge."},
    {3, M::Tamsin, ItemId::IronIngot, 2, 120, "Two iron ingots for the quarry tools."},
    {4, M::Elin, ItemId::GlassVase, 1, 150, "One glass vase for the Silvermere study."},
    {5, M::Mira, ItemId::HealingSalve, 2, 140, "Two salves for the settlement's winter stock."},
    {6, M::Rowan, ItemId::MahoganyChest, 1, 300, "One mahogany chest for the forest wayhouse."},
    {7, M::Tamsin, ItemId::IronPickaxe, 1, 320, "One iron pick for the deep quarry."},
    {8, M::Elin, ItemId::MoonstonePendant, 1, 500, "One moonstone pendant for the archive."},
};

static_assert(sizeof(contracts) / sizeof(*contracts) == contract_capacity);

bool wanted(MerchantId merchant, ItemId item) noexcept
{
    const auto& definition = merchant_definition(merchant);
    return item == definition.wanted[0] || item == definition.wanted[1];
}

} // namespace

const MerchantDefinition& merchant_definition(MerchantId merchant) noexcept
{
    return merchants[static_cast<std::size_t>(merchant)];
}

std::optional<MerchantId> merchant_for_site(SiteId site) noexcept
{
    switch (site) {
    case SiteId::Mira: return MerchantId::Mira;
    case SiteId::Rowan: return MerchantId::Rowan;
    case SiteId::Tamsin: return MerchantId::Tamsin;
    case SiteId::Elin: return MerchantId::Elin;
    default: return std::nullopt;
    }
}

int merchant_buy_price(MerchantId merchant, ItemId item) noexcept
{
    if (merchant >= MerchantId::Count) return 0;
    const int base = item_base_value(item);
    return base > 0 ? (base * 120 + 99) / 100 : 0;
}

int merchant_sell_price(MerchantId merchant, ItemId item) noexcept
{
    if (merchant >= MerchantId::Count) return 0;
    const int base = item_base_value(item);
    if (base <= 0) return 0;
    const int percent = wanted(merchant, item) ? merchant_definition(merchant).sell_percent : 40;
    return std::max(1, base * percent / 100);
}

int merchant_initial_stock(MerchantId merchant, std::size_t offer_index) noexcept
{
    if (merchant >= MerchantId::Count) return 0;
    const auto& definition = merchant_definition(merchant);
    return offer_index < definition.offer_count ? definition.offers[offer_index].stock : 0;
}

std::size_t collect_offers(MerchantId merchant, const int* stock_row, OfferView* output,
                           std::size_t capacity, bool include_sold_out) noexcept
{
    if (merchant >= MerchantId::Count || !stock_row || !output) return 0;
    const auto& definition = merchant_definition(merchant);
    std::size_t count = 0;
    for (std::size_t index = 0; index < definition.offer_count && count < capacity; ++index) {
        const auto& offer = definition.offers[index];
        const int stock = stock_row[index];
        if (!include_sold_out && stock == 0) continue;
        output[count++] = {index, offer.item, offer.recipe, offer.price, stock, offer.recipe_offer};
    }
    return count;
}

void sort_offers_by_name(OfferView* offers, std::size_t count) noexcept
{
    for (std::size_t index = 1; index < count; ++index) {
        const OfferView value = offers[index];
        std::size_t position = index;
        while (position > 0) {
            const auto& previous = offers[position - 1];
            if (item_name(previous.item) < item_name(value.item)
                || (item_name(previous.item) == item_name(value.item)
                    && static_cast<int>(previous.item) <= static_cast<int>(value.item))) break;
            offers[position] = previous;
            --position;
        }
        offers[position] = value;
    }
}

void sort_offers_by_price(OfferView* offers, std::size_t count) noexcept
{
    for (std::size_t index = 1; index < count; ++index) {
        const OfferView value = offers[index];
        std::size_t position = index;
        while (position > 0 && (offers[position - 1].price > value.price
            || (offers[position - 1].price == value.price
                && static_cast<int>(offers[position - 1].item) > static_cast<int>(value.item)))) {
            offers[position] = offers[position - 1];
            --position;
        }
        offers[position] = value;
    }
}

void sort_offers_by_item(OfferView* offers, std::size_t count) noexcept
{
    for (std::size_t index = 1; index < count; ++index) {
        const OfferView value = offers[index];
        std::size_t position = index;
        while (position > 0
            && static_cast<int>(offers[position - 1].item) > static_cast<int>(value.item)) {
            offers[position] = offers[position - 1];
            --position;
        }
        offers[position] = value;
    }
}

int find_offer_by_item(const OfferView* offers, std::size_t count, ItemId item) noexcept
{
    std::size_t low = 0;
    std::size_t high = count;
    while (low < high) {
        const std::size_t middle = low + (high - low) / 2;
        const int candidate = static_cast<int>(offers[middle].item);
        const int target = static_cast<int>(item);
        if (candidate < target) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low < count && offers[low].item == item ? static_cast<int>(low) : -1;
}

std::size_t collect_sell_views(const Inventory& inventory, MerchantId merchant, SellView* output,
                               std::size_t capacity) noexcept
{
    if (merchant >= MerchantId::Count || !output) return 0;
    std::size_t count = 0;
    inventory.for_each([&](const ItemStack& stack) {
        if (count >= capacity || stack.quantity <= 0
            || stack.id == ItemId::MerchantSeal || stack.id == ItemId::WayfinderLantern) return;
        const int price = merchant_sell_price(merchant, stack.id);
        if (price > 0) output[count++] = {stack.id, stack.quantity, price};
    });
    return count;
}

void sort_sell_views_by_value(SellView* views, std::size_t count) noexcept
{
    for (std::size_t index = 1; index < count; ++index) {
        const SellView value = views[index];
        const long long value_total = static_cast<long long>(value.unit_price) * value.quantity;
        std::size_t position = index;
        while (position > 0) {
            const auto& previous = views[position - 1];
            const long long previous_total = static_cast<long long>(previous.unit_price) * previous.quantity;
            if (previous_total > value_total
                || (previous_total == value_total
                    && static_cast<int>(previous.item) <= static_cast<int>(value.item))) break;
            views[position] = previous;
            --position;
        }
        views[position] = value;
    }
}

const ContractDefinition& contract_definition(std::size_t index) noexcept
{
    return contracts[index];
}

const ContractDefinition* find_contract(std::uint16_t id) noexcept
{
    for (const auto& contract : contracts) {
        if (contract.id == id) return &contract;
    }
    return nullptr;
}

std::string_view merchant_title(int lifetime_earned) noexcept
{
    if (lifetime_earned >= 5000) return "Master Merchant";
    if (lifetime_earned >= 3000) return "Merchant";
    if (lifetime_earned >= 1000) return "Trader";
    if (lifetime_earned >= 250) return "Peddler";
    return "Newcomer";
}

int Game::market_stock(MerchantId merchant, std::size_t offer_index) const noexcept
{
    if (merchant >= MerchantId::Count || offer_index >= merchant_offer_capacity) return 0;
    return market_stock_[static_cast<int>(merchant)][offer_index];
}

TradeResult Game::buy(MerchantId merchant, std::size_t offer_index, int quantity) noexcept
{
    TradeResult result;
    result.coins = coins_;
    if (merchant >= MerchantId::Count) {
        result.status = TradeStatus::InvalidMerchant;
        return result;
    }
    const auto& definition = merchant_definition(merchant);
    if (offer_index >= definition.offer_count) {
        result.status = TradeStatus::InvalidOffer;
        return result;
    }
    const auto& offer = definition.offers[offer_index];
    result.item = offer.item;
    result.recipe = offer.recipe;
    result.recipe_purchase = offer.recipe_offer;
    if (quantity <= 0) {
        result.status = TradeStatus::InvalidQuantity;
        return result;
    }
    if (offer.recipe_offer && quantity != 1) {
        result.status = TradeStatus::InvalidQuantity;
        return result;
    }
    int& stock = market_stock_[static_cast<int>(merchant)][offer_index];
    if (stock == 0 || (stock > 0 && quantity > stock)) {
        result.status = TradeStatus::SoldOut;
        return result;
    }

    const long long total = static_cast<long long>(offer.price) * quantity;
    if (total > std::numeric_limits<int>::max()) {
        result.status = TradeStatus::CoinLimit;
        return result;
    }
    result.total = static_cast<int>(total);
    result.quantity = quantity;
    if (coins_ < result.total) {
        result.status = TradeStatus::InsufficientFunds;
        return result;
    }

    if (offer.recipe_offer) {
        const auto* entry = recipes_.find_by_id(offer.recipe);
        if (!entry) {
            result.status = TradeStatus::InvalidOffer;
            return result;
        }
        if (knows_recipe(*entry)) {
            result.status = TradeStatus::AlreadyKnown;
            return result;
        }
        if (!learn_recipe(offer.recipe)) {
            result.status = TradeStatus::InvalidOffer;
            return result;
        }
    } else {
        try {
            if (!inventory_.add(offer.item, quantity)) {
                result.status = TradeStatus::InventoryLimit;
                return result;
            }
        } catch (const std::bad_alloc&) {
            result.status = TradeStatus::AllocationFailed;
            return result;
        }
    }

    coins_ -= result.total;
    if (stock > 0) stock -= quantity;
    TradeRecord record{turn_, merchant, offer.item, quantity, result.total, true};
    if (!ledger_.enqueue(record)) {
        // The ledger is informational; a full queue discards its oldest entry.
        TradeRecord discarded{};
        ledger_.dequeue(discarded);
        ledger_.enqueue(record);
    }
    result.status = TradeStatus::Ok;
    result.coins = coins_;
    return result;
}

TradeResult Game::sell(MerchantId merchant, ItemId item, int quantity) noexcept
{
    TradeResult result;
    result.coins = coins_;
    result.item = item;
    result.quantity = quantity;
    if (merchant >= MerchantId::Count) {
        result.status = TradeStatus::InvalidMerchant;
        return result;
    }
    if (quantity <= 0) {
        result.status = TradeStatus::InvalidQuantity;
        return result;
    }
    if (item == ItemId::MerchantSeal || item == ItemId::WayfinderLantern) {
        result.status = TradeStatus::NotSellable;
        return result;
    }
    for (int slot = 0; slot < tool_slot_count; ++slot) {
        if (equipment_[slot] == item) {
            result.status = TradeStatus::Equipped;
            return result;
        }
    }
    const auto* stack = inventory_.find(item);
    if (!stack || stack->quantity < quantity) {
        result.status = TradeStatus::InsufficientItems;
        return result;
    }
    const int unit_price = merchant_sell_price(merchant, item);
    if (unit_price <= 0) {
        result.status = TradeStatus::NotSellable;
        return result;
    }
    const long long total = static_cast<long long>(unit_price) * quantity;
    if (total > std::numeric_limits<int>::max()
        || coins_ > std::numeric_limits<int>::max() - static_cast<int>(total)
        || lifetime_earned_ > std::numeric_limits<int>::max() - static_cast<int>(total)) {
        result.status = TradeStatus::CoinLimit;
        return result;
    }
    if (!inventory_.remove(item, quantity)) {
        result.status = TradeStatus::InsufficientItems;
        return result;
    }
    result.total = static_cast<int>(total);
    coins_ += result.total;
    lifetime_earned_ += result.total;
    TradeRecord record{turn_, merchant, item, quantity, result.total, false};
    if (!ledger_.enqueue(record)) {
        TradeRecord discarded{};
        ledger_.dequeue(discarded);
        ledger_.enqueue(record);
    }
    result.status = TradeStatus::Ok;
    result.coins = coins_;
    return result;
}

bool Game::contract_completed(std::size_t contract_index) const noexcept
{
    return contract_index < contract_capacity && (completed_contracts_ & (1u << contract_index)) != 0;
}

ContractResult Game::fulfill_contract(std::size_t contract_index) noexcept
{
    ContractResult result;
    result.coins = coins_;
    if (contract_index >= contract_capacity) {
        result.status = ContractStatus::InvalidContract;
        return result;
    }
    if (contract_completed(contract_index)) {
        result.status = ContractStatus::AlreadyCompleted;
        return result;
    }
    const auto& contract = contract_definition(contract_index);
    const auto* stack = inventory_.find(contract.item);
    if (!stack || stack->quantity < contract.quantity) {
        result.status = ContractStatus::InsufficientItems;
        return result;
    }
    if (coins_ > std::numeric_limits<int>::max() - contract.reward
        || lifetime_earned_ > std::numeric_limits<int>::max() - contract.reward) {
        result.status = ContractStatus::CoinLimit;
        return result;
    }
    if (!inventory_.remove(contract.item, contract.quantity)) {
        result.status = ContractStatus::InsufficientItems;
        return result;
    }
    coins_ += contract.reward;
    lifetime_earned_ += contract.reward;
    completed_contracts_ |= 1u << contract_index;
    result.status = ContractStatus::Fulfilled;
    result.reward = contract.reward;
    result.coins = coins_;
    return result;
}

bool Game::learn_recipe(RecipeId id) noexcept
{
    const auto* entry = recipes_.find_by_id(id);
    if (!entry || knows_recipe(*entry) || discovery_count_ >= RecipeRegistry::capacity) return false;
    discoveries_[discovery_count_++] = id;
    return true;
}

} // namespace genesis::game
