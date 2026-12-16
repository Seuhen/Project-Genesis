#ifndef GENESIS_TUI_VIEW_HPP
#define GENESIS_TUI_VIEW_HPP

#include "presentation.hpp"
#include "panels.hpp"
#include "genesis/game/game.hpp"

#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/box.hpp>

#include <string>

namespace genesis::tui {

struct ViewState {
    bool ascii = false;
    bool show_route = false;
    Focus focus = Focus::World;
    PanelState panel;
    game::WorldRoute route;
    std::string notice = "Speak to Mira, then follow the quest in the sidebar.";
};

struct PanelBounds {
    ftxui::Box world{};
    ftxui::Box sidebar{};
    ftxui::Box overlay{};
    ftxui::Box list{};
    PanelPage page;
};

inline int panel_body_rows(const Layout& layout)
{
    if (layout.mode == LayoutMode::TooSmall) {
        return 0;
    }
    return layout.world_panel_rows + (layout.mode == LayoutMode::Compact ? compact_sidebar_rows : 0) - frame_rows;
}

// Sites and passages are overlaid on their terrain so the campaign stays readable.
ftxui::Element render_world(const game::Game& game, const Viewport& viewport,
                            const game::WorldRoute& route, bool ascii);

ftxui::Element render_game(const game::Game& game, const ViewState& state, const Layout& layout,
                           int columns, PanelBounds& bounds);

} // namespace genesis::tui

#endif
