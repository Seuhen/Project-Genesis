#include "genesis/game/game.hpp"

#include <exception>
#include <limits>
#include <new>

namespace genesis::game {
namespace {

constexpr Turn last_turn = std::numeric_limits<Turn>::max();

Position adjacent_to(Position position, Direction direction) noexcept
{
    switch (direction) {
    case Direction::North: --position.y; break;
    case Direction::West: --position.x; break;
    case Direction::South: ++position.y; break;
    case Direction::East: ++position.x; break;
    }
    return position;
}

} // namespace

Game::Game(Seed seed, Turn initial_turn, Mode mode)
    : world_(seed),
      adventure_(mode == Mode::Adventure ? std::make_unique<Adventure>(seed) : nullptr),
      turn_(initial_turn),
      recipes_(mode == Mode::Adventure ? RecipeCatalogue::Adventure : RecipeCatalogue::Academic)
{
    for (int merchant = 0; merchant < merchant_count; ++merchant) {
        const auto id = static_cast<MerchantId>(merchant);
        const auto& definition = merchant_definition(id);
        for (std::size_t offer = 0; offer < merchant_offer_capacity; ++offer) {
            market_stock_[merchant][offer] = offer < definition.offer_count
                ? definition.offers[offer].stock : -1;
        }
    }
    coins_ = mode == Mode::Adventure ? 30 : 0;
}

MoveResult Game::move(Direction direction)
{
    const Position destination = adjacent_to(player_, direction);
    if (destination.x == player_.x && destination.y == player_.y) {
        return MoveResult::InvalidDirection;
    }
    if (!world().tile_at(destination)) {
        return MoveResult::OutsideMap;
    }
    if (!world().can_enter(destination)) {
        return MoveResult::BlockedTerrain;
    }
    if (turn_ == last_turn) {
        return MoveResult::TurnLimitReached;
    }
    if (!events_.has_room(1)) {
        return MoveResult::EventQueueFull;
    }
    const auto* passage = passage_at(destination);
    if (passage && !can_use(*passage)) {
        return MoveResult::LockedPassage;
    }

    const Position origin = player_;
    const Region origin_region = region();
    if (passage) {
        adventure_->progress.region = passage->to;
        adventure_->progress.discovered |= region_bit(passage->to);
    }
    player_ = passage ? passage->arrival : destination;
    finish_turn({turn_ + 1, MoveAction{direction, origin, player_, origin_region, region()}});
    return MoveResult::Moved;
}

GatherResult Game::gather()
{
    bool has_resource = false;
    ResourceSpecies restricted = ResourceSpecies::None;
    for (const Direction direction : interaction_order) {
        const Position position = adjacent_to(player_, direction);
        ResourceNode* candidate = world_at(region()).resource_slot(position);
        if (!candidate || candidate->species == ResourceSpecies::None) {
            continue;
        }
        has_resource = true;
        if (candidate->state == ResourceState::Available) {
            if (can_harvest(candidate->species)) return gather_at(position, *candidate);
            restricted = candidate->species;
        }
    }
    if (restricted != ResourceSpecies::None) return {GatherStatus::ToolRequired, restricted};
    return {has_resource ? GatherStatus::Depleted : GatherStatus::NoAdjacentResource};
}

GatherResult Game::gather(Direction direction)
{
    const Position target = adjacent_to(player_, direction);
    return target == player_ ? GatherResult{GatherStatus::NoAdjacentResource} : gather(target);
}

GatherResult Game::gather(Position target)
{
    auto* node = world_at(region()).resource_slot(target);
    if (!node || node->species == ResourceSpecies::None) {
        return {GatherStatus::NoAdjacentResource};
    }
    for (const auto direction : interaction_order) {
        if (adjacent_to(player_, direction) == target) {
            return gather_at(target, *node);
        }
    }
    return {GatherStatus::OutOfRange, node->species};
}

GatherResult Game::gather_at(Position target, ResourceNode& node)
{
    if (node.state == ResourceState::Depleted) {
        return {GatherStatus::Depleted};
    }
    if (!can_harvest(node.species)) {
        return {GatherStatus::ToolRequired, node.species};
    }
    const auto& definition = *resource_definition(node.species);
    if (turn_ == last_turn || definition.regeneration_delay > last_turn - (turn_ + 1)) {
        return {GatherStatus::TurnLimitReached};
    }
    if (!events_.has_room(2)) {
        return {GatherStatus::EventQueueFull};
    }
    const Turn gathered_on = turn_ + 1;
    const Turn deadline = gathered_on + definition.regeneration_delay;
    const int quantity = projected_yield(node.species);

    // Inventory validates quantity bounds before changing a stack; a failed node
    // allocation leaves the list unchanged. Nothing else is committed until it succeeds.
    try {
        if (!inventory_.add(definition.item, quantity)) {
            return {GatherStatus::InventoryLimit};
        }
    } catch (const std::bad_alloc&) {
        return {GatherStatus::InventoryAllocationFailed};
    }

    if (!events_.enqueue(RegenerateResource{target, deadline, region()})) {
        std::terminate(); // This action reserved two slots and owns the queue.
    }
    node.state = ResourceState::Depleted;
    node.regeneration_turn = deadline;
    if (supply_charges_ > 0) {
        --supply_charges_;
    }
    const bool improved = award_xp(gathering_skill(definition.category));
    recorded_resources_ |= 1u << static_cast<unsigned>(node.species);
    if (adventure_ && node.species == ResourceSpecies::Moonstone) adventure_->progress.mined_moonstone = true;
    finish_turn({gathered_on, GatherAction{target, node.species, quantity, region()}});
    return {GatherStatus::Gathered, node.species, quantity, improved, target};
}

ItemId Game::equipped(ToolSlot slot) const noexcept
{
    const int index = static_cast<int>(slot);
    return index >= 0 && index < tool_slot_count ? equipment_[index] : no_tool;
}

int Game::skill_xp(Skill skill) const noexcept
{
    const int index = static_cast<int>(skill);
    return index >= 0 && index < skill_count ? xp_[index] : 0;
}

bool Game::award_xp(Skill skill) noexcept
{
    int& xp = xp_[static_cast<int>(skill)];
    if (xp >= maximum_xp) {
        return false;
    }
    const int previous = skill_rank(xp);
    return skill_rank(++xp) != previous;
}

int Game::projected_yield(ResourceSpecies species) const noexcept
{
    const auto* resource = resource_definition(species);
    if (!resource) {
        return 0;
    }
    const int rank = skill_rank(skill_xp(gathering_skill(resource->category)));
    int quantity = resource->yield + (rank >= 2) + (rank == 4) + (supply_charges_ > 0);
    for (const auto item : equipment_) {
        quantity += tool_yield_bonus(item, species);
    }
    if (adventure_ && adventure_->progress.chapter == Chapter::Complete) ++quantity;
    return quantity;
}

bool Game::resource_recorded(ResourceSpecies species) const noexcept
{
    const auto index = static_cast<unsigned>(species);
    return index > 0 && index < static_cast<unsigned>(ResourceSpecies::Count)
        && (recorded_resources_ & (1u << index)) != 0;
}

UseResult Game::use_item(ItemId item) noexcept
{
    if (!inventory_.find(item)) {
        return UseResult::NotOwned;
    }
    const auto use = item_use(item);
    if (use.slot != ToolSlot::Count) {
        auto& slot = equipment_[static_cast<int>(use.slot)];
        if (slot == item) {
            slot = no_tool;
            return UseResult::Unequipped;
        }
        slot = item;
        return UseResult::Equipped;
    }
    if (use.supply_charges == 0) {
        return UseResult::NotUsable;
    }
    if (supply_charges_ > 0) {
        return UseResult::BoostActive;
    }
    inventory_.remove(item, 1);
    supply_charges_ = use.supply_charges + (skill_rank(skill_xp(Skill::Crafting)) >= 2);
    return UseResult::Consumed;
}

WaitResult Game::wait()
{
    if (turn_ == last_turn) {
        return WaitResult::TurnLimitReached;
    }
    if (!events_.has_room(1)) {
        return WaitResult::EventQueueFull;
    }
    finish_turn({turn_ + 1, WaitAction{}});
    return WaitResult::Waited;
}

void Game::finish_turn(const ActionRecord& action) noexcept
{
    if (!events_.enqueue(TurnAdvanced{action.turn})) {
        std::terminate(); // Preflight left a slot for the turn event.
    }
    events_.process_due(action.turn, [this](const WorldEvent& event) noexcept {
        if (const auto* advance = std::get_if<TurnAdvanced>(&event)) {
            turn_ = advance->turn;
            return;
        }
        const auto& regeneration = std::get<RegenerateResource>(event);
        ResourceNode* node = world_at(regeneration.region).resource_slot(regeneration.position);
        if (!node || node->state != ResourceState::Depleted || node->regeneration_turn != regeneration.turn) {
            std::terminate(); // There must be exactly one event for this depletion.
        }
        node->state = ResourceState::Available;
        node->regeneration_turn = 0;
    });
    record_action(action);
}

void Game::record_action(const ActionRecord& action) noexcept
{
    if (history_.full()) {
        dsa::Stack<ActionRecord, history_capacity> retained;
        ActionRecord old{};
        while (history_.size() > 1) {
            history_.pop(old);
            retained.push(old);
        }
        history_.pop(old); // Discard the oldest record before restoring the others.
        while (retained.pop(old)) {
            history_.push(old);
        }
    }
    history_.push(action);
}

const World& Game::world() const noexcept
{
    return region() == Region::Brackenvale ? world_ : adventure_->world(region());
}

const WorldNavigation& Game::navigation() const noexcept
{
    return navigation_at(region());
}

World& Game::world_at(Region location) noexcept
{
    return location == Region::Brackenvale ? world_ : adventure_->world(location);
}

const WorldNavigation& Game::navigation_at(Region location) const noexcept
{
    return location == Region::Brackenvale ? navigation_ : adventure_->navigation(location);
}

Position Game::player_position() const noexcept
{
    return player_;
}

Turn Game::turn() const noexcept
{
    return turn_;
}

const Inventory& Game::inventory() const noexcept
{
    return inventory_;
}

const ResourceNode* Game::nearby_resource(Direction direction) const noexcept
{
    const Position position = adjacent_to(player_, direction);
    if (position.x == player_.x && position.y == player_.y) {
        return nullptr;
    }
    return world().resource_at(position);
}

} // namespace genesis::game
