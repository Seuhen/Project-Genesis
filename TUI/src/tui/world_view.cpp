#include "view.hpp"

#include <ftxui/screen/color.hpp>
#include <ftxui/screen/string.hpp>

#include <string>
#include <utility>

namespace genesis::tui {
namespace {

ftxui::Color rgb(Rgb value)
{
    return ftxui::Color::RGB(value.red, value.green, value.blue);
}

ftxui::Element draw_tile(const TileAppearance& look, bool ascii)
{
    using namespace ftxui;
    const bool unicode = use_unicode_tile(ascii, string_width(look.glyph));
    std::string label = unicode ? std::string(look.glyph) : std::string(1, look.ascii);
    label += unicode && look.depleted ? '.' : ' ';
    return text(label) | size(WIDTH, EQUAL, tile_columns)
        | color(rgb(look.foreground)) | bgcolor(rgb(look.background));
}

TileAppearance site_appearance(const game::Site& site)
{
    using game::SiteId;
    switch (site.id) {
    case SiteId::Mira:        return {u8"\u263B", 'M', {255, 226, 148}, {94, 58, 36}};
    case SiteId::Rowan:       return {u8"\u263B", 'R', {255, 226, 148}, {94, 58, 36}};
    case SiteId::Tamsin:      return {u8"\u263B", 'T', {255, 226, 148}, {94, 58, 36}};
    case SiteId::Elin:        return {u8"\u263B", 'E', {255, 226, 148}, {94, 58, 36}};
    case SiteId::ForestShrine:return {u8"\u2663", '!', {157, 222, 160}, {39, 70, 46}};
    case SiteId::QuarrySign:  return {u8"\u25C6", '!', {199, 199, 214}, {62, 61, 70}};
    case SiteId::ShoreMarker: return {u8"\u25C6", '!', {157, 213, 255}, {40, 63, 93}};
    case SiteId::WestSeal:    return {u8"\u00A7", 'S', {189, 214, 255}, {46, 57, 94}};
    case SiteId::EastSeal:    return {u8"\u00A7", 'S', {189, 214, 255}, {46, 57, 94}};
    case SiteId::Relic:       return {u8"\u2726", '*', {255, 240, 170}, {94, 37, 110}};
    case SiteId::Workshop:    return {u8"\u2692", 'W', {244, 205, 126}, {81, 50, 45}};
    default:                  return {u8"\u25C6", '?', {229, 213, 180}, {55, 47, 40}};
    }
}

TileAppearance passage_appearance(bool open)
{
    if (open) return {u8"\u2192", '>', {244, 220, 138}, {74, 52, 96}};
    return {u8"\u2192", '>', {110, 100, 112}, {48, 41, 52}};
}

} // namespace

ftxui::Element render_world(const game::Game& game, const Viewport& viewport,
                            const game::WorldRoute& route, bool ascii)
{
    using namespace ftxui;
    const auto& world = game.world();
    const auto player = game.player_position();
    bool marked[game::World::height][game::World::width]{};
    // The start and west gate keep their own tile styles.
    for (std::size_t index = 1; index + 1 < route.length; ++index) {
        const auto step = route.positions[index];
        marked[step.y][step.x] = true;
    }

    Elements rows;
    for (int y = viewport.origin.y; y < viewport.origin.y + viewport.height; ++y) {
        Elements row;
        for (int x = viewport.origin.x; x < viewport.origin.x + viewport.width; ++x) {
            const game::Position position{x, y};
            auto look = tile_appearance(*world.tile_at(position), world.resource_at(position),
                                        x == player.x && y == player.y, marked[y][x]);
            if (!(x == player.x && y == player.y)) {
                if (const auto* site = game.site_at(position)) {
                    look = site_appearance(*site);
                } else if (const auto* passage = game.passage_at(position)) {
                    look = passage_appearance(game.can_use(*passage));
                }
            }
            row.push_back(draw_tile(look, ascii));
        }
        rows.push_back(hbox(std::move(row)));
    }
    return vbox(std::move(rows)) | center;
}

} // namespace genesis::tui
