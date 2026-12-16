#ifndef GENESIS_GAME_ECONOMY_HPP
#define GENESIS_GAME_ECONOMY_HPP

#include "genesis/dsa/circular_queue.hpp"
#include "genesis/game/adventure.hpp"
#include "genesis/game/inventory.hpp"
#include "genesis/game/recipe_registry.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace genesis::game {

enum class MerchantId : std::uint8_t { Mira, Rowan, Tamsin, Elin, Count };
inline constexpr int merchant_count = static_cast<int>(MerchantId::Count);
inline constexpr std::size_t merchant_offer_capacity = 10;

struct MerchantOffer {
    ItemId item = ItemId::Bread;
    RecipeId recipe = RecipeId::Invalid;
    int price = 0;
    int stock = -1; // -1 is unlimited; otherwise the remaining one-time stock.
    bool recipe_offer = false;
};

struct MerchantDefinition {
    MerchantId id;
    std::string_view name;
    int sell_percent; // Percentage of base value paid for wanted goods.
    ItemId wanted[2];
    const MerchantOffer* offers;
    std::size_t offer_count;
};

const MerchantDefinition& merchant_definition(MerchantId merchant) noexcept;
std::optional<MerchantId> merchant_for_site(SiteId site) noexcept;
int merchant_buy_price(MerchantId merchant, ItemId item) noexcept;
int merchant_sell_price(MerchantId merchant, ItemId item) noexcept;
int merchant_initial_stock(MerchantId merchant, std::size_t offer_index) noexcept;

enum class TradeStatus {
    Ok,
    InvalidMerchant,
    InvalidOffer,
    InvalidQuantity,
    SoldOut,
    AlreadyKnown,
    InsufficientFunds,
    InsufficientItems,
    Equipped,
    NotSellable,
    InventoryLimit,
    AllocationFailed,
    CoinLimit
};

struct TradeResult {
    TradeStatus status = TradeStatus::InvalidOffer;
    int coins = 0;
    int quantity = 0;
    int total = 0;
    ItemId item = ItemId::Bread;
    RecipeId recipe = RecipeId::Invalid;
    bool recipe_purchase = false;
};

struct ContractDefinition {
    std::uint16_t id;
    MerchantId merchant;
    ItemId item;
    int quantity;
    int reward;
    std::string_view description;
};

inline constexpr std::size_t contract_capacity = 8;
const ContractDefinition& contract_definition(std::size_t index) noexcept;
const ContractDefinition* find_contract(std::uint16_t id) noexcept;

enum class ContractStatus { Fulfilled, InvalidContract, AlreadyCompleted, InsufficientItems, CoinLimit };
struct ContractResult {
    ContractStatus status = ContractStatus::InvalidContract;
    int reward = 0;
    int coins = 0;
};

struct TradeRecord {
    Turn turn = 0;
    MerchantId merchant = MerchantId::Mira;
    ItemId item = ItemId::Bread;
    int quantity = 0;
    int coins = 0;
    bool bought = false;
};

// The visitor receives records oldest first. The ledger keeps the newest 32 trades.
using TradeLedger = dsa::CircularQueue<TradeRecord, 32>;

struct OfferView {
    std::size_t offer_index = 0;
    ItemId item = ItemId::Bread;
    RecipeId recipe = RecipeId::Invalid;
    int price = 0;
    int stock = -1;
    bool recipe_offer = false;
};

// Fills the caller array from one merchant's live stock row and returns the count.
std::size_t collect_offers(MerchantId merchant, const int* stock_row, OfferView* output,
                           std::size_t capacity, bool include_sold_out) noexcept;

// Manual insertion sorts. Offers can be ordered by display name or by buy price.
void sort_offers_by_name(OfferView* offers, std::size_t count) noexcept;
void sort_offers_by_price(OfferView* offers, std::size_t count) noexcept;
void sort_offers_by_item(OfferView* offers, std::size_t count) noexcept;
// Binary search over an array previously sorted by item ID. Returns the array
// index, or -1 when no matching item exists.
int find_offer_by_item(const OfferView* offers, std::size_t count, ItemId item) noexcept;

struct SellView {
    ItemId item = ItemId::Bread;
    int quantity = 0;
    int unit_price = 0;
};

// Builds one row per inventory stack that the merchant will accept. The caller
// array must hold at least Inventory limits; extra rows are truncated.
std::size_t collect_sell_views(const Inventory& inventory, MerchantId merchant, SellView* output,
                               std::size_t capacity) noexcept;
// Manual insertion sort by total stack value, highest first.
void sort_sell_views_by_value(SellView* views, std::size_t count) noexcept;

std::string_view merchant_title(int lifetime_earned) noexcept;

} // namespace genesis::game

#endif
