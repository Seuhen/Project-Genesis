#include "view.hpp"
#include "genesis/terminal/action_text.hpp"

#include <ftxui/screen/cell.hpp>
#include <ftxui/screen/color.hpp>

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace genesis::tui {
namespace {

using namespace ftxui;

struct Palette {
    Color brass = Color::RGB(224, 178, 99);
    Color parchment = Color::RGB(229, 213, 180);
    Color oak = Color::RGB(39, 27, 24);
    Color umber = Color::RGB(25, 21, 24);
    Color focused = Color::RGB(62, 42, 28);
};

struct Sidebar {
    std::vector<std::string> items;
    std::vector<std::string> nearby;
    std::string target = "E target: none";
    std::string recipes;
    std::string route;
    std::string region;
    std::string quest;
    std::string coins;
    std::string equipment[game::tool_slot_count];
    std::string skills;
};

std::string item_quantity(std::string_view item, int quantity)
{
    return std::string(item) + " x" + std::to_string(quantity);
}

std::vector<std::string> wrap_line(std::string_view text, std::size_t width)
{
    std::vector<std::string> lines;
    std::string current;
    std::size_t last_space = std::string::npos;
    for (const char character : text) {
        if (character == ' ') last_space = current.size();
        current.push_back(character);
        if (current.size() > width && last_space != std::string::npos) {
            std::string tail = current.substr(last_space + 1);
            current.resize(last_space);
            lines.push_back(std::move(current));
            current = std::move(tail);
            last_space = std::string::npos;
        }
    }
    if (!current.empty() || lines.empty()) lines.push_back(current);
    return lines;
}

std::string clip(std::string text, int columns)
{
    if (columns < 4) return {};
    if (text.size() > static_cast<std::size_t>(columns)) {
        std::size_t keep = static_cast<std::size_t>(columns - 3);
        while (keep > 0 && (static_cast<unsigned char>(text[keep]) & 0xC0) == 0x80) --keep;
        text.resize(keep);
        text += "...";
    }
    return text;
}

Sidebar read_sidebar(const game::Game& game, const ViewState& state)
{
    Sidebar summary;
    game.inventory().for_each([&](const game::ItemStack& item) {
        summary.items.push_back(item_quantity(item.name, item.quantity));
    });

    if (game.adventure()) {
        summary.region = std::string(game::region_name(game.region())) + " | "
            + std::string(game::chapter_name(game.adventure()->progress.chapter));
        const auto quest = game.objective();
        summary.quest = "Quest: " + std::string(quest.text);
        if (quest.total > 1) {
            summary.quest += " (" + std::to_string(quest.done) + "/" + std::to_string(quest.total) + ")";
        }
    } else {
        summary.region = "Brackenvale";
        summary.quest = "Quest: explore, gather, craft and trade.";
    }
    summary.coins = "Coins: " + std::to_string(game.coins()) + " | "
        + std::string(game::merchant_title(game.lifetime_earned()));
    const char* slot_names[] = {"Axe", "Pick", "Field"};
    for (int slot = 0; slot < game::tool_slot_count; ++slot) {
        summary.equipment[slot] = std::string(slot_names[slot]) + ": "
            + std::string(game::item_name(game.equipped(static_cast<game::ToolSlot>(slot))));
    }
    summary.skills = "Skills W" + std::to_string(game.skill_xp(game::Skill::Woodcutting))
        + " M" + std::to_string(game.skill_xp(game::Skill::Mining))
        + " H" + std::to_string(game.skill_xp(game::Skill::Herbalism))
        + " C" + std::to_string(game.skill_xp(game::Skill::Crafting));

    bool target_found = false;
    // Use the engine's neighbor accessor and published gather order.
    for (const auto direction : game::interaction_order) {
        const auto* node = game.nearby_resource(direction);
        if (!node) {
            continue;
        }
        const auto name = game::resource_definition(node->species)->name;
        const auto side = terminal::direction_name(direction);
        const bool available = node->state == game::ResourceState::Available;
        if (!target_found && available) {
            summary.target = "E target: " + std::string(name) + " (" + std::string(side) + ')';
            target_found = true;
        } else {
            summary.nearby.push_back(std::string(side) + ": " + std::string(name)
                                     + (available ? "" : " (depleted)"));
        }
    }

    int known = 0;
    game.visit_known_recipes([&](const game::RecipeDefinition&) { ++known; });
    summary.recipes = "Known recipes: " + std::to_string(known);
    summary.route = "West gate: ";
    if (!state.show_route) {
        summary.route += "off";
    } else if (game.region() != game::Region::Brackenvale) {
        summary.route += "Brackenvale only";
    } else if (state.route.length == 0) {
        summary.route += "no route";
    } else {
        summary.route += std::to_string(state.route.length - 1) + " steps";
    }
    return summary;
}

Element framed(std::string_view title, Element content, bool ascii, Color trim)
{
    auto panel = vbox(text(title) | bold | color(trim), std::move(content) | flex);
    if (!ascii) {
        return panel | borderStyled(DOUBLE, trim);
    }
    Cell edge;
    edge.character = "+";
    edge.foreground_color = trim;
    return panel | borderWith(edge);
}

std::string more_label(std::size_t count)
{
    return " +" + std::to_string(count) + " more";
}

std::string summary_line(std::string line, const std::vector<std::string>& entries, std::size_t& next,
                         int columns, bool last_line)
{
    const std::size_t first = next;
    for (; next < entries.size(); ++next) {
        const std::string_view separator = next == first ? "" : " | ";
        const auto remaining = entries.size() - next - 1;
        const auto suffix_size = last_line && remaining != 0 ? more_label(remaining).size() : 0;
        if (line.size() + separator.size() + entries[next].size() + suffix_size
            > static_cast<std::size_t>(columns)) {
            break;
        }
        line += separator;
        line += entries[next];
    }
    if (last_line && next < entries.size()) {
        line += more_label(entries.size() - next);
    }
    return line;
}

Element compact_sidebar(const Sidebar& summary, int columns, const Palette& palette, bool focused)
{
    const int width = columns - 4;
    std::size_t item = 0;
    const auto pouch = summary_line("Pouch: ", summary.items, item, width, true);
    const auto target = summary.nearby.empty() ? summary.target
        : summary.target + " | " + summary.nearby.front();
    const auto craft = summary.route + " | " + summary.recipes;
    return vbox(text(clip(summary.region, width)) | bold | color(palette.brass),
                text(clip(summary.quest, width)),
                text(clip(summary.coins, width)),
                text(clip(pouch.empty() ? "Pouch: empty" : pouch, width)),
                text(clip(target + " | " + craft, width)))
        | size(HEIGHT, EQUAL, compact_sidebar_rows) | bgcolor(focused ? palette.focused : palette.oak);
}

Element wide_sidebar(const Sidebar& summary, int rows, const Palette& palette, const ViewState& state)
{
    const int width = sidebar_columns - 4;
    Elements lines;
    for (const auto& line : wrap_line(summary.region, width)) {
        lines.push_back(text(line) | bold | color(palette.brass));
    }
    for (const auto& line : wrap_line(summary.quest, width)) {
        lines.push_back(text(line));
    }
    for (const auto& line : wrap_line(summary.coins, width)) {
        lines.push_back(text(line) | color(palette.brass));
    }
    for (const auto& entry : summary.equipment) {
        lines.push_back(text(entry));
    }
    lines.push_back(text(summary.skills));
    for (const auto& line : wrap_line(summary.target, width)) {
        lines.push_back(text(line) | color(palette.brass));
    }
    for (std::size_t index = 0; index < summary.nearby.size() && index < 3; ++index) {
        for (const auto& line : wrap_line(summary.nearby[index], width)) {
            lines.push_back(text(line));
        }
    }
    lines.push_back(text("Pouch") | bold | color(palette.brass));
    const int slots = rows - frame_rows - static_cast<int>(lines.size());
    if (summary.items.empty()) {
        lines.push_back(text("(empty)"));
    } else if (slots > 0) {
        const bool clipped = summary.items.size() > static_cast<std::size_t>(slots);
        const std::size_t visible = clipped ? static_cast<std::size_t>(slots - 1) : summary.items.size();
        for (std::size_t index = 0; index < visible; ++index) {
            lines.push_back(text(summary.items[index]));
        }
        if (clipped) {
            lines.push_back(text(more_label(summary.items.size() - visible)));
        }
    }
    const bool focused = state.focus == Focus::Panel;
    return framed(focused ? "Wayfarer [focused]" : "Wayfarer", vbox(std::move(lines)), state.ascii, palette.brass)
        | size(WIDTH, EQUAL, sidebar_columns) | bgcolor(focused ? palette.focused : palette.oak);
}

Element interactive_panel(const game::Game& game, const ViewState& state, const Layout& layout,
                          int columns, PanelBounds& bounds, const Palette& palette)
{
    const int preferred_width = layout.mode == LayoutMode::Wide ? columns / 2 : columns - 12;
    const int panel_width = std::clamp(preferred_width, minimum_columns, 60);
    const int interior = std::max(1, panel_width - frame_columns);
    const auto content = panel_content(game, state.panel, state.ascii);
    std::vector<std::string> details;
    for (const auto& detail : content.details) {
        const auto lines = wrap_text_lines(detail, static_cast<std::size_t>(interior));
        details.insert(details.end(), lines.begin(), lines.end());
    }
    const int rows = panel_body_rows(layout);
    bounds.page = panel_page(state.panel.selected, content.rows.size(), panel_page_size(rows, details.size()));
    const auto page = bounds.page;
    Elements body;
    if (page.count != 0) {
        Elements entries;
        for (std::size_t index = page.first; index < page.first + page.count; ++index) {
            const bool selected = index == page.selected;
            const auto label = clip(content.rows[index].label, interior - 2);
            auto row = text((selected ? "> " : "  ") + label);
            entries.push_back(selected ? row | bold | color(palette.brass) | bgcolor(palette.focused) : row);
        }
        body.push_back(vbox(std::move(entries)) | reflect(bounds.list));
        body.push_back(text("Rows " + std::to_string(page.first + 1) + "-" + std::to_string(page.first + page.count)
                            + " of " + std::to_string(content.rows.size())));
    } else if (details.empty()) {
        body.push_back(text("(empty)"));
    }
    for (const auto& detail : details) {
        body.push_back(text(detail));
    }
    return framed(content.title, vbox(std::move(body)), state.ascii, palette.brass)
        | size(WIDTH, EQUAL, panel_width)
        | size(HEIGHT, EQUAL, rows + frame_rows) | bgcolor(palette.oak)
        | clear_under | reflect(bounds.overlay);
}

Element controls(const ViewState& state)
{
    const auto& panel = state.panel;
    if (panel.quit_prompt || panel.pending_craft != game::RecipeId::Invalid || panel.pending_experiment) {
        return vbox(text("Y: confirm | N/Esc: cancel"), text(""));
    }
    switch (panel.active) {
    case Panel::None:
        return vbox(text(state.focus == Focus::Panel ? "Panel focused | Esc/Tab: return to world"
                                                     : "WASD Move | E Gather | T Talk | . Wait"),
                    text("I Bag | C Craft | J Book | ? Help"));
    case Panel::Craft:
        return vbox(text("Up/Down | Enter: review | E: experiment"), text("PgUp/PgDn: page | Esc: close"));
    case Panel::Experiment:
        if (panel.editing_draft) {
            return vbox(text("Up/Down | Left/Right: qty | Del: remove"), text("Tab: bag | F: review | Esc: back"));
        }
        return vbox(text("Up/Down | Enter: add | Tab: draft"), text("F: review experiment | Esc: back"));
    case Panel::Gather:
        return vbox(text("Up/Down: target | Enter: gather"), text("Esc: close"));
    case Panel::Market:
        return vbox(text("Tab: buy/sell/contracts | Enter: trade"), text("PgUp/PgDn: page | Esc: close"));
    case Panel::Map:
        return vbox(text("Up/Down: region"), text("Esc: close"));
    case Panel::Inspector:
        return vbox(text("Up/Down: structure | PgUp/PgDn: page"), text("Esc: close"));
    case Panel::Dialogue:
        return vbox(text("Enter/Esc: close conversation"), text(""));
    case Panel::Journal:
        return vbox(text("Up/Down: browse | Tab: field guide"), text("PgUp/PgDn: page | Esc: close"));
    case Panel::Catalogue:
        return vbox(text("Up/Down: browse | Tab: recipes"), text("PgUp/PgDn: page | Esc: close"));
    default:
        return vbox(text("Up/Down: browse | PgUp/PgDn: page"), text("Esc: close"));
    }
}

Element activity_feed(const game::Game& game, const ViewState& state, const Palette& palette, int columns)
{
    const auto notice = "Log: " + state.notice;
    const int notice_rows = notice.size() > static_cast<std::size_t>(columns) ? 2 : 1;
    const auto history_limit = static_cast<std::size_t>(feed_rows - notice_rows);
    Elements lines{paragraph(notice) | size(HEIGHT, EQUAL, notice_rows) | color(palette.brass)};
    game.visit_history([&](const game::ActionRecord& action) {
        if (lines.size() <= history_limit) {
            lines.push_back(text(action_text(action)));
        }
    });
    if (lines.size() == 1) {
        lines.push_back(text("No actions recorded."));
    }
    return vbox(std::move(lines)) | size(HEIGHT, EQUAL, feed_rows) | bgcolor(palette.oak);
}

} // namespace

ftxui::Element render_game(const game::Game& game, const ViewState& state, const Layout& layout,
                           int columns, PanelBounds& bounds)
{
    // Initialize FTXUI colors only after the app has captured the original console modes.
    static const Palette palette;
    bounds.page = {};
    if (layout.mode == LayoutMode::TooSmall) {
        const std::string required = std::to_string(minimum_columns) + " x " + std::to_string(minimum_rows);
        auto prompt = state.panel.quit_prompt ? vbox(text("Quit Genesis?"), text("Y: yes | N/Esc: cancel"))
                            : vbox(text("Resize to at least " + required + "."), text("Q: quit confirmation"));
        return prompt | color(palette.parchment) | bgcolor(palette.umber);
    }

    const bool wide = layout.mode == LayoutMode::Wide;
    const auto summary = read_sidebar(game, state);
    const auto player = game.player_position();
    const auto& viewport = layout.viewport;
    const std::string region = game.adventure() ? std::string(game::region_name(game.region()))
                                                : "Brackenvale";
    const std::string chapter = game.adventure()
        ? std::string(game::chapter_name(game.adventure()->progress.chapter)) : "Classic";
    const std::string map_title = region + " | " + std::to_string(viewport.width) + "x"
        + std::to_string(viewport.height) + (state.ascii ? " | ASCII" : " | Unicode");
    auto map = render_world(game, viewport, state.route, state.ascii);
    auto world = framed(map_title, std::move(map), state.ascii, palette.brass)
        | size(HEIGHT, EQUAL, layout.world_panel_rows) | xflex | reflect(bounds.world);
    auto sidebar = (wide ? wide_sidebar(summary, layout.world_panel_rows, palette, state)
                         : compact_sidebar(summary, columns, palette, state.focus == Focus::Panel))
        | reflect(bounds.sidebar);
    auto content = wide ? hbox(std::move(world), std::move(sidebar)) : vbox(std::move(world), std::move(sidebar));
    if (state.panel.open()) {
        auto overlay = interactive_panel(game, state, layout, columns, bounds, palette);
        content = dbox(std::move(content), hbox(filler(), std::move(overlay)));
    }

    const std::string heading = "GENESIS | " + region + " | Turn " + std::to_string(game.turn())
        + " | Coins " + std::to_string(game.coins());
    const std::string position = "Chapter: " + chapter + " | Position: "
        + std::to_string(player.x) + "," + std::to_string(player.y) + " | Seed: "
        + std::to_string(game.world().seed());
    return vbox(
        vbox(text(clip(heading, columns)) | bold | color(palette.brass),
             text(clip(position, columns))) | bgcolor(palette.oak),
        std::move(content),
        activity_feed(game, state, palette, columns),
        controls(state))
        | color(palette.parchment) | bgcolor(palette.umber);
}

} // namespace genesis::tui
