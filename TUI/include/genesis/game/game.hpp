#ifndef GENESIS_GAME_GAME_HPP
#define GENESIS_GAME_GAME_HPP

#include "genesis/dsa/stack.hpp"
#include "genesis/game/adventure.hpp"
#include "genesis/game/economy.hpp"
#include "genesis/game/events.hpp"
#include "genesis/game/inventory.hpp"
#include "genesis/game/navigation.hpp"
#include "genesis/game/progression.hpp"
#include "genesis/game/recipe_registry.hpp"
#include "genesis/game/world.hpp"

#include <memory>
#include <optional>
#include <utility>
#include <variant>

namespace genesis::game {

inline constexpr Direction interaction_order[] = {
    Direction::North, Direction::West, Direction::South, Direction::East
};

struct MoveAction {
    Direction direction;
    Position from;
    Position to;
    Region from_region = Region::Brackenvale;
    Region to_region = Region::Brackenvale;
};

struct GatherAction {
    Position target;
    ResourceSpecies species;
    int quantity;
    Region region = Region::Brackenvale;
};

struct WaitAction {};

struct CraftAction {
    RecipeId recipe;
    ItemAmount output;
    bool discovered;
};

struct ActionRecord {
    Turn turn;
    std::variant<MoveAction, GatherAction, WaitAction, CraftAction> detail;
};

enum class MoveResult {
    Moved,
    OutsideMap,
    BlockedTerrain,
    LockedPassage,
    InvalidDirection,
    EventQueueFull,
    TurnLimitReached
};

enum class GatherStatus {
    Gathered,
    NoAdjacentResource,
    OutOfRange,
    Depleted,
    ToolRequired,
    InventoryLimit,
    InventoryAllocationFailed,
    EventQueueFull,
    TurnLimitReached
};

struct GatherResult {
    GatherStatus status;
    ResourceSpecies species = ResourceSpecies::None;
    int quantity = 0;
    bool skill_improved = false;
    Position target{};
};

enum class WaitResult { Waited, EventQueueFull, TurnLimitReached };

enum class CraftStatus {
    Crafted,
    UnknownRecipe,
    NoMatchingRecipe,
    InvalidRecipe,
    InsufficientMaterials,
    OutputOverflow,
    AllocationFailed,
    EventQueueFull,
    TurnLimitReached
};

struct CraftResult {
    CraftStatus status;
    ItemAmount output{};
    bool discovered = false;
    bool skill_improved = false;
};

enum class UseResult { Equipped, Unequipped, Consumed, NotOwned, NotUsable, BoostActive };
struct SavedGame;

class Game {
public:
    static constexpr int history_capacity = 64;

    explicit Game(Seed seed = 0, Turn initial_turn = 0, Mode mode = Mode::Classic);

    MoveResult move(Direction direction);
    GatherResult gather();
    // Try only the adjacent resource in this direction, using the same gather transaction.
    GatherResult gather(Direction direction);
    GatherResult gather(Position target);
    WaitResult wait();
    CraftResult craft_known(RecipeId id) noexcept;
    CraftResult experiment(const IngredientList& ingredients) noexcept;
    const RecipeDefinition* known_recipe(RecipeId id) const noexcept;
    UseResult use_item(ItemId item) noexcept;
    ItemId equipped(ToolSlot slot) const noexcept;
    int skill_xp(Skill skill) const noexcept;
    int supply_charges() const noexcept { return supply_charges_; }
    int coins() const noexcept { return coins_; }
    int lifetime_earned() const noexcept { return lifetime_earned_; }
    int market_stock(MerchantId merchant, std::size_t offer_index) const noexcept;
    TradeResult buy(MerchantId merchant, std::size_t offer_index, int quantity) noexcept;
    TradeResult sell(MerchantId merchant, ItemId item, int quantity) noexcept;
    bool contract_completed(std::size_t contract_index) const noexcept;
    ContractResult fulfill_contract(std::size_t contract_index) noexcept;
    bool learn_recipe(RecipeId id) noexcept;
    int projected_yield(ResourceSpecies species) const noexcept;
    bool can_harvest(ResourceSpecies species) const noexcept;
    // True after the player has successfully gathered this species in this save.
    bool resource_recorded(ResourceSpecies species) const noexcept;
    Region region() const noexcept;
    const Adventure* adventure() const noexcept { return adventure_.get(); }
    const Passage* passage_at(Position tile) const noexcept;
    const Site* site_at(Position tile) const noexcept;
    bool can_use(const Passage& passage) const noexcept;
    QuestObjective objective() const noexcept;
    std::optional<Interaction> interact(Position target) noexcept;
    [[nodiscard]] SavedGame snapshot() const noexcept;
    // Returns a newly validated game or nullptr. Does not alter an active session.
    [[nodiscard]] static std::unique_ptr<Game> restore(const SavedGame& saved);

    const World& world() const noexcept;
    const WorldNavigation& navigation() const noexcept;
    Position player_position() const noexcept;
    Turn turn() const noexcept;
    const Inventory& inventory() const noexcept;
    const ResourceNode* nearby_resource(Direction direction) const noexcept;
    const RecipeRegistry& recipe_diagnostics() const noexcept { return recipes_; }

    template <typename Visitor>
    void visit_pending_events(Visitor visit) const { events_.for_each_pending(visit); }

    template <typename Visitor>
    void visit_clues(Visitor visit) const
    {
        recipes_.for_each_in_order([&](const RecipeEntry& entry) {
            if (!knows_recipe(entry) && !entry.definition.clue.empty()) {
                visit(entry.definition.clue);
            }
        });
    }

    template <typename Visitor>
    void visit_known_recipes(Visitor visit) const
    {
        recipes_.for_each_in_order([&](const RecipeEntry& entry) {
            if (knows_recipe(entry)) {
                visit(entry.definition);
            }
        });
    }

    template <typename Visitor>
    void visit_history(Visitor visit) const
    {
        // The copied stack gives newest-first traversal without popping live history.
        auto snapshot = history_;
        ActionRecord action{};
        while (snapshot.pop(action)) {
            visit(std::as_const(action));
        }
    }

    template <typename Visitor>
    void visit_ledger(Visitor visit) const
    {
        ledger_.for_each([&](std::size_t, const TradeRecord& record) { visit(record); });
    }

private:
    GatherResult gather_at(Position target, ResourceNode& node);
    bool knows_recipe(const RecipeEntry& recipe) const noexcept;
    CraftResult apply_recipe(const RecipeEntry& recipe) noexcept;
    bool award_xp(Skill skill) noexcept;
    World& world_at(Region region) noexcept;
    const WorldNavigation& navigation_at(Region region) const noexcept;

    // The caller checks turn arithmetic and reserves an event slot before committing.
    void finish_turn(const ActionRecord& action) noexcept;
    void record_action(const ActionRecord& action) noexcept;

    World world_;
    WorldNavigation navigation_{world_};
    std::unique_ptr<Adventure> adventure_;
    Position player_ = World::spawn;
    Turn turn_ = 0;
    Inventory inventory_;
    const RecipeRegistry recipes_;
    ItemId equipment_[tool_slot_count]{no_tool, no_tool, no_tool};
    int xp_[skill_count]{};
    int supply_charges_ = 0;
    int coins_ = 0;
    int lifetime_earned_ = 0;
    unsigned recorded_resources_ = 0; // One bit per ResourceSpecies value; None is never set.
    unsigned completed_contracts_ = 0;
    int market_stock_[merchant_count][merchant_offer_capacity]{};
    TradeLedger ledger_;
    RecipeId discoveries_[RecipeRegistry::capacity]{};
    std::size_t discovery_count_ = 0;
    dsa::Stack<ActionRecord, history_capacity> history_;
    WorldEvents events_;
};

} // namespace genesis::game

#endif
