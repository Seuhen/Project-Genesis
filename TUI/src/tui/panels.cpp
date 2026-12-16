#include "panels.hpp"
#include "presentation.hpp"
#include "genesis/game/saved_game.hpp"
#include "genesis/terminal/action_text.hpp"

#include <algorithm>
#include <cctype>
#include <string_view>
#include <utility>

namespace genesis::tui {

std::vector<std::string> wrap_text_lines(std::string_view text, std::size_t width)
{
    std::vector<std::string> lines;
    std::string current;
    std::size_t last_space = std::string::npos;
    for (const char character : text) {
        if (character == '\n') {
            lines.push_back(current);
            current.clear();
            last_space = std::string::npos;
            continue;
        }
        if (character == ' ') last_space = current.size();
        current.push_back(character);
        if (current.size() > width && last_space != std::string::npos) {
            std::string head = current.substr(0, last_space);
            std::string tail = current.substr(last_space + 1);
            lines.push_back(std::move(head));
            current = std::move(tail);
            last_space = std::string::npos;
        }
    }
    if (!current.empty() || lines.empty()) lines.push_back(current);
    return lines;
}

namespace {

using namespace game;

std::string quantity_text(ItemId item, int quantity)
{
    return std::string(item_name(item)) + " x" + std::to_string(quantity);
}

std::string coordinates(Position position)
{
    return "(" + std::to_string(position.x) + "," + std::to_string(position.y) + ")";
}

int quantity_in(const Inventory& inventory, ItemId item)
{
    const auto* stack = inventory.find(item);
    return stack ? stack->quantity : 0;
}

int remaining(int quantity, const IngredientList& draft, ItemId item)
{
    for (std::size_t index = 0; index < draft.count; ++index) {
        if (draft.entries[index].item == item) {
            quantity -= std::min(quantity, draft.entries[index].quantity);
        }
    }
    return quantity;
}

void describe_recipe(PanelContent& content, const Game& game, const RecipeDefinition& recipe)
{
    content.details.push_back("Makes: " + quantity_text(recipe.output.item, recipe.output.quantity));
    content.details.emplace_back("Ingredients (need / have):");
    for (std::size_t index = 0; index < recipe.ingredients.count; ++index) {
        const auto ingredient = recipe.ingredients.entries[index];
        content.details.push_back(std::string(item_name(ingredient.item)) + ": " + std::to_string(ingredient.quantity)
                                  + " / " + std::to_string(quantity_in(game.inventory(), ingredient.item)));
    }
}

PanelContent recipes(const Game& game, const PanelState& state)
{
    PanelContent content;
    content.title = state.active == Panel::Craft ? "Crafting" : "Known recipe journal";
    game.visit_known_recipes([&](const RecipeDefinition& recipe) {
        if (content.rows.size() == state.selected) {
            describe_recipe(content, game, recipe);
        }
        content.rows.push_back({std::string(item_name(recipe.output.item)), recipe.id});
    });
    return content;
}

std::string_view category_name(ResourceCategory category)
{
    switch (category) {
    case ResourceCategory::Tree: return "Tree";
    case ResourceCategory::Rock: return "Rock";
    case ResourceCategory::BerryPlant: return "Berry plant";
    case ResourceCategory::Herb: return "Herb";
    }
    return "Unknown";
}

PanelContent field_guide(const Game& game, const PanelState& state, bool ascii)
{
    PanelContent content;
    content.title = "Field guide | recorded resources";
    std::size_t recorded = 0;
    for (unsigned id = 1; id < static_cast<unsigned>(ResourceSpecies::Count); ++id) {
        const auto species = static_cast<ResourceSpecies>(id);
        if (!game.resource_recorded(species)) continue;
        const auto* definition = resource_definition(species);
        if (!definition) continue;
        const auto look = resource_appearance(species);
        const std::string glyph = ascii ? std::string(1, look.ascii) : std::string(look.glyph);
        if (content.rows.size() == state.selected) {
            content.details.push_back(glyph + " " + std::string(definition->name));
            content.details.push_back("Category: " + std::string(category_name(definition->category)));
            content.details.push_back("Harvest: " + std::string(item_name(definition->item))
                                      + " x" + std::to_string(definition->yield));
            content.details.push_back("Regrows in " + std::to_string(definition->regeneration_delay) + " turns.");
        }
        content.rows.push_back({glyph + " " + std::string(definition->name) + " | "
                                + std::string(category_name(definition->category)), species});
        ++recorded;
    }
    if (recorded == 0) {
        content.details.emplace_back("Gather a resource to record it here.");
    }
    content.details.push_back("Recorded " + std::to_string(recorded) + " of "
                              + std::to_string(static_cast<unsigned>(ResourceSpecies::Count) - 1)
                              + " resource species.");
    return content;
}

PanelContent history(const Game& game, std::size_t selected)
{
    PanelContent content;
    content.title = "Action history (newest first)";
    game.visit_history([&](const ActionRecord& action) {
        if (content.rows.size() == selected) {
            if (const auto* move = std::get_if<MoveAction>(&action.detail)) {
                content.details.push_back(coordinates(move->from) + " -> " + coordinates(move->to));
                if (move->from_region != move->to_region) {
                    content.details.push_back("Crossed into " + std::string(region_name(move->to_region)) + ".");
                }
            } else if (const auto* gather = std::get_if<GatherAction>(&action.detail)) {
                content.details.push_back("Gathered at " + coordinates(gather->target) + " in "
                                          + std::string(region_name(gather->region)) + ".");
            } else if (const auto* craft = std::get_if<CraftAction>(&action.detail); craft && craft->discovered) {
                content.details.emplace_back("Recipe discovered.");
            }
        }
        content.rows.push_back({action_text(action)});
    });
    // Always reserve one detail row so paging stays stable between action kinds.
    if (content.details.empty()) {
        content.details.emplace_back("");
    }
    return content;
}

PanelContent experiment(const Game& game, const PanelState& state)
{
    PanelContent content;
    content.title = state.editing_draft ? "Experiment | draft" : "Experiment | inventory";
    if (state.editing_draft) {
        for (std::size_t index = 0; index < state.draft.count; ++index) {
            const auto record = state.draft.entries[index];
            content.rows.push_back({quantity_text(record.item, record.quantity), record.item});
        }
    } else {
        game.inventory().for_each([&](const ItemStack& item) {
            const int left = remaining(item.quantity, state.draft, item.id);
            content.rows.push_back({std::string(item.name) + " | " + std::to_string(left)
                                    + " of " + std::to_string(item.quantity) + " free", item.id});
        });
    }
    content.details.push_back("Draft: " + std::to_string(state.draft.count) + "/4 records");
    bool first_clue = true;
    game.visit_clues([&](std::string_view clue) {
        if (first_clue) content.details.push_back(std::string(clue));
        first_clue = false;
    });
    return content;
}

PanelContent inventory(const Game& game, const PanelState& state)
{
    PanelContent content;
    content.title = "Inventory and equipment";
    game.inventory().for_each([&](const ItemStack& item) {
        const auto use = item_use(item.id);
        const bool equipped = use.slot != ToolSlot::Count && game.equipped(use.slot) == item.id;
        if (content.rows.size() == state.selected) {
            content.details.push_back(std::string(item_name(item.id)) + ": " + std::string(use.description));
            content.details.emplace_back(equipped ? "Enter: unequip" : "Enter: equip or use");
        }
        content.rows.push_back({quantity_text(item.id, item.quantity) + (equipped ? " (equipped)" : ""), item.id});
    });
    if (content.rows.empty()) content.details.emplace_back("Your pouch is empty.");
    content.details.push_back("Axe: " + std::string(item_name(game.equipped(ToolSlot::Axe))));
    content.details.push_back("Pick: " + std::string(item_name(game.equipped(ToolSlot::Pick))));
    content.details.push_back("Field: " + std::string(item_name(game.equipped(ToolSlot::Field))));
    return content;
}

PanelContent gather(const Game& game)
{
    PanelContent content;
    content.title = "Gather | adjacent resources";
    for (const auto direction : interaction_order) {
        const auto* node = game.nearby_resource(direction);
        if (node) {
            const auto name = resource_definition(node->species)->name;
            const auto status = node->state == ResourceState::Depleted ? " (depleted)" : "";
            content.rows.push_back({std::string(terminal::direction_name(direction)) + ": " + std::string(name)
                                    + status, direction});
        }
    }
    if (content.rows.empty()) {
        content.details.emplace_back("No adjacent resources.");
    }
    return content;
}

void open(PanelState& state, Panel panel)
{
    state = PanelState{};
    state.active = panel;
}

Panel shortcut(PanelKey key)
{
    switch (key) {
    case PanelKey::Inventory: return Panel::Inventory;
    case PanelKey::Journal: return Panel::Journal;
    case PanelKey::History: return Panel::History;
    case PanelKey::Craft: return Panel::Craft;
    case PanelKey::Gather: return Panel::Gather;
    case PanelKey::Map: return Panel::Map;
    case PanelKey::Inspector: return Panel::Inspector;
    case PanelKey::Help: return Panel::Help;
    default: return Panel::None;
    }
}

void edit_record(PanelKey key, PanelState& state, const Inventory& inventory, std::string& notice)
{
    if (state.selected >= state.draft.count) {
        return;
    }
    auto& record = state.draft.entries[state.selected];
    if (key == PanelKey::Right) {
        if (remaining(quantity_in(inventory, record.item), state.draft, record.item) > 0) {
            ++record.quantity;
        } else {
            notice = "No more of that ingredient.";
        }
    } else if (key == PanelKey::Left && record.quantity > 1) {
        --record.quantity;
    } else if (key == PanelKey::Remove) {
        for (std::size_t index = state.selected + 1; index < state.draft.count; ++index) {
            state.draft.entries[index - 1] = state.draft.entries[index];
        }
        --state.draft.count;
        if (state.selected >= state.draft.count && state.selected != 0) {
            --state.selected;
        }
    }
}

void add_record(PanelState& state, const Inventory& inventory, ItemId item, std::string& notice)
{
    if (state.draft.count == IngredientList::capacity) {
        notice = "Draft already has four records.";
    } else if (remaining(quantity_in(inventory, item), state.draft, item) == 0) {
        notice = "No more of that ingredient.";
    } else {
        state.selected = state.draft.count;
        state.draft.entries[state.draft.count++] = {item, 1};
        state.editing_draft = true;
    }
}

void handle_confirmation(PanelKey key, PanelState& state, Game& game, std::string& notice, bool playable)
{
    if (key == PanelKey::Escape || key == PanelKey::No) {
        state.pending_craft = RecipeId::Invalid;
        state.pending_experiment = false;
    } else if (key == PanelKey::Yes && playable) {
        if (state.pending_experiment) {
            state.pending_experiment = false;
            const auto result = game.experiment(state.draft);
            if (result.status == CraftStatus::Crafted) {
                notice = result.discovered ? "Discovered " + quantity_text(result.output.item, result.output.quantity) + "."
                                           : terminal::crafting_message(result);
                open(state, Panel::Experiment);
            } else {
                // Never distinguish a hidden match that cannot be crafted from a hash miss.
                notice = "Experiment failed. Materials kept.";
            }
        } else {
            const auto recipe = std::exchange(state.pending_craft, RecipeId::Invalid);
            notice = terminal::crafting_message(game.craft_known(recipe));
        }
    }
}

std::string market_tab_name(MarketTab tab)
{
    switch (tab) {
    case MarketTab::Buy: return "Buy";
    case MarketTab::Sell: return "Sell";
    case MarketTab::Contracts: return "Contracts";
    }
    return "?";
}

void fill_stock_row(const Game& game, MerchantId merchant, int (&row)[merchant_offer_capacity])
{
    for (std::size_t index = 0; index < merchant_offer_capacity; ++index) {
        row[index] = game.market_stock(merchant, index);
    }
}

void offer_detail(PanelContent& content, OfferView offer, int coins)
{
    content.details.push_back(std::string(item_name(offer.item)) + (offer.recipe_offer ? " (recipe)" : ""));
    if (offer.recipe_offer) {
        content.details.emplace_back("Permanently learn this formula.");
    } else {
        content.details.emplace_back(item_use(offer.item).description);
    }
    content.details.push_back("Price: " + std::to_string(offer.price) + " coins | Stock: "
                              + (offer.stock < 0 ? "unlimited" : std::to_string(offer.stock)));
    content.details.push_back("Your coins: " + std::to_string(coins));
}

PanelContent market_content(const Game& game, const PanelState& state)
{
    PanelContent content;
    const auto& merchant = merchant_definition(state.merchant);
    content.title = "Market | " + std::string(merchant.name) + " | " + market_tab_name(state.market_tab);
    content.details.push_back("Buy | Sell | Contracts  (Tab)");
    content.details.push_back("Coins: " + std::to_string(game.coins()) + " | Lifetime: "
                              + std::to_string(game.lifetime_earned()) + " | " + std::string(merchant_title(game.lifetime_earned())));
    if (state.market_tab == MarketTab::Buy) {
        int stock[merchant_offer_capacity]{};
        fill_stock_row(game, state.merchant, stock);
        OfferView offers[merchant_offer_capacity]{};
        const auto count = collect_offers(state.merchant, stock, offers, merchant_offer_capacity, true);
        sort_offers_by_name(offers, count);
        for (std::size_t index = 0; index < count; ++index) {
            const auto& offer = offers[index];
            if (content.rows.size() == state.selected) offer_detail(content, offer, game.coins());
            content.rows.push_back({std::string(item_name(offer.item))
                                    + (offer.recipe_offer ? " [recipe]" : "") + " | " + std::to_string(offer.price)
                                    + "c | " + (offer.stock < 0 ? "unlimited" : "x" + std::to_string(offer.stock)),
                                    offer.offer_index});
        }
    } else if (state.market_tab == MarketTab::Sell) {
        SellView views[SavedGame::item_limit]{};
        auto count = collect_sell_views(game.inventory(), state.merchant, views, SavedGame::item_limit);
        std::size_t kept = 0;
        for (std::size_t index = 0; index < count; ++index) {
            bool equipped = false;
            for (int slot = 0; slot < tool_slot_count; ++slot) {
                equipped = equipped || game.equipped(static_cast<ToolSlot>(slot)) == views[index].item;
            }
            if (!equipped) views[kept++] = views[index];
        }
        count = kept;
        sort_sell_views_by_value(views, count);
        for (std::size_t index = 0; index < count; ++index) {
            const auto& view = views[index];
            if (content.rows.size() == state.selected) {
                content.details.push_back(quantity_text(view.item, view.quantity));
                content.details.push_back("Unit price: " + std::to_string(view.unit_price) + " coins");
                content.details.push_back("Whole stack: " + std::to_string(view.unit_price * view.quantity) + " coins");
                content.details.emplace_back("Enter: sell one unit");
            }
            content.rows.push_back({std::string(item_name(view.item)) + " x" + std::to_string(view.quantity)
                                    + " | " + std::to_string(view.unit_price) + "c each", view.item});
        }
    } else {
        for (std::size_t index = 0; index < contract_capacity; ++index) {
            const auto& contract = contract_definition(index);
            if (contract.merchant != state.merchant) continue;
            const bool completed = game.contract_completed(index);
            if (content.rows.size() == state.selected) {
                content.details.push_back(std::string(contract.description));
                content.details.push_back("Deliver: " + quantity_text(contract.item, contract.quantity)
                                          + " (owned " + std::to_string(quantity_in(game.inventory(), contract.item)) + ")");
                content.details.push_back("Reward: " + std::to_string(contract.reward) + " coins");
                content.details.emplace_back(completed ? "Already completed." : "Enter: fulfil one contract");
            }
            content.rows.push_back({std::string(completed ? "[done] " : "") + quantity_text(contract.item, contract.quantity)
                                    + " -> " + std::to_string(contract.reward) + "c", index});
        }
    }
    if (!content.rows.empty()) {
        content.details.push_back("Rows 1-" + std::to_string(content.rows.size()));
    } else {
        content.details.emplace_back(state.market_tab == MarketTab::Sell ? "Nothing this merchant will buy."
                                                                       : "No goods on this tab.");
    }
    return content;
}

PanelContent trade_confirmation(const Game& game, const PanelState& state)
{
    PanelContent content;
    content.title = "Confirm trade";
    if (state.market_tab == MarketTab::Buy) {
        const auto& definition = merchant_definition(state.merchant);
        if (state.pending_index < definition.offer_count) {
            const auto& raw = definition.offers[state.pending_index];
            content.details.push_back(std::string(item_name(raw.item)) + (raw.recipe_offer ? " (recipe)" : ""));
            content.details.push_back("Price: " + std::to_string(raw.price) + " coins");
            content.details.push_back("Coins after: " + std::to_string(game.coins() - raw.price));
            content.details.push_back("Stock: " + (raw.stock < 0 ? "unlimited" : std::to_string(game.market_stock(
                state.merchant, state.pending_index))));
        }
    } else if (state.market_tab == MarketTab::Sell) {
        content.details.push_back(quantity_text(state.pending_item, 1));
        content.details.push_back("You receive: " + std::to_string(merchant_sell_price(state.merchant, state.pending_item))
                                  + " coins");
    } else {
        const auto& contract = contract_definition(state.pending_index);
        content.details.push_back(std::string(contract.description));
        content.details.push_back("Deliver: " + quantity_text(contract.item, contract.quantity));
        content.details.push_back("Reward: " + std::to_string(contract.reward) + " coins");
    }
    content.details.emplace_back("Y: confirm | N/Esc: cancel");
    return content;
}

PanelContent map_content(const Game& game, const PanelState& state)
{
    if (!game.adventure()) {
        return {"Regional map", {}, {"Classic mode has no regional map."}};
    }
    PanelContent content;
    content.title = "Regional map | " + std::string(chapter_name(game.adventure()->progress.chapter));
    const auto& progress = game.adventure()->progress;
    for (int value = 0; value < region_count; ++value) {
        const auto region = static_cast<Region>(value);
        const bool discovered = (progress.discovered & region_bit(region)) != 0;
        if (content.rows.size() == state.selected) {
            content.details.push_back(std::string(region_name(region))
                                      + (region == game.region() ? " (you are here)" : ""));
            content.details.push_back(discovered ? "Discovered." : "Not yet discovered.");
            int linked = 0;
            int inspected = 0;
            int sites = 0;
            game.adventure()->connections().for_each_neighbor(value, [&](int neighbor) {
                const auto other = static_cast<Region>(neighbor);
                if (discovered) content.details.push_back("Road: " + std::string(region_name(other)));
                ++linked;
            });
            for (unsigned id = 0; id < site_count; ++id) {
                const auto& site = site_definition(static_cast<SiteId>(id));
                if (site.region != region) continue;
                ++sites;
                if (progress.inspected & site_bit(site.id)) {
                    ++inspected;
                    content.details.push_back("Known: " + std::string(site.name));
                }
            }
            content.details.push_back("Sites known: " + std::to_string(inspected) + "/" + std::to_string(sites));
            content.details.push_back("Roads: " + std::to_string(linked) + " | " + std::string(chapter_name(progress.chapter)));
        }
        content.rows.push_back({std::string(region_name(region)) + (discovered ? "" : " (unknown)"),
                                static_cast<std::size_t>(value)});
    }
    content.details.push_back("Quest: " + std::string(game.objective().text));
    return content;
}

struct InspectorEntry {
    std::string label;
    std::vector<std::string> details;
};

PanelContent inspector_content(const Game& game, const PanelState& state)
{
    PanelContent content;
    content.title = "DSA Inspector | live engine state";
    std::vector<InspectorEntry> entries;
    const auto& registry = game.recipe_diagnostics();

    {
        std::size_t nodes = 0, roots = 0, links = 0, leaves = 0;
        RecipeId root_id = RecipeId::Invalid;
        registry.visit_tree([&](RecipeId id, const RecipeEntry&, bool root, const RecipeId* left, const RecipeId* right) {
            ++nodes;
            roots += root;
            links += (left != nullptr) + (right != nullptr);
            leaves += left == nullptr && right == nullptr;
            if (root) root_id = id;
        });
        entries.push_back({"Recipe BST | " + std::to_string(nodes) + " nodes", {
            "Storage: manually linked binary search tree nodes.",
            "Root: recipe " + std::to_string(static_cast<unsigned>(root_id)),
            "Child links: " + std::to_string(links) + " | Leaves: " + std::to_string(leaves),
            "Root count: " + std::to_string(roots) + " | In-order traversal is ID-sorted.",
            "Lookup: O(h) for tree height h; average O(log n)."
        }});
    }
    {
        std::size_t occupied = 0, tombstones = 0, collisions = 0, max_probe = 0;
        registry.visit_slots([&](std::size_t, dsa::HashSlotState slot, std::size_t, std::size_t probes, const RecipeId*) {
            if (slot == dsa::HashSlotState::Occupied) {
                ++occupied;
                collisions += probes > 1;
                max_probe = std::max(max_probe, probes);
            } else if (slot == dsa::HashSlotState::Tombstone) {
                ++tombstones;
            }
        });
        entries.push_back({"Ingredient hash | " + std::to_string(occupied) + "/"
                           + std::to_string(RecipeRegistry::index_capacity) + " slots", {
            "Open addressing with linear probing and tombstones.",
            "Occupied: " + std::to_string(occupied) + " | Tombstones: " + std::to_string(tombstones),
            "Collisions: " + std::to_string(collisions) + " | Longest probe: " + std::to_string(max_probe),
            "Load factor: " + std::to_string(occupied) + "/" + std::to_string(RecipeRegistry::index_capacity),
            "Find: expected O(1); O(capacity) worst case."
        }});
    }
    {
        std::size_t nodes = 0;
        int units = 0;
        game.inventory().for_each([&](const ItemStack& stack) {
            ++nodes;
            units += stack.quantity;
        });
        entries.push_back({"Inventory list | " + std::to_string(nodes) + " nodes", {
            "Storage: manually linked list of item stacks.",
            "Distinct items: " + std::to_string(nodes) + " | Total units: " + std::to_string(units),
            "Find/add/remove: O(n) for n distinct items.",
            "One allocation per new item; nodes are freed by the list destructor."
        }});
    }
    {
        std::size_t records = 0;
        game.visit_history([&](const ActionRecord&) { ++records; });
        entries.push_back({"Action stack | " + std::to_string(records) + "/" + std::to_string(Game::history_capacity), {
            "Newest successful actions are kept LIFO.",
            "Viewing copies the stack and pops the copy.",
            "No undo is promised; eviction keeps the newest records."
        }});
    }
    {
        std::size_t pending = 0;
        game.visit_pending_events([&](std::size_t, const WorldEvent&) { ++pending; });
        entries.push_back({"Event queue | " + std::to_string(pending) + " pending", {
            "FIFO circular queue for turn advance and regeneration.",
            "Queue capacity: " + std::to_string(WorldEvents::capacity),
            "Due events are processed in queue order after each committed action."
        }});
    }
    {
        std::vector<std::string> details;
        if (game.adventure()) {
            const auto& graph = game.adventure()->connections();
            details.push_back("Undirected graph: " + std::to_string(graph.vertex_count()) + " vertices, "
                              + std::to_string(graph.edge_count()) + " edges.");
            for (int region = 0; region < region_count; ++region) {
                std::string line = std::string(region_name(static_cast<Region>(region))) + ":";
                int degree = 0;
                graph.for_each_neighbor(region, [&](int neighbor) {
                    line += " " + std::to_string(neighbor);
                    ++degree;
                });
                line += " (degree " + std::to_string(degree) + ")";
                details.push_back(line);
            }
            details.emplace_back("Adjacency lists are manually implemented; neighbours are newest first.");
        } else {
            details.emplace_back("Classic mode has no regional graph.");
        }
        entries.push_back({"Regional graph", std::move(details)});
    }
    {
        const auto& nav = game.navigation();
        int neighbors = 0;
        nav.visit_neighbors(game.player_position(), [&](int, Position) { ++neighbors; });
        const int vertex = nav.vertex_at(game.player_position());
        entries.push_back({"Tile graph and BFS", {
            "Walkable vertices: " + std::to_string(nav.vertex_count()),
            "Orthogonal edges: " + std::to_string(nav.edge_count()),
            "Player vertex: " + std::to_string(vertex) + " | Neighbours: " + std::to_string(neighbors),
            "BFS uses a circular queue and parent links; route is O(V+E)."
        }});
    }
    {
        std::vector<std::string> details;
        for (int index = 0; index < skill_count; ++index) {
            const auto skill = static_cast<Skill>(index);
            details.push_back(std::string(skill_name(skill)) + ": " + std::to_string(game.skill_xp(skill))
                              + " XP | rank " + std::to_string(skill_rank(game.skill_xp(skill))));
        }
        details.push_back("Coins: " + std::to_string(game.coins()) + " | Lifetime earned: "
                          + std::to_string(game.lifetime_earned()));
        unsigned completed = 0;
        for (std::size_t index = 0; index < contract_capacity; ++index) completed += game.contract_completed(index);
        details.push_back("Contracts completed: " + std::to_string(completed) + "/" + std::to_string(contract_capacity));
        details.push_back("Merchant title: " + std::string(merchant_title(game.lifetime_earned())));
        entries.push_back({"Skills and economy", std::move(details)});
    }

    for (std::size_t index = 0; index < entries.size(); ++index) {
        if (index == state.selected) {
            content.details = entries[index].details;
        }
        content.rows.push_back({entries[index].label});
    }
    return content;
}

PanelContent help_content()
{
    return {"Help", {
        {"WASD / arrows: move and cross regional roads"}, {"E: first available nearby resource"},
        {"G: choose a nearby resource"}, {"T: talk or inspect the adjacent site"},
        {"B: market beside Mira, Rowan, Tamsin or Elin"}, {"M: regional map and quest"},
        {"X / F2: live DSA Inspector"}, {".: wait one turn"},
        {"R: toggle west gate route (Brackenvale)"}, {"U: toggle Unicode / ASCII"},
        {"I: inventory and equipment | J: recipe journal"}, {"Tab in the journal: resource field guide"},
        {"H: action history | C: crafting"},
        {"F5: save | F9: load | ?: help"}, {"Arrows or Page Up/Down: browse"},
        {"Tab: world/sidebar focus or market tab"}, {"Esc: back | Q: confirm quit"}
    }, {}};
}

void move_selection(PanelKey key, std::size_t& selected, std::size_t rows, std::size_t page_size)
{
    if (rows == 0) {
        selected = 0;
        return;
    }
    selected = std::min(selected, rows - 1);
    if (key == PanelKey::Up || key == PanelKey::PageUp) {
        selected -= std::min(selected, key == PanelKey::Up ? 1 : page_size);
    } else if (key == PanelKey::Down || key == PanelKey::PageDown) {
        selected += std::min(rows - selected - 1, key == PanelKey::Down ? 1 : page_size);
    }
}

} // namespace

PanelKey panel_character(char key)
{
    switch (std::tolower(static_cast<unsigned char>(key))) {
    case 'i': return PanelKey::Inventory;
    case 'j': return PanelKey::Journal;
    case 'h': return PanelKey::History;
    case 'c': return PanelKey::Craft;
    case 'g': return PanelKey::Gather;
    case 'm': return PanelKey::Map;
    case 'b': return PanelKey::Market;
    case 'x': return PanelKey::Inspector;
    case '?': return PanelKey::Help;
    case 'e': return PanelKey::Experiment;
    case 'f': return PanelKey::Review;
    case 'y': return PanelKey::Yes;
    case 'n': return PanelKey::No;
    case 'q': return PanelKey::Quit;
    default: return PanelKey::None;
    }
}

std::size_t panel_page_size(int body_rows, std::size_t detail_rows)
{
    return static_cast<std::size_t>(std::max(1, body_rows - 1 - static_cast<int>(detail_rows)));
}

PanelPage panel_page(std::size_t selected, std::size_t rows, std::size_t page_size)
{
    if (rows == 0 || page_size == 0) {
        return {};
    }
    selected = std::min(selected, rows - 1);
    const std::size_t first = selected - selected % page_size;
    return {first, std::min(page_size, rows - first), selected};
}

std::string action_text(const game::ActionRecord& action)
{
    std::string label = "Turn " + std::to_string(action.turn) + ": ";
    if (const auto* movement = std::get_if<game::MoveAction>(&action.detail)) {
        label += "moved ";
        label += terminal::direction_name(movement->direction);
        if (movement->from_region != movement->to_region) {
            label += " into " + std::string(game::region_name(movement->to_region));
        }
    } else if (const auto* gather = std::get_if<game::GatherAction>(&action.detail)) {
        label += "gathered " + quantity_text(game::resource_definition(gather->species)->item, gather->quantity);
    } else if (const auto* craft = std::get_if<game::CraftAction>(&action.detail)) {
        label += "crafted " + quantity_text(craft->output.item, craft->output.quantity);
    } else {
        label += "waited";
    }
    return label;
}

PanelContent panel_content(const game::Game& game, const PanelState& state, bool ascii)
{
    PanelContent content;
    if (state.quit_prompt) {
        return {"Quit Genesis?", {}, {"The session will end. Save with F5 first if you want to continue later."}};
    }
    if (state.pending_trade) {
        return trade_confirmation(game, state);
    }
    if (state.pending_craft != game::RecipeId::Invalid) {
        content.title = "Confirm crafting";
        if (const auto* recipe = game.known_recipe(state.pending_craft)) {
            describe_recipe(content, game, *recipe);
        }
        return content;
    }
    if (state.pending_experiment) {
        content.title = "Confirm experiment";
        for (std::size_t index = 0; index < state.draft.count; ++index) {
            const auto record = state.draft.entries[index];
            content.details.push_back(quantity_text(record.item, record.quantity));
        }
        return content;
    }

    switch (state.active) {
    case Panel::Craft:
    case Panel::Journal:
        return recipes(game, state);
    case Panel::Catalogue:
        return field_guide(game, state, ascii);
    case Panel::History:
        return history(game, state.selected);
    case Panel::Experiment:
        return experiment(game, state);
    case Panel::Inventory:
        return inventory(game, state);
    case Panel::Gather:
        return gather(game);
    case Panel::Map:
        return map_content(game, state);
    case Panel::Market:
        return market_content(game, state);
    case Panel::Inspector:
        return inspector_content(game, state);
    case Panel::Dialogue:
        content.title = state.dialogue_title.empty() ? "Conversation" : state.dialogue_title;
        content.details = wrap_text_lines(state.dialogue_text, 48);
        return content;
    case Panel::Help:
        return help_content();
    case Panel::None:
        break;
    }
    return content;
}

std::optional<game::MerchantId> adjacent_merchant(const game::Game& game)
{
    for (const auto direction : game::interaction_order) {
        Position tile = game.player_position();
        switch (direction) {
        case game::Direction::North: --tile.y; break;
        case game::Direction::West: --tile.x; break;
        case game::Direction::South: ++tile.y; break;
        case game::Direction::East: ++tile.x; break;
        }
        if (const auto* site = game.site_at(tile)) {
            if (const auto merchant = merchant_for_site(site->id)) return merchant;
        }
    }
    return std::nullopt;
}

bool handle_panel(PanelKey key, PanelState& state, game::Game& game, std::string& notice, int body_rows)
{
    if (state.quit_prompt) {
        if (key == PanelKey::Yes) {
            return true;
        }
        if (key == PanelKey::No || key == PanelKey::Escape) {
            state.quit_prompt = false;
        }
        return false;
    }
    if (key == PanelKey::Quit) {
        state.quit_prompt = true;
        return false;
    }
    if (state.pending_trade) {
        if ((key == PanelKey::Yes || key == PanelKey::Enter) && body_rows > 0) {
            if (state.market_tab == MarketTab::Buy) {
                notice = terminal::trade_message(game.buy(state.merchant, state.pending_index, 1));
            } else if (state.market_tab == MarketTab::Sell) {
                notice = terminal::trade_message(game.sell(state.merchant, state.pending_item, 1));
            } else {
                notice = terminal::contract_message(game.fulfill_contract(state.pending_index));
            }
            state.pending_trade = false;
        } else if (key == PanelKey::No || key == PanelKey::Escape || key == PanelKey::Yes) {
            state.pending_trade = false;
        }
        return false;
    }
    if (state.pending_craft != game::RecipeId::Invalid || state.pending_experiment) {
        handle_confirmation(key, state, game, notice, body_rows > 0);
        return false;
    }
    if (key == PanelKey::Escape) {
        if (state.active == Panel::Experiment) {
            open(state, Panel::Craft);
        } else {
            open(state, Panel::None);
        }
        return false;
    }
    if (body_rows <= 0 || key == PanelKey::None) {
        return false;
    }
    if (state.active == Panel::None) {
        if (key == PanelKey::Market) {
            const auto merchant = adjacent_merchant(game);
            if (!merchant) {
                notice = "Stand beside Mira, Rowan, Tamsin or Elin to trade.";
                return false;
            }
            open(state, Panel::Market);
            state.merchant = *merchant;
            state.market_tab = MarketTab::Buy;
            return false;
        }
        const auto panel = shortcut(key);
        if (panel != Panel::None) open(state, panel);
        return false;
    }
    if (state.active == Panel::Dialogue) {
        if (key == PanelKey::Enter || key == PanelKey::Escape) open(state, Panel::None);
        return false;
    }
    if (state.active == Panel::Journal && key == PanelKey::Tab) {
        open(state, Panel::Catalogue);
        return false;
    }
    if (state.active == Panel::Catalogue && key == PanelKey::Tab) {
        open(state, Panel::Journal);
        return false;
    }
    if (state.active == Panel::Craft && key == PanelKey::Experiment) {
        open(state, Panel::Experiment);
        return false;
    }
    if (state.active == Panel::Market && key == PanelKey::Tab) {
        state.market_tab = state.market_tab == MarketTab::Buy ? MarketTab::Sell
            : state.market_tab == MarketTab::Sell ? MarketTab::Contracts : MarketTab::Buy;
        state.selected = 0;
        return false;
    }
    if (state.active == Panel::Experiment) {
        if (key == PanelKey::Tab) {
            state.editing_draft = !state.editing_draft;
            state.selected = 0;
            return false;
        }
        if (key == PanelKey::Review) {
            if (state.draft.count != 0) {
                state.pending_experiment = true;
            } else {
                notice = "Add at least one ingredient.";
            }
            return false;
        }
        if (state.editing_draft) {
            edit_record(key, state, game.inventory(), notice);
        }
    }

    const auto content = panel_content(game, state);
    const auto rows = content.rows.size();
    move_selection(key, state.selected, rows, panel_page_size(body_rows, content.details.size()));
    if (key != PanelKey::Enter || rows == 0) {
        return false;
    }
    const auto& value = content.rows[state.selected].value;
    if (const auto* recipe = std::get_if<game::RecipeId>(&value); recipe && state.active == Panel::Craft) {
        state.pending_craft = *recipe;
    } else if (const auto* item = std::get_if<game::ItemId>(&value)) {
        if (state.active == Panel::Inventory) {
            notice = terminal::use_message(game.use_item(*item));
        } else if (state.active == Panel::Experiment && !state.editing_draft) {
            add_record(state, game.inventory(), *item, notice);
        } else if (state.active == Panel::Market && state.market_tab == MarketTab::Sell) {
            state.pending_item = *item;
            state.pending_trade = true;
        }
    } else if (const auto* direction = std::get_if<game::Direction>(&value)) {
        notice = terminal::gathering_message(game.gather(*direction));
        open(state, Panel::None);
    } else if (const auto* index = std::get_if<std::size_t>(&value)) {
        if (state.active == Panel::Market) {
            state.pending_index = *index;
            state.pending_trade = true;
        }
    }
    return false;
}

} // namespace genesis::tui
