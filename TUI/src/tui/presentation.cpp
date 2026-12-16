#include "presentation.hpp"

#include <algorithm>
#include <cctype>

namespace genesis::tui {

Layout calculate_layout(int columns, int rows, game::Position player)
{
    using game::World;
    if (columns < minimum_columns || rows < minimum_rows) {
        return {};
    }

    // Put the sidebar beside the world only when it leaves room for all world columns.
    const bool wide = columns >= World::width * tile_columns + frame_columns + sidebar_columns;
    const int map_columns = columns - frame_columns - (wide ? sidebar_columns : 0);
    const int panel_rows = rows - header_rows - control_rows - feed_rows - (wide ? 0 : compact_sidebar_rows);
    const int width = std::min(map_columns / tile_columns, World::width);
    const int height = std::min(panel_rows - frame_rows, World::height);
    const game::Position origin{
        std::clamp(player.x - width / 2, 0, World::width - width),
        std::clamp(player.y - height / 2, 0, World::height - height)
    };
    return {wide ? LayoutMode::Wide : LayoutMode::Compact, {origin, width, height}, panel_rows};
}

Command character_command(char key)
{
    switch (std::tolower(static_cast<unsigned char>(key))) {
    case 'w': return Command::North;
    case 'a': return Command::West;
    case 's': return Command::South;
    case 'd': return Command::East;
    case 'e': return Command::Gather;
    case 't': return Command::Interact;
    case '.': return Command::Wait;
    case 'r': return Command::Route;
    case 'u': return Command::Glyphs;
    case 'q': return Command::Quit;
    default: return Command::None;
    }
}

Command active_command(Command command, LayoutMode mode, Focus focus)
{
    if (command == Command::Quit) {
        return command;
    }
    if (command == Command::Escape) {
        return focus == Focus::Panel && mode != LayoutMode::TooSmall ? Command::ChangeFocus : Command::Quit;
    }
    if (mode == LayoutMode::TooSmall) {
        return Command::None;
    }
    if (focus == Focus::Panel && (movement_direction(command) || command == Command::Gather
        || command == Command::Interact || command == Command::Wait)) {
        return Command::None;
    }
    return command;
}

std::optional<game::Direction> movement_direction(Command command)
{
    using game::Direction;
    switch (command) {
    case Command::North: return Direction::North;
    case Command::West: return Direction::West;
    case Command::South: return Direction::South;
    case Command::East: return Direction::East;
    default: return std::nullopt;
    }
}

SaveLoadAction save_load_action(char key)
{
    switch (std::tolower(static_cast<unsigned char>(key))) {
    case 'k': return SaveLoadAction::Save;
    case 'l': return SaveLoadAction::Load;
    default: return SaveLoadAction::None;
    }
}

namespace {

TileAppearance terrain_appearance(game::Tile terrain)
{
    switch (terrain) {
    case game::Tile::Grass:    return {u8"\u22C5", '.', {126, 157, 111}, {35, 55, 39}};
    case game::Tile::Path:     return {u8"\u22EF", '=', {199, 177, 135}, {80, 61, 41}};
    case game::Tile::Water:    return {u8"\u223F", '~', {118, 194, 214}, {25, 60, 87}};
    case game::Tile::Wall:     return {u8"\u2591", '#', {185, 175, 158}, {65, 60, 60}};
    case game::Tile::Building: return {u8"\u29C9", 'B', {214, 160, 134}, {81, 50, 45}};
    case game::Tile::Door:     return {u8"\u22A1", '+', {244, 205, 126}, {105, 69, 39}};
    case game::Tile::Scree:    return {u8"\u22C5", ':', {188, 172, 157}, {72, 63, 60}};
    case game::Tile::Flagstone:return {u8"\u25AB", '_', {186, 191, 210}, {62, 66, 85}};
    }
    return {"?", '?', {229, 213, 180}, {25, 21, 24}};
}

std::uint8_t mute(std::uint8_t foreground, std::uint8_t background)
{
    return static_cast<std::uint8_t>((foreground + background) / 2);
}

} // namespace

TileAppearance resource_appearance(game::ResourceSpecies species)
{
    using game::ResourceSpecies;
    switch (species) {
    case ResourceSpecies::Oak:         return {u8"\u22D4", 'O', {161, 204, 118}, {27, 64, 42}};
    case ResourceSpecies::Pine:        return {u8"\u25B4", 'P', {110, 208, 178}, {25, 58, 53}};
    case ResourceSpecies::Mahogany:    return {u8"\u22D2", 'M', {232, 153, 116}, {61, 44, 39}};
    case ResourceSpecies::Granite:     return {u8"\u2B25", 'G', {180, 191, 208}, {55, 57, 68}};
    case ResourceSpecies::Limestone:   return {u8"\u2B26", 'L', {232, 215, 163}, {67, 61, 48}};
    case ResourceSpecies::WildBerries: return {u8"\u2042", 'F', {247, 134, 151}, {54, 52, 40}};
    case ResourceSpecies::Chamomile:   return {u8"\u2055", 'C', {248, 224, 118}, {55, 64, 39}};
    case ResourceSpecies::Lavender:    return {u8"\u273F", 'V', {205, 167, 243}, {46, 51, 61}};
    case ResourceSpecies::Moonstone:   return {u8"\u2B25", 'U', {210, 155, 244}, {64, 46, 87}};
    case ResourceSpecies::Silverleaf:  return {u8"\u2055", 'S', {173, 232, 203}, {46, 84, 75}};
    case ResourceSpecies::IronOre:     return {u8"\u2B25", 'I', {205, 176, 148}, {59, 51, 46}};
    default:                          return {"?", '?', {229, 213, 180}, {25, 21, 24}};
    }
}

TileAppearance tile_appearance(game::Tile terrain, const game::ResourceNode* resource, bool player, bool route)
{
    const bool has_resource = resource && resource->species != game::ResourceSpecies::None;
    auto appearance = has_resource ? resource_appearance(resource->species) : terrain_appearance(terrain);
    if (player) {
        return {u8"\u2659", '@', {255, 239, 179}, {73, 50, 29}};
    }
    if (has_resource && resource->state == game::ResourceState::Depleted) {
        const auto fg = appearance.foreground;
        const auto bg = appearance.background;
        appearance.foreground = {mute(fg.red, bg.red), mute(fg.green, bg.green), mute(fg.blue, bg.blue)};
        appearance.ascii = static_cast<char>(std::tolower(static_cast<unsigned char>(appearance.ascii)));
        appearance.depleted = true;
    }
    if (route && terrain != game::Tile::Door) {
        if (has_resource) {
            appearance.background = {33, 73, 76};
        } else {
            return {u8"\u2219", '*', {127, 227, 207}, {33, 73, 76}};
        }
    }
    return appearance;
}

bool use_unicode_tile(bool ascii, int glyph_width)
{
    return !ascii && glyph_width == 1;
}

} // namespace genesis::tui
