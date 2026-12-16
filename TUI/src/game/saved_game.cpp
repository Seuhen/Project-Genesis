#include "genesis/game/saved_game.hpp"

namespace genesis::game {
namespace {

bool valid_adventure(const AdventureProgress& progress) noexcept
{
    const auto region = region_bit(progress.region);
    constexpr unsigned all_regions = (1u << region_count) - 1;
    constexpr unsigned all_sites = (1u << site_count) - 1;
    constexpr unsigned ruins_sites = site_bit(SiteId::WestSeal) | site_bit(SiteId::EastSeal) | site_bit(SiteId::Relic);
    constexpr unsigned outside_ruins = all_regions & ~region_bit(Region::Ruins);
    const auto chapter = progress.chapter;
    if (!region || !(progress.discovered & region) || !(progress.discovered & region_bit(Region::Brackenvale))
        || (progress.discovered & ~all_regions) || (progress.inspected & ~all_sites)
        || chapter < Chapter::Newcomer || chapter > Chapter::Complete) return false;
    for (unsigned id = 0; id < site_count; ++id) {
        if ((progress.inspected & (1u << id))
            && !(progress.discovered & region_bit(site_definition(static_cast<SiteId>(id)).region))) return false;
    }
    if (progress.mined_moonstone && !(progress.discovered & region_bit(Region::Stonefall))) return false;
    if (chapter >= Chapter::BeyondWalls && !(progress.inspected & site_bit(SiteId::Mira))) return false;
    if (chapter >= Chapter::Discovery && ((!progress.mined_moonstone)
        || (progress.discovered & outside_ruins) != outside_ruins || !(progress.inspected & site_bit(SiteId::Elin)))) return false;
    if (chapter < Chapter::Echoes && (progress.discovered & region_bit(Region::Ruins))) return false;
    return chapter == Chapter::Complete ? (progress.inspected & ruins_sites) == ruins_sites
                                        : !(progress.inspected & site_bit(SiteId::Relic));
}

} // namespace

SavedGame Game::snapshot() const noexcept
{
    SavedGame saved;
    saved.seed = world_.seed();
    if (adventure_) {
        saved.mode = Mode::Adventure;
        saved.adventure = adventure_->progress;
    }
    saved.turn = turn_;
    saved.player = player_;
    saved.supply_charges = supply_charges_;
    inventory_.for_each([&](const ItemStack& stack) {
        saved.items[saved.item_count++] = {stack.id, stack.quantity};
    });
    for (int index = 0; index < skill_count; ++index) {
        saved.xp[index] = xp_[index];
    }
    for (int index = 0; index < tool_slot_count; ++index) {
        saved.gear[index] = equipment_[index];
    }
    for (std::size_t index = 0; index < discovery_count_; ++index) {
        saved.discoveries[saved.discovery_count++] = discoveries_[index];
    }
    saved.economy_present = true;
    saved.coins = coins_;
    saved.lifetime_earned = lifetime_earned_;
    saved.completed_contracts = completed_contracts_;
    saved.resource_catalogue = recorded_resources_;
    for (int merchant = 0; merchant < merchant_count; ++merchant) {
        for (std::size_t offer = 0; offer < merchant_offer_capacity; ++offer) {
            saved.market_stock[merchant][offer] = market_stock_[merchant][offer];
        }
    }
    visit_pending_events([&](std::size_t, const WorldEvent& event) {
        if (const auto* regeneration = std::get_if<RegenerateResource>(&event)) {
            saved.pending[saved.pending_count++] = *regeneration;
        }
    });
    return saved;
}

std::unique_ptr<Game> Game::restore(const SavedGame& saved)
{
    constexpr unsigned resource_mask = (1u << static_cast<unsigned>(ResourceSpecies::Count)) - 1;
    if (saved.item_count > SavedGame::item_limit || saved.discovery_count > RecipeRegistry::capacity
        || saved.pending_count > World::adventure_resource_capacity || saved.supply_charges < 0
        || saved.supply_charges > maximum_supply_charges
        || saved.coins < 0 || saved.lifetime_earned < 0
        || (saved.resource_catalogue & ~resource_mask) != 0 || (saved.resource_catalogue & 1u) != 0
        || (saved.completed_contracts & ~((1u << contract_capacity) - 1)) != 0) {
        return nullptr;
    }
    if (saved.mode != Mode::Classic && saved.mode != Mode::Adventure) return nullptr;
    if (saved.mode == Mode::Adventure && !valid_adventure(saved.adventure)) return nullptr;
    if (saved.mode == Mode::Classic && (saved.pending_count > World::resource_capacity
        || saved.adventure.region != Region::Brackenvale || saved.adventure.chapter != Chapter::Newcomer
        || saved.adventure.discovered != region_bit(Region::Brackenvale) || saved.adventure.inspected != 0
        || saved.adventure.mined_moonstone || saved.completed_contracts != 0)) return nullptr;
    auto game = std::make_unique<Game>(saved.seed, saved.turn, saved.mode);
    if (game->adventure_) game->adventure_->progress = saved.adventure;
    game->coins_ = saved.coins;
    game->lifetime_earned_ = saved.lifetime_earned;
    game->completed_contracts_ = saved.completed_contracts;
    for (int merchant = 0; merchant < merchant_count; ++merchant) {
        const auto id = static_cast<MerchantId>(merchant);
        const auto& definition = merchant_definition(id);
        for (std::size_t offer = 0; offer < merchant_offer_capacity; ++offer) {
            const int initial = offer < definition.offer_count ? definition.offers[offer].stock : -1;
            if (!saved.economy_present) {
                game->market_stock_[merchant][offer] = initial;
                continue;
            }
            const int stock = saved.market_stock[merchant][offer];
            if (initial < 0 ? stock != -1 : (stock < 0 || stock > initial)) return nullptr;
            game->market_stock_[merchant][offer] = stock;
        }
    }
    WorldRoute route;
    if (!game->navigation().find_route(region_anchor(game->region()), saved.player, route)) {
        return nullptr;
    }
    game->player_ = saved.player;
    game->supply_charges_ = saved.supply_charges;
    Turn total_xp = 0;
    for (int index = 0; index < skill_count; ++index) {
        if (saved.xp[index] < 0 || saved.xp[index] > maximum_xp) {
            return nullptr;
        }
        total_xp += saved.xp[index];
        game->xp_[index] = saved.xp[index];
    }
    if (total_xp > saved.turn) {
        return nullptr;
    }

    for (std::size_t index = 0; index < saved.item_count; ++index) {
        const auto amount = saved.items[index];
        if ((saved.mode == Mode::Classic && amount.item > ItemId::StonePickaxe)
            || game->inventory_.find(amount.item) || !game->inventory_.add(amount.item, amount.quantity)) {
            return nullptr;
        }
    }
    // Older version 3 files have no catalogue block. Raw resources still in the
    // inventory are the best available evidence of what the player has gathered.
    game->recorded_resources_ = saved.resource_catalogue;
    for (unsigned id = 1; id < static_cast<unsigned>(ResourceSpecies::Count); ++id) {
        const auto* definition = resource_definition(static_cast<ResourceSpecies>(id));
        if (definition && game->inventory_.find(definition->item)) {
            game->recorded_resources_ |= 1u << id;
        }
    }
    for (int index = 0; index < tool_slot_count; ++index) {
        const ItemId item = saved.gear[index];
        if (item != no_tool && (item_use(item).slot != static_cast<ToolSlot>(index) || !game->inventory_.find(item))) {
            return nullptr;
        }
        game->equipment_[index] = item;
    }
    for (std::size_t index = 0; index < saved.discovery_count; ++index) {
        const auto id = saved.discoveries[index];
        const auto* entry = game->recipes_.find_by_id(id);
        if (!entry || game->knows_recipe(*entry)) {
            return nullptr;
        }
        game->discoveries_[game->discovery_count_++] = id;
    }
    if (saved.adventure.chapter >= Chapter::Echoes
        && (!game->known_recipe(RecipeId::WayfinderLantern) || !game->inventory_.find(ItemId::WayfinderLantern))) return nullptr;

    Turn previous_harvest = 0;
    for (std::size_t index = 0; index < saved.pending_count; ++index) {
        const auto event = saved.pending[index];
        if (!(region_bit(event.region) & saved.adventure.discovered)) return nullptr;
        auto* node = game->world_at(event.region).resource_slot(event.position);
        const auto* definition = node ? resource_definition(node->species) : nullptr;
        if (!definition || node->state == ResourceState::Depleted || event.turn <= saved.turn
            || event.turn <= definition->regeneration_delay) {
            return nullptr;
        }
        const Turn harvested = event.turn - definition->regeneration_delay;
        if (harvested <= previous_harvest || harvested > saved.turn || !game->events_.enqueue(event)) {
            return nullptr;
        }
        previous_harvest = harvested;
        node->state = ResourceState::Depleted;
        node->regeneration_turn = event.turn;
    }
    return game;
}

} // namespace genesis::game
