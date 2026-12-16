#ifndef GENESIS_TUI_PRESENTATION_HPP
#define GENESIS_TUI_PRESENTATION_HPP

#include "genesis/game/world.hpp"

#include <cstdint>
#include <optional>
#include <string_view>

namespace genesis::tui {

inline constexpr int tile_columns = 2;
inline constexpr int minimum_columns = 42;
inline constexpr int minimum_rows = 20;
inline constexpr int sidebar_columns = 32;
inline constexpr int compact_sidebar_rows = 5;
inline constexpr int frame_rows = 3; // Top and bottom borders and a title.
inline constexpr int frame_columns = 2;
inline constexpr int header_rows = 2;
inline constexpr int control_rows = 2;
inline constexpr int feed_rows = 3;

enum class LayoutMode { TooSmall, Compact, Wide };

struct Viewport {
    game::Position origin;
    int width = 0; // Tiles, not terminal columns.
    int height = 0;
};

struct Layout {
    LayoutMode mode = LayoutMode::TooSmall;
    Viewport viewport{};
    int world_panel_rows = 0;
};

Layout calculate_layout(int columns, int rows, game::Position player);

enum class Focus { World, Panel };
enum class Command {
    None, North, West, South, East, Gather, Interact, Wait, Route, Glyphs, ChangeFocus, Escape, Quit
};

Command character_command(char key);
Command active_command(Command command, LayoutMode mode, Focus focus);
std::optional<game::Direction> movement_direction(Command command);

enum class SaveLoadAction { None, Save, Load };
SaveLoadAction save_load_action(char key);

struct Rgb {
    std::uint8_t red, green, blue;
};

struct TileAppearance {
    std::string_view glyph;
    char ascii;
    Rgb foreground;
    Rgb background;
    bool depleted = false;
};

TileAppearance tile_appearance(game::Tile terrain, const game::ResourceNode* resource, bool player, bool route);
// Stable species glyph used by both the world viewport and the field guide.
TileAppearance resource_appearance(game::ResourceSpecies species);
bool use_unicode_tile(bool ascii, int glyph_width);

} // namespace genesis::tui

#endif
