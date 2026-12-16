#include "genesis/game/saved_game.hpp"
#include "genesis/persistence/save.hpp"
#include "test_support.hpp"

#include <algorithm>
#include <fstream>
#include <random>
#include <string>

namespace {

using namespace genesis::game;
using namespace genesis::persistence;
using genesis::test::TestChecks;
namespace fs = std::filesystem;

SavedGame adventure_state(int coins = 200)
{
    SavedGame saved;
    saved.seed = 42;
    saved.mode = Mode::Adventure;
    saved.adventure.region = Region::Brackenvale;
    saved.adventure.discovered = region_bit(Region::Brackenvale);
    saved.adventure.chapter = Chapter::Newcomer;
    saved.player = World::spawn;
    saved.coins = coins;
    saved.economy_present = false;
    return saved;
}

void test_catalogue(TestChecks& checks)
{
    for (int id = 0; id < static_cast<int>(ItemId::Count); ++id) {
        const auto item = static_cast<ItemId>(id);
        checks.expect(!item_name(item).empty(), "every item has a name");
        checks.expect(item_base_value(item) > 0, "every item has a positive trade value");
    }
    for (int id = 0; id < merchant_count; ++id) {
        const auto merchant = static_cast<MerchantId>(id);
        const auto& definition = merchant_definition(merchant);
        checks.expect(!definition.name.empty() && definition.offer_count > 0
                          && definition.offer_count <= merchant_offer_capacity,
                      "merchant definitions are bounded and named");
        for (std::size_t index = 0; index < definition.offer_count; ++index) {
            const auto& offer = definition.offers[index];
            checks.expect(offer.price > 0 && item_base_value(offer.item) > 0,
                          "merchant offers have a positive price and valid item");
            if (offer.recipe_offer) {
                checks.expect(offer.recipe != RecipeId::Invalid && offer.stock == 1,
                              "recipe offers are one-time and carry a recipe ID");
            }
        }
    }
    for (std::size_t index = 0; index < contract_capacity; ++index) {
        const auto& contract = contract_definition(index);
        checks.expect(contract.id != 0 && contract.merchant < MerchantId::Count
                          && contract.quantity > 0 && contract.reward > 0,
                      "contract definitions are valid");
    }
    checks.expect(merchant_buy_price(MerchantId::Mira, ItemId::Charcoal) == 8,
                  "buy price uses a 120 percent merchant markup");
    checks.expect(merchant_sell_price(MerchantId::Mira, ItemId::Charcoal) == 2,
                  "ordinary goods sell for 40 percent of base value");
    checks.expect(merchant_sell_price(MerchantId::Rowan, ItemId::OakChair) == 42,
                  "wanted goods sell for 70 percent of base value");
    checks.expect(merchant_sell_price(MerchantId::Mira, ItemId::OakChair) == 24,
                  "non-wanted crafted goods use the ordinary rate");
}

void test_buy_sell(TestChecks& checks)
{
    auto game = Game::restore(adventure_state(200));
    checks.expect(game && game->coins() == 200, "adventure save restores starting coin state");
    if (!game) return;

    const auto buy = game->buy(MerchantId::Mira, 0, 2);
    checks.expect(buy.status == TradeStatus::Ok && buy.total == 16 && buy.coins == 184
                      && game->inventory().find(ItemId::Charcoal)->quantity == 2,
                  "buying an unlimited item deducts coins and adds inventory");
    checks.expect(game->market_stock(MerchantId::Mira, 0) == -1, "unlimited stock stays unlimited");

    const auto sell = game->sell(MerchantId::Mira, ItemId::Charcoal, 2);
    checks.expect(sell.status == TradeStatus::Ok && sell.total == 4 && sell.coins == 188
                      && !game->inventory().find(ItemId::Charcoal),
                  "selling deducts items and credits the ordinary rate");
    checks.expect(game->lifetime_earned() == 4, "sales accumulate lifetime earnings");

    auto crafted = adventure_state(0);
    crafted.items[crafted.item_count++] = {ItemId::OakChair, 2};
    auto second = Game::restore(crafted);
    checks.expect(second != nullptr, "crafted item state restores");
    if (!second) return;
    const auto wanted_sale = second->sell(MerchantId::Rowan, ItemId::OakChair, 1);
    checks.expect(wanted_sale.status == TradeStatus::Ok && wanted_sale.total == 42,
                  "the matching merchant pays the wanted-goods rate");

    const auto wrong_merchant = second->sell(MerchantId::Mira, ItemId::OakChair, 1);
    checks.expect(wrong_merchant.status == TradeStatus::Ok && wrong_merchant.total == 24,
                  "other merchants pay the ordinary crafted-goods rate");

    const auto missing = second->sell(MerchantId::Tamsin, ItemId::OakChair, 1);
    checks.expect(missing.status == TradeStatus::InsufficientItems && second->coins() == 66,
                  "failed sales do not change coins");

    checks.expect(second->buy(MerchantId::Mira, 0, 0).status == TradeStatus::InvalidQuantity,
                  "zero quantity is rejected");
    checks.expect(second->buy(MerchantId::Mira, 99, 1).status == TradeStatus::InvalidOffer,
                  "invalid offer index is rejected");
    checks.expect(second->buy(MerchantId::Count, 0, 1).status == TradeStatus::InvalidMerchant,
                  "invalid merchant is rejected");
}

void test_recipes_and_tools(TestChecks& checks)
{
    auto game = Game::restore(adventure_state(500));
    checks.expect(game != nullptr, "recipe test state restores");
    if (!game) return;

    const auto bought = game->buy(MerchantId::Mira, 3, 1); // Dye recipe
    checks.expect(bought.status == TradeStatus::Ok && bought.recipe_purchase
                      && bought.recipe == RecipeId::Dye && bought.total == 80,
                  "a recipe purchase succeeds");
    checks.expect(game->known_recipe(RecipeId::Dye) != nullptr && game->coins() == 420,
                  "a purchased recipe becomes known and deducts its price");
    checks.expect(game->market_stock(MerchantId::Mira, 3) == 0, "recipe stock is consumed");
    checks.expect(game->buy(MerchantId::Mira, 3, 1).status == TradeStatus::SoldOut,
                  "a sold recipe cannot be bought twice");
    checks.expect(game->buy(MerchantId::Mira, 4, 2).status == TradeStatus::InvalidQuantity,
                  "recipes are bought one at a time");

    auto poor = Game::restore(adventure_state(0));
    checks.expect(poor && poor->buy(MerchantId::Mira, 4, 1).status == TradeStatus::InsufficientFunds,
                  "insufficient funds reject a recipe before learning it");
    checks.expect(poor && poor->known_recipe(RecipeId::ChamomileTea) == nullptr
                      && poor->market_stock(MerchantId::Mira, 4) == 1,
                  "a failed recipe purchase leaves knowledge and stock untouched");

    auto equipped_state = adventure_state(0);
    equipped_state.items[equipped_state.item_count++] = {ItemId::IronHatchet, 1};
    equipped_state.gear[static_cast<int>(ToolSlot::Axe)] = ItemId::IronHatchet;
    auto equipped = Game::restore(equipped_state);
    checks.expect(equipped && equipped->sell(MerchantId::Tamsin, ItemId::IronHatchet, 1).status
                                 == TradeStatus::Equipped,
                  "equipped tools must be unequipped before sale");

    auto sealed_state = adventure_state(1000);
    auto sealed = Game::restore(sealed_state);
    checks.expect(sealed && sealed->buy(MerchantId::Tamsin, 8, 1).status == TradeStatus::Ok
                      && sealed->inventory().find(ItemId::MerchantSeal),
                  "the merchant's seal can be purchased once");
    checks.expect(sealed && sealed->market_stock(MerchantId::Tamsin, 8) == 0
                      && sealed->buy(MerchantId::Tamsin, 8, 1).status == TradeStatus::SoldOut,
                  "the seal stock is exhausted");
    checks.expect(sealed && sealed->sell(MerchantId::Tamsin, ItemId::MerchantSeal, 1).status
                                 == TradeStatus::NotSellable,
                  "the seal is a trophy and cannot be sold");
}

void test_contracts(TestChecks& checks)
{
    auto state = adventure_state(0);
    state.items[state.item_count++] = {ItemId::ChamomileTea, 3};
    auto game = Game::restore(state);
    checks.expect(game != nullptr, "contract state restores");
    if (!game) return;

    const auto first = game->fulfill_contract(0);
    checks.expect(first.status == ContractStatus::Fulfilled && first.reward == 120
                      && game->coins() == 120 && game->lifetime_earned() == 120
                      && !game->inventory().find(ItemId::ChamomileTea),
                  "a contract consumes its goods and pays its reward");
    checks.expect(game->contract_completed(0), "completed contract bits are recorded");
    checks.expect(game->fulfill_contract(0).status == ContractStatus::AlreadyCompleted,
                  "a contract cannot be completed twice");
    checks.expect(game->fulfill_contract(1).status == ContractStatus::InsufficientItems,
                  "contracts reject missing goods");
    checks.expect(game->fulfill_contract(contract_capacity).status == ContractStatus::InvalidContract,
                  "invalid contract indices are rejected");
}

void test_sorting_and_search(TestChecks& checks)
{
    int row[merchant_offer_capacity]{};
    for (std::size_t index = 0; index < merchant_offer_capacity; ++index) {
        row[index] = merchant_initial_stock(MerchantId::Mira, index);
    }
    OfferView offers[merchant_offer_capacity]{};
    const auto count = collect_offers(MerchantId::Mira, row, offers, merchant_offer_capacity, true);
    checks.expect(count == merchant_definition(MerchantId::Mira).offer_count,
                  "offer collection preserves the whole market");

    sort_offers_by_price(offers, count);
    for (std::size_t index = 1; index < count; ++index) {
        checks.expect(offers[index - 1].price <= offers[index].price, "price sort is ascending");
    }
    sort_offers_by_name(offers, count);
    for (std::size_t index = 1; index < count; ++index) {
        checks.expect(item_name(offers[index - 1].item) <= item_name(offers[index].item),
                      "name sort is ascending");
    }
    sort_offers_by_item(offers, count);
    for (std::size_t index = 0; index < count; ++index) {
        checks.expect(find_offer_by_item(offers, count, offers[index].item) >= 0,
                      "binary search finds every offered item");
    }
    checks.expect(find_offer_by_item(offers, count, ItemId::Bread) == -1,
                  "binary search reports a missing item");

    auto state = adventure_state(0);
    state.items[state.item_count++] = {ItemId::Charcoal, 1};
    state.items[state.item_count++] = {ItemId::OakChair, 2};
    auto game = Game::restore(state);
    checks.expect(game != nullptr, "sell-view state restores");
    if (!game) return;
    SellView views[4]{};
    const auto sell_count = collect_sell_views(game->inventory(), MerchantId::Rowan, views, 4);
    sort_sell_views_by_value(views, sell_count);
    checks.expect(sell_count == 2 && views[0].item == ItemId::OakChair,
                  "sell views are ordered by total stack value");
}

void test_save_roundtrip(TestChecks& checks, const fs::path& file)
{
    auto game = Game::restore(adventure_state(500));
    checks.expect(game != nullptr, "save economy state restores");
    if (!game) return;
    game->buy(MerchantId::Mira, 0, 2);
    game->sell(MerchantId::Mira, ItemId::Charcoal, 1);
    game->buy(MerchantId::Mira, 3, 1);
    const auto before = game->snapshot();
    checks.expect(before.economy_present && before.coins == 406 && before.lifetime_earned == 2
                      && before.market_stock[static_cast<int>(MerchantId::Mira)][3] == 0,
                  "snapshot captures coins, earnings and market stock");
    checks.expect(save(*game, file) == SaveStatus::Ok, "version 3 save writes");
    auto loaded = load(file);
    checks.expect(loaded.status == SaveStatus::Ok && loaded.game, "version 3 save loads");
    if (!loaded.game) return;
    const auto after = loaded.game->snapshot();
    checks.expect(after.coins == before.coins && after.lifetime_earned == before.lifetime_earned
                      && after.completed_contracts == before.completed_contracts,
                  "coin and contract state round trips");
    for (int merchant = 0; merchant < merchant_count; ++merchant) {
        for (std::size_t offer = 0; offer < merchant_offer_capacity; ++offer) {
            checks.expect(after.market_stock[merchant][offer] == before.market_stock[merchant][offer],
                          "market stock round trips");
        }
    }
    checks.expect(loaded.game->known_recipe(RecipeId::Dye) != nullptr,
                  "purchased recipe knowledge round trips");
    checks.expect(loaded.game->inventory().find(ItemId::Charcoal) != nullptr,
                  "purchased goods round trip");
}

void test_v2_import(TestChecks& checks, const fs::path& file)
{
    std::ofstream out(file, std::ios::binary);
    out << "GENESIS 2\nworld 42 0 16 10\ninventory 0\ngear -1 -1 -1\nskills 0 0 0 0\n"
           "supplies 0\ndiscoveries 0\npending 0\nadventure 1 0 1 0 0 0\nend\n";
    out.close();
    auto loaded = load(file);
    checks.expect(loaded.status == SaveStatus::Ok && loaded.game, "version 2 saves still load");
    if (loaded.game) {
        checks.expect(loaded.game->coins() == 0 && loaded.game->market_stock(MerchantId::Mira, 0) == -1
                          && loaded.game->market_stock(MerchantId::Mira, 3) == 1,
                      "version 2 saves receive default market stock");
    }
}

void test_invalid_economy(TestChecks& checks)
{
    auto state = adventure_state(10);
    state.coins = -1;
    checks.expect(!Game::restore(state), "negative coins are rejected");
    state = adventure_state(10);
    state.lifetime_earned = -1;
    checks.expect(!Game::restore(state), "negative lifetime earnings are rejected");
    state = adventure_state(10);
    state.completed_contracts = 1u << contract_capacity;
    checks.expect(!Game::restore(state), "contract bits outside the catalogue are rejected");
    state = adventure_state(10);
    state.economy_present = true;
    for (auto& row : state.market_stock) for (auto& stock : row) stock = -1;
    checks.expect(!Game::restore(state), "finite recipe stock cannot be negative");
    state = adventure_state(10);
    state.economy_present = true;
    for (auto& row : state.market_stock) for (auto& stock : row) stock = -1;
    state.market_stock[static_cast<int>(MerchantId::Mira)][0] = 1;
    checks.expect(!Game::restore(state), "unlimited stock cannot become finite");
}

} // namespace

int run_economy_suite()
{
    TestChecks checks;
    const fs::path directory = "economy-check-" + std::to_string(std::random_device{}());
    if (!fs::create_directory(directory)) {
        checks.expect(false, "create an isolated economy test directory");
        return checks.finish("Economy");
    }
    const auto file = directory / "slot.genesis";
    test_catalogue(checks);
    test_buy_sell(checks);
    test_recipes_and_tools(checks);
    test_contracts(checks);
    test_sorting_and_search(checks);
    test_save_roundtrip(checks, file);
    test_v2_import(checks, directory / "v2.genesis");
    test_invalid_economy(checks);
    fs::remove(file);
    fs::remove(directory / "v2.genesis");
    fs::remove(directory);
    return checks.finish("Economy");
}
