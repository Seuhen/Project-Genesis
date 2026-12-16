#include "genesis/terminal/terminal.hpp"

#include "genesis/game/game.hpp"
#include "genesis/terminal/action_text.hpp"

#include <cctype>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <variant>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <conio.h>
#endif

namespace genesis::terminal {
namespace {

enum class View { World, Inventory, History, Journal };

class Console {
public:
    Console()
    {
#ifdef _WIN32
        DWORD input_mode = 0;
        output_ = GetStdHandle(STD_OUTPUT_HANDLE);
        immediate_ = GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &input_mode)
            && GetConsoleMode(output_, &original_output_mode_);
        if (immediate_) {
            redraw_ = SetConsoleMode(output_, original_output_mode_ | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
#endif
    }

    ~Console()
    {
#ifdef _WIN32
        if (redraw_) {
            SetConsoleMode(output_, original_output_mode_);
        }
#endif
    }

    Console(const Console&) = delete;
    Console& operator=(const Console&) = delete;

    bool read_key(char& key) const
    {
#ifdef _WIN32
        if (immediate_) {
            const int input = _getch();
            if (input == 0 || input == 224) {
                _getch(); // Discard the second byte of an extended key.
                key = '\0';
            } else {
                key = static_cast<char>(input);
            }
            return true;
        }
#endif
        std::string line;
        if (!read_line(line)) {
            return false;
        }
        const auto first = line.find_first_not_of(" \t\r");
        key = first == std::string::npos ? '\0' : line[first];
        return true;
    }

    // Menus use complete lines even when world controls use _getch.
    bool read_line(std::string& line) const
    {
        return static_cast<bool>(std::getline(std::cin, line));
    }

    void begin_frame() const
    {
#ifdef _WIN32
        if (redraw_) {
            std::cout << "\x1b[2J\x1b[H";
            return;
        }
#endif
        std::cout << '\n';
    }

    bool immediate() const noexcept
    {
        return immediate_;
    }

private:
    bool immediate_ = false;
#ifdef _WIN32
    HANDLE output_ = nullptr;
    DWORD original_output_mode_ = 0;
    bool redraw_ = false;
#endif
};

char tile_symbol(game::Tile tile)
{
    switch (tile) {
    case game::Tile::Grass: return '.';
    case game::Tile::Path: return '=';
    case game::Tile::Wall: return '#';
    case game::Tile::Water: return '~';
    case game::Tile::Building: return 'B';
    case game::Tile::Door: return '+';
    case game::Tile::Scree: return ':';
    case game::Tile::Flagstone: return '_';
    }
    return '?';
}

char resource_symbol(const game::ResourceNode& node)
{
    char symbol = '?';
    switch (node.species) {
    case game::ResourceSpecies::Oak: symbol = 'O'; break;
    case game::ResourceSpecies::Pine: symbol = 'P'; break;
    case game::ResourceSpecies::Mahogany: symbol = 'M'; break;
    case game::ResourceSpecies::Granite: symbol = 'G'; break;
    case game::ResourceSpecies::Limestone: symbol = 'L'; break;
    case game::ResourceSpecies::WildBerries: symbol = 'F'; break;
    case game::ResourceSpecies::Chamomile: symbol = 'C'; break;
    case game::ResourceSpecies::Lavender: symbol = 'V'; break;
    case game::ResourceSpecies::Moonstone: symbol = 'U'; break;
    case game::ResourceSpecies::Silverleaf: symbol = 'S'; break;
    case game::ResourceSpecies::IronOre: symbol = 'I'; break;
    case game::ResourceSpecies::None:
    case game::ResourceSpecies::Count: break;
    }
    if (node.state == game::ResourceState::Depleted) {
        return static_cast<char>(std::tolower(static_cast<unsigned char>(symbol)));
    }
    return symbol;
}

void draw_nearby_resources(const game::Game& game)
{
    std::cout << "Nearby resources (E gathers the first available: north, west, south, east):\n";
    bool found = false;
    bool selected = false;
    for (const auto direction : game::interaction_order) {
        const auto* node = game.nearby_resource(direction);
        if (!node) {
            continue;
        }
        found = true;
        std::cout << "  " << direction_name(direction) << ": " << game::resource_definition(node->species)->name;
        if (node->state == game::ResourceState::Depleted) {
            std::cout << " (depleted until turn " << node->regeneration_turn << ')';
        } else if (!selected) {
            std::cout << " (E target)";
            selected = true;
        } else {
            std::cout << " (available)";
        }
        std::cout << '\n';
    }
    if (!found) {
        std::cout << "  (none)\n";
    }
}

void draw_world(const game::Game& game, bool show_route)
{
    const auto player = game.player_position();
    game::WorldRoute route;
    const bool route_found = show_route && game.navigation().find_route(player, game::World::west_gate, route);
    bool marked[game::World::height][game::World::width]{};
    // Keep the player and destination symbols visible; mark only intermediate steps.
    for (std::size_t index = 1; index + 1 < route.length; ++index) {
        const auto step = route.positions[index];
        marked[step.y][step.x] = true;
    }

    for (int y = 0; y < game::World::height; ++y) {
        for (int x = 0; x < game::World::width; ++x) {
            char symbol = tile_symbol(*game.world().tile_at({x, y}));
            if (marked[y][x]) {
                symbol = '*';
            }
            if (const auto* node = game.world().resource_at({x, y})) {
                symbol = resource_symbol(*node);
            }
            if (x == player.x && y == player.y) {
                symbol = '@';
            }
            std::cout << symbol;
        }
        std::cout << '\n';
    }
    std::cout << "@ you  . grass  = path  # wall  ~ water  B building  + door\n"
              << "Resources (lowercase = depleted): O Oak  P Pine  M Mahogany\n"
              << "G Granite  L Limestone  F Wild Berries  C Chamomile  V Lavender\n";
    if (route_found) {
        std::cout << "West gate route steps: " << (route.length - 1) << " (* route; resources stay visible)\n";
    } else if (show_route) {
        std::cout << "West gate route: unavailable.\n";
    }
    draw_nearby_resources(game);
}

void draw_inventory(const game::Inventory& inventory, bool numbered = false)
{
    std::cout << "Inventory\n";
    std::size_t count = 0;
    inventory.for_each([&](const game::ItemStack& item) {
        ++count;
        std::cout << "  ";
        if (numbered) {
            std::cout << count << ") ";
        }
        std::cout << item.name << " x" << item.quantity << '\n';
    });
    if (count == 0) {
        std::cout << "  (empty)\n";
    }
}

void draw_history(const game::Game& game)
{
    std::cout << "Action history (newest first)\n";
    bool has_actions = false;
    game.visit_history([&](const game::ActionRecord& action) {
        has_actions = true;
        std::cout << "  Turn " << action.turn << ": ";
        if (const auto* move = std::get_if<game::MoveAction>(&action.detail)) {
            std::cout << direction_name(move->direction) << " (" << move->from.x << ", " << move->from.y
                      << ") -> (" << move->to.x << ", " << move->to.y << ')';
        } else if (const auto* gather = std::get_if<game::GatherAction>(&action.detail)) {
            const auto& definition = *game::resource_definition(gather->species);
            std::cout << "gathered " << game::item_name(definition.item) << " x" << gather->quantity
                      << " from (" << gather->target.x << ", " << gather->target.y << ')';
        } else if (const auto* craft = std::get_if<game::CraftAction>(&action.detail)) {
            std::cout << "crafted " << game::item_name(craft->output.item) << " x" << craft->output.quantity;
            if (craft->discovered) {
                std::cout << " (discovered recipe)";
            }
        } else {
            std::cout << "waited";
        }
        std::cout << '\n';
    });
    if (!has_actions) {
        std::cout << "  (no actions recorded)\n";
    }
}

void print_ingredients(const game::IngredientList& ingredients)
{
    for (std::size_t index = 0; index < ingredients.count; ++index) {
        if (index != 0) {
            std::cout << " + ";
        }
        const auto& ingredient = ingredients.entries[index];
        std::cout << game::item_name(ingredient.item) << " x" << ingredient.quantity;
    }
}

void draw_known_recipes(const game::Game& game)
{
    std::cout << "Known recipes\n";
    game.visit_known_recipes([](const game::RecipeDefinition& recipe) {
        std::cout << "  " << static_cast<std::uint16_t>(recipe.id) << ") "
                  << game::item_name(recipe.output.item) << " x" << recipe.output.quantity << " <- ";
        print_ingredients(recipe.ingredients);
        std::cout << '\n';
    });
}

std::string_view trim(std::string_view line)
{
    const auto first = line.find_first_not_of(" \t\r");
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = line.find_last_not_of(" \t\r");
    return line.substr(first, last - first + 1);
}

bool menu_key(std::string_view line, char key)
{
    return line.size() == 1 && std::tolower(static_cast<unsigned char>(line.front())) == key;
}

const game::ItemStack* inventory_item_at(const game::Inventory& inventory, std::size_t number)
{
    std::size_t index = 0;
    const game::ItemStack* selected = nullptr;
    inventory.for_each([&](const game::ItemStack& item) {
        if (++index == number) {
            selected = &item;
        }
    });
    return selected;
}

bool experiment_menu(const Console& console, game::Game& game, std::string& latest)
{
    console.begin_frame();
    std::cout << "Experiment | Turn: " << game.turn() << '\n';
    game.visit_clues([](std::string_view clue) { std::cout << "  Field clue: " << clue << '\n'; });
    draw_inventory(game.inventory(), true);
    std::cout << "Select up to four ingredient records. Nothing is spent before confirmation.\n";
    game::IngredientList selected;
    std::string line;
    for (;;) {
        if (selected.count != 0) {
            std::cout << "Selected: ";
            print_ingredients(selected);
            std::cout << '\n';
        }
        std::cout << "Enter item number and quantity (e.g. 2 1), F to confirm, or X to cancel: " << std::flush;
        if (!console.read_line(line)) {
            return false;
        }
        const auto choice = trim(line);
        if (menu_key(choice, 'x')) {
            latest = "Experiment canceled.";
            return true;
        }
        if (menu_key(choice, 'f')) {
            if (selected.count == 0) {
                std::cout << "Select at least one ingredient first.\n";
                continue;
            }
            const auto result = game.experiment(selected);
            latest = result.status == game::CraftStatus::Crafted
                ? crafting_message(result)
                : "Experiment failed. Materials kept.";
            return true;
        }
        if (selected.count == game::IngredientList::capacity) {
            std::cout << "Four records selected; confirm or cancel.\n";
            continue;
        }
        std::istringstream fields(line);
        int number = 0;
        int quantity = 0;
        char extra = '\0';
        if (!(fields >> number) || !std::isspace(fields.peek()) || !(fields >> quantity)
            || number <= 0 || quantity <= 0 || (fields >> extra)) {
            std::cout << "Enter a valid item number and positive quantity.\n";
            continue;
        }
        const auto* item = inventory_item_at(game.inventory(), static_cast<std::size_t>(number));
        if (!item) {
            std::cout << "No inventory item has that number.\n";
            continue;
        }
        int available = item->quantity;
        for (std::size_t index = 0; index < selected.count; ++index) {
            if (selected.entries[index].item == item->id) {
                available -= selected.entries[index].quantity;
            }
        }
        if (quantity > available) {
            std::cout << "Not enough of that item for this selection.\n";
            continue;
        }
        selected.entries[selected.count++] = {item->id, quantity};
    }
}

bool crafting_menu(const Console& console, game::Game& game, std::string& latest)
{
    console.begin_frame();
    std::cout << "Crafting | Turn: " << game.turn() << '\n';
    draw_known_recipes(game);
    std::cout << "Press Enter after each menu choice.\n";
    std::string line;
    for (;;) {
        std::cout << "Enter a recipe ID, E to experiment, or X to cancel: " << std::flush;
        if (!console.read_line(line)) {
            return false;
        }
        const auto choice = trim(line);
        if (menu_key(choice, 'x')) {
            latest = "Crafting canceled.";
            return true;
        }
        if (menu_key(choice, 'e')) {
            return experiment_menu(console, game, latest);
        }
        if (!choice.empty()) {
            std::uint16_t id = 0;
            const auto end = choice.data() + choice.size();
            const auto parsed = std::from_chars(choice.data(), end, id);
            if (parsed.ec == std::errc{} && parsed.ptr == end && id != 0) {
                latest = crafting_message(game.craft_known(static_cast<game::RecipeId>(id)));
                return true;
            }
        }
        std::cout << "Invalid recipe selection.\n";
    }
}

bool equipment_menu(const Console& console, game::Game& game, std::string& latest)
{
    console.begin_frame();
    std::cout << "Gear and supplies\n";
    draw_inventory(game.inventory(), true);
    for (int i = 0; i < game::tool_slot_count; ++i) {
        const auto slot = static_cast<game::ToolSlot>(i);
        const auto name = game::item_name(game.equipped(slot));
        std::cout << "  " << game::slot_name(slot) << ": " << (name.empty() ? "empty" : name) << '\n';
    }
    std::cout << "Supply harvests left: " << game.supply_charges() << '\n';
    std::cout << "Enter an inventory number to equip or use, or X to return: " << std::flush;
    std::string line;
    if (!console.read_line(line)) {
        return false;
    }
    const auto choice = trim(line);
    if (menu_key(choice, 'x') || choice.empty()) {
        return true;
    }
    std::size_t number = 0;
    const auto end = choice.data() + choice.size();
    const auto parsed = std::from_chars(choice.data(), end, number);
    const auto* stack = parsed.ec == std::errc{} && parsed.ptr == end ? inventory_item_at(game.inventory(), number) : nullptr;
    latest = stack ? use_message(game.use_item(stack->id)) : "No inventory item has that number.";
    return true;
}

void draw_frame(const Console& console, const game::Game& game, View view,
                std::string_view latest, bool show_route)
{
    const auto player = game.player_position();
    console.begin_frame();
    std::cout << "Genesis Academic Edition | Turn: " << game.turn()
              << " | Position: (" << player.x << ", " << player.y << ")"
              << " | Seed: " << game.world().seed() << '\n'
              << "Latest: " << latest << '\n';
    switch (view) {
    case View::World: draw_world(game, show_route); break;
    case View::Inventory: draw_inventory(game.inventory()); break;
    case View::History: draw_history(game); break;
    case View::Journal: draw_known_recipes(game); break;
    }
    std::cout << "W/A/S/D move | E gather | . wait | I inventory | H history\n"
              << "C crafting | B gear and supplies | J journal | R west gate route | Q quit";
    if (!console.immediate()) {
        std::cout << " | Enter to submit";
    }
    std::cout << '\n' << std::flush;
}

} // namespace

void run(game::Game& game)
{
    const Console console;
    View view = View::World;
    std::string latest = "Welcome to the settlement.";
    bool show_route = false;
    for (;;) {
        draw_frame(console, game, view, latest, show_route);
        char key = '\0';
        if (!console.read_key(key)) {
            break;
        }
        key = static_cast<char>(std::tolower(static_cast<unsigned char>(key)));
        if (key == 'q') {
            break;
        }
        if (key == 'c') {
            if (!crafting_menu(console, game, latest)) {
                break;
            }
            view = View::World;
            continue;
        }
        if (key == 'b') {
            if (!equipment_menu(console, game, latest)) {
                break;
            }
            view = View::World;
            continue;
        }

        game::Direction direction;
        switch (key) {
        case 'i': view = view == View::Inventory ? View::World : View::Inventory; continue;
        case 'h': view = view == View::History ? View::World : View::History; continue;
        case 'j': view = view == View::Journal ? View::World : View::Journal; continue;
        case 'r':
            show_route = !show_route;
            view = View::World;
            continue;
        case 'e':
            latest = gathering_message(game.gather());
            view = View::World;
            continue;
        case '.':
            latest = waiting_message(game.wait());
            view = View::World;
            continue;
        case 'w': direction = game::Direction::North; break;
        case 'a': direction = game::Direction::West; break;
        case 's': direction = game::Direction::South; break;
        case 'd': direction = game::Direction::East; break;
        case '\0': continue;
        default: latest = "Unrecognized command."; continue;
        }
        latest = movement_message(game.move(direction));
        view = View::World;
    }
    std::cout << "Goodbye.\n";
}

} // namespace genesis::terminal
