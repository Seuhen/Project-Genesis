#ifndef GENESIS_TUI_PANELS_HPP
#define GENESIS_TUI_PANELS_HPP

#include "genesis/game/game.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace genesis::tui {

enum class Panel { None, Inventory, Journal, Catalogue, History, Craft, Experiment, Gather, Map, Market, Inspector, Dialogue, Help };
enum class PanelKey {
    None, Inventory, Journal, History, Craft, Gather, Map, Market, Inspector, Help, Experiment,
    Up, Down, PageUp, PageDown, Left, Right, Tab, Enter, Remove, Review, Yes, No, Escape, Quit
};

enum class MarketTab { Buy, Sell, Contracts };

struct PanelState {
    Panel active = Panel::None;
    std::size_t selected = 0;
    bool quit_prompt = false;
    game::RecipeId pending_craft = game::RecipeId::Invalid;
    bool pending_experiment = false;
    bool editing_draft = false;
    game::IngredientList draft;
    game::MerchantId merchant = game::MerchantId::Mira;
    MarketTab market_tab = MarketTab::Buy;
    bool pending_trade = false;
    game::ItemId pending_item = game::ItemId::Bread;
    std::size_t pending_index = 0;
    std::string dialogue_title;
    std::string dialogue_text;

    bool open() const { return quit_prompt || active != Panel::None; }
};

struct PanelRow {
    std::string label;
    std::variant<std::monostate, game::RecipeId, game::ItemId, game::Direction, game::ResourceSpecies,
                 std::size_t> value{};
};

struct PanelContent {
    std::string title;
    std::vector<PanelRow> rows;
    std::vector<std::string> details;
};

struct PanelPage {
    std::size_t first = 0;
    std::size_t count = 0;
    std::size_t selected = 0;
};

PanelKey panel_character(char key);
std::size_t panel_page_size(int body_rows, std::size_t detail_rows);
PanelPage panel_page(std::size_t selected, std::size_t rows, std::size_t page_size);
// Greedy word wrap used by the panel renderer; lines break at spaces, and an
// unbroken token longer than width is kept intact on one line.
std::vector<std::string> wrap_text_lines(std::string_view text, std::size_t width);
PanelContent panel_content(const game::Game& game, const PanelState& state, bool ascii = false);
std::string action_text(const game::ActionRecord& action);

// Returns true only for an explicitly confirmed quit. A zero body height blocks gameplay.
bool handle_panel(PanelKey key, PanelState& state, game::Game& game, std::string& notice, int body_rows);

// Resolves the merchant whose site is orthogonally adjacent to the player.
std::optional<game::MerchantId> adjacent_merchant(const game::Game& game);

} // namespace genesis::tui

#endif
