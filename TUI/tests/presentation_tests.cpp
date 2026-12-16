#include "presentation.hpp"
#include "genesis/launch_seed.hpp"
#include "test_support.hpp"

#include <cstddef>
#include <iterator>

namespace {

using namespace genesis::tui;
using namespace genesis::game;
using genesis::test::TestChecks;

bool same_color(Rgb first, Rgb second)
{
    return first.red == second.red && first.green == second.green && first.blue == second.blue;
}

void test_layout(TestChecks& checks)
{
    const auto too_narrow = calculate_layout(41, 50, World::spawn);
    const auto too_short = calculate_layout(120, 19, World::spawn);
    checks.expect(too_narrow.mode == LayoutMode::TooSmall && too_narrow.viewport.width == 0,
                  "a window below the minimum width does not produce a viewport");
    checks.expect(too_short.mode == LayoutMode::TooSmall && too_short.viewport.height == 0,
                  "a window below the minimum height does not produce a viewport");

    const auto minimum = calculate_layout(42, 20, World::spawn);
    checks.expect(minimum.mode == LayoutMode::Compact && minimum.world_panel_rows == 8
                      && minimum.viewport.width == 20 && minimum.viewport.height == 5,
                  "the minimum compact layout reserves rows for each panel");
    checks.expect(minimum.viewport.origin.x == 6 && minimum.viewport.origin.y == 8,
                  "the camera centers on the player when it can");
    const auto odd = calculate_layout(43, 20, World::spawn);
    checks.expect(odd.viewport.width == minimum.viewport.width, "an odd spare column never splits a tile");

    const auto northwest = calculate_layout(42, 20, {0, 0}).viewport;
    const auto southeast = calculate_layout(42, 20, {39, 19}).viewport;
    checks.expect(northwest.origin.x == 0 && northwest.origin.y == 0, "camera clamps at west and north edges");
    checks.expect(southeast.origin.x + southeast.width == World::width
                      && southeast.origin.y + southeast.height == World::height,
                  "camera clamps at the east and south edges");

    const auto compact = calculate_layout(113, 35, World::spawn);
    const auto wide = calculate_layout(114, 30, World::spawn);
    checks.expect(compact.mode == LayoutMode::Compact && compact.viewport.width == World::width
                      && compact.viewport.height == World::height,
                  "a tall compact window can show the entire map above its summary");
    checks.expect(wide.mode == LayoutMode::Wide && wide.viewport.width == World::width
                      && wide.viewport.height == World::height && wide.viewport.origin.x == 0
                      && wide.viewport.origin.y == 0, "wide breakpoint leaves room for the whole map and sidebar");
    const auto shallow = calculate_layout(140, 23, World::spawn);
    checks.expect(shallow.mode == LayoutMode::Wide && shallow.viewport.width == World::width
                      && shallow.viewport.height == 13,
                  "a short wide window crops only the map height");
}

void test_input(TestChecks& checks)
{
    constexpr char keys[] = {'W', 'a', 's', 'D'};
    constexpr Direction directions[] = {Direction::North, Direction::West, Direction::South, Direction::East};
    for (std::size_t index = 0; index < std::size(keys); ++index) {
        const auto command = character_command(keys[index]);
        checks.expect(movement_direction(command) == directions[index], "movement keys map to engine directions");
        checks.expect(active_command(command, LayoutMode::Wide, Focus::Panel) == Command::None,
                      "focused sidebar swallows movement");
        checks.expect(active_command(command, LayoutMode::Compact, Focus::World) == command,
                      "world focus accepts movement");
    }
    checks.expect(character_command('e') == Command::Gather && character_command('.') == Command::Wait
                      && character_command('R') == Command::Route && character_command('U') == Command::Glyphs
                      && character_command('q') == Command::Quit,
                  "gather, wait and global controls have the documented bindings");
    checks.expect(character_command('c') == Command::None && character_command('j') == Command::None
                      && character_command('i') == Command::None && character_command('h') == Command::None,
                  "panel shortcuts are separate from world commands");
    checks.expect(save_load_action('k') == SaveLoadAction::Save && save_load_action('K') == SaveLoadAction::Save
                      && save_load_action('l') == SaveLoadAction::Load && save_load_action('L') == SaveLoadAction::Load,
                  "K and L are case-insensitive save and load shortcuts");
    for (const char bound : {'w', 'a', 's', 'd', 'e', 't', 'g', 'r', 'u', 'q', 'i', 'j', 'h', 'c', 'm', 'b', 'x',
                             'f', 'y', 'n'}) {
        checks.expect(save_load_action(bound) == SaveLoadAction::None,
                      "save and load shortcuts do not collide with existing letter commands");
    }
    checks.expect(character_command('k') == Command::None && character_command('l') == Command::None,
                  "save and load shortcuts are not world commands");
    for (const auto command : {Command::Gather, Command::Wait}) {
        checks.expect(active_command(command, LayoutMode::Wide, Focus::Panel) == Command::None,
                      "focused sidebar swallows turn-advancing actions");
        checks.expect(active_command(command, LayoutMode::TooSmall, Focus::World) == Command::None,
                      "minimum-size screen swallows turn-advancing actions");
    }
    for (const auto command : {Command::Route, Command::Glyphs, Command::ChangeFocus}) {
        checks.expect(active_command(command, LayoutMode::Compact, Focus::Panel) == command,
                      "non-gameplay controls are available while the sidebar has focus");
    }
    checks.expect(active_command(Command::Escape, LayoutMode::Wide, Focus::Panel) == Command::ChangeFocus
                      && active_command(Command::Escape, LayoutMode::Wide, Focus::World) == Command::Quit
                      && active_command(Command::Escape, LayoutMode::TooSmall, Focus::Panel) == Command::Quit
                      && active_command(Command::Quit, LayoutMode::Wide, Focus::Panel) == Command::Quit,
                  "Escape returns to the world, except that it quits from the world or minimum-size screen");
}

void test_tiles(TestChecks& checks)
{
    constexpr Tile terrain[] = {Tile::Grass, Tile::Path, Tile::Water, Tile::Wall, Tile::Building, Tile::Door};
    constexpr char terrain_ascii[] = {'.', '=', '~', '#', 'B', '+'};
    for (std::size_t index = 0; index < std::size(terrain); ++index) {
        const auto tile = tile_appearance(terrain[index], nullptr, false, false);
        checks.expect(!tile.glyph.empty() && tile.ascii == terrain_ascii[index] && !tile.depleted,
                      "all terrain has its own ASCII presentation");
        for (std::size_t other = 0; other < index; ++other) {
            const auto previous = tile_appearance(terrain[other], nullptr, false, false);
            checks.expect(tile.glyph != previous.glyph && !same_color(tile.background, previous.background),
                          "terrain glyphs and backgrounds distinguish tile types");
        }
    }

    constexpr ResourceSpecies species[] = {
        ResourceSpecies::Oak, ResourceSpecies::Pine, ResourceSpecies::Mahogany, ResourceSpecies::Granite,
        ResourceSpecies::Limestone, ResourceSpecies::WildBerries, ResourceSpecies::Chamomile, ResourceSpecies::Lavender
    };
    constexpr char available[] = {'O', 'P', 'M', 'G', 'L', 'F', 'C', 'V'};
    constexpr char depleted[] = {'o', 'p', 'm', 'g', 'l', 'f', 'c', 'v'};
    for (std::size_t index = 0; index < std::size(species); ++index) {
        ResourceNode node{species[index], ResourceState::Available};
        const auto fresh = tile_appearance(Tile::Grass, &node, false, false);
        node.state = ResourceState::Depleted;
        const auto spent = tile_appearance(Tile::Grass, &node, false, false);
        checks.expect(fresh.ascii == available[index] && !fresh.depleted
                          && spent.ascii == depleted[index] && spent.depleted,
                      "every resource is identified in ASCII in both states");
        checks.expect(fresh.glyph == spent.glyph && !same_color(fresh.foreground, spent.foreground),
                      "depletion preserves Unicode species and mutes the foreground");
        for (std::size_t other = 0; other < index; ++other) {
            const ResourceNode previous{species[other]};
            const auto look = tile_appearance(Tile::Grass, &previous, false, false);
            checks.expect(fresh.glyph != look.glyph && !same_color(fresh.background, look.background),
                          "Unicode resource identities are visually distinct");
        }
    }

    const ResourceNode berries{ResourceSpecies::WildBerries};
    const auto base = tile_appearance(Tile::Grass, &berries, false, false);
    const auto marked = tile_appearance(Tile::Grass, &berries, false, true);
    checks.expect(marked.glyph == base.glyph && !same_color(marked.background, base.background),
                  "route tint keeps the resource glyph visible");
    checks.expect(tile_appearance(Tile::Path, nullptr, false, true).ascii == '*'
                      && tile_appearance(Tile::Door, nullptr, false, true).ascii == '+'
                      && tile_appearance(Tile::Grass, &berries, true, true).ascii == '@',
                  "route markers keep doors and the player visible");
    checks.expect(use_unicode_tile(false, 1) && !use_unicode_tile(false, 0)
                      && !use_unicode_tile(false, 2) && !use_unicode_tile(true, 1),
                  "only a reliable single-column glyph can bypass the ASCII fallback");
}

void test_seed(TestChecks& checks)
{
    Seed seed = 17;
    checks.expect(genesis::parse_seed("0", seed) && seed == 0, "shared seed parsing accepts zero");
    checks.expect(genesis::parse_seed("4294967295", seed) && seed == 4294967295u,
                  "shared seed parsing accepts the largest seed");
    for (const auto* invalid : {"", "-1", "+1", "4294967296", "42xyz", " 42", "42 "}) {
        checks.expect(!genesis::parse_seed(invalid, seed), "shared seed parsing rejects invalid or incomplete values");
    }
}

} // namespace

int run_presentation_suite()
{
    TestChecks checks;
    test_layout(checks);
    test_input(checks);
    test_tiles(checks);
    test_seed(checks);
    return checks.finish("Presentation");
}
