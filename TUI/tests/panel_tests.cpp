#include "panels.hpp"
#include "genesis/game/saved_game.hpp"
#include "test_support.hpp"

#include <initializer_list>

namespace {

using namespace genesis::game;
using namespace genesis::tui;
using genesis::test::TestChecks;

struct Session {
    explicit Session(bool stocked = false) : owned_game(make_game(stocked)), game(*owned_game) {}

    static std::unique_ptr<Game> make_game(bool stocked)
    {
        SavedGame save;
        save.seed = 42;
        if (stocked) {
            save.items[save.item_count++] = {ItemId::OakWood, 2};
            save.items[save.item_count++] = {ItemId::PineWood, 3};
            save.items[save.item_count++] = {ItemId::Granite, 2};
        }
        return Game::restore(save);
    }
    std::unique_ptr<Game> owned_game;
    Game& game;
    PanelState panel;
    std::string notice;

    void keys(std::initializer_list<PanelKey> keys)
    {
        for (const auto key : keys) {
            handle_panel(key, panel, game, notice, 10);
        }
    }

    int quantity(ItemId item) const
    {
        const auto* stack = game.inventory().find(item);
        return stack ? stack->quantity : 0;
    }
};

bool has_row(const PanelContent& content, std::string_view text)
{
    for (const auto& row : content.rows) {
        if (row.label.find(text) != std::string::npos) {
            return true;
        }
    }
    return false;
}

bool has_detail(const PanelContent& content, std::string_view text)
{
    for (const auto& detail : content.details) {
        if (detail == text) {
            return true;
        }
    }
    return false;
}

void test_craft(TestChecks& checks)
{
    using Key = PanelKey;
    Session session(true);
    session.keys({Key::Craft});
    const auto recipes = panel_content(session.game, session.panel);
    checks.expect(has_row(recipes, "Berry Ration") && !has_row(recipes, "Herb Sachet")
                      && has_detail(recipes, "Berries: 2 / 0"),
                  "only known recipes appear and selected ingredients show required and owned amounts");
    session.keys({Key::Enter, Key::Yes});
    checks.expect(session.game.turn() == 0 && session.quantity(ItemId::OakWood) == 2
                      && session.notice.find("not have enough") != std::string::npos,
                  "failed crafting displays feedback and leaves turn and inventory alone");

    session.keys({Key::Down, Key::Down, Key::Enter, Key::Enter});
    checks.expect(session.game.turn() == 0 && session.panel.pending_craft == RecipeId::StoneHatchet,
                  "Enter selects a stable recipe but does not commit");
    handle_panel(Key::Yes, session.panel, session.game, session.notice, 0);
    checks.expect(session.game.turn() == 0 && session.panel.pending_craft == RecipeId::StoneHatchet,
                  "a confirmation cannot craft when the window is too small");
    session.keys({Key::Escape});
    checks.expect(session.panel.active == Panel::Craft && session.game.turn() == 0
                      && session.panel.pending_craft == RecipeId::Invalid,
                  "Escape cancels just the confirmation");
    session.keys({Key::Enter, Key::Yes, Key::Yes, Key::Escape, Key::Inventory});
    checks.expect(session.game.turn() == 1 && session.quantity(ItemId::PineWood) == 1
                      && session.quantity(ItemId::Granite) == 1
                      && has_row(panel_content(session.game, session.panel), "Stone Hatchet x1"),
                  "confirmed craft uses the engine once and appears immediately in inventory");
    session.keys({Key::Escape, Key::History});
    checks.expect(has_row(panel_content(session.game, session.panel), "Turn 1: crafted Stone Hatchet x1"),
                  "history shows the engine's crafting record");
}

void test_experiment(TestChecks& checks)
{
    using Key = PanelKey;
    Session session(true);
    session.keys({Key::Craft, Key::Experiment, Key::Enter, Key::Right, Key::Right});
    checks.expect(session.panel.editing_draft && session.panel.draft.entries[0].quantity == 2
                      && session.quantity(ItemId::OakWood) == 2, "draft quantity is bounded by stock without spending it");
    session.keys({Key::Left, Key::Review, Key::No});
    checks.expect(!session.panel.pending_experiment && session.panel.draft.entries[0].quantity == 1,
                  "cancellation preserves the draft for editing");
    session.keys({Key::Review, Key::Yes});
    checks.expect(session.notice == "Experiment failed. Materials kept." && session.game.turn() == 0
                      && session.quantity(ItemId::OakWood) == 2,
                  "failed experimentation uses a generic result and preserves state");
    session.keys({Key::Remove, Key::Escape, Key::Escape});
    checks.expect(!session.panel.open() && session.panel.draft.count == 0 && session.game.turn() == 0,
                  "removing ingredients and closing do not advance time");

    checks.expect(session.game.move(Direction::North) == MoveResult::Moved
                      && session.game.gather().species == ResourceSpecies::Chamomile
                      && session.game.move(Direction::South) == MoveResult::Moved
                      && session.game.move(Direction::South) == MoveResult::Moved
                      && session.game.gather().species == ResourceSpecies::Lavender,
                  "arrange a live inventory with chamomile and lavender");
    session.keys({Key::Craft, Key::Experiment, Key::Down, Key::Down, Key::Down, Key::Down, Key::Enter,
                  Key::Tab, Key::Down, Key::Down, Key::Down, Key::Enter, Key::Review});
    checks.expect(session.game.turn() == 5 && session.quantity(ItemId::Lavender) == 1
                      && !session.game.known_recipe(RecipeId::HerbSachet),
                  "choosing and reviewing ingredients neither consumes them nor reveals a hidden recipe");
    session.keys({Key::Yes});
    checks.expect(session.game.turn() == 6 && session.quantity(ItemId::HerbSachet) == 1
                      && session.quantity(ItemId::Chamomile) == 0 && session.quantity(ItemId::Lavender) == 0
                      && session.notice == "Discovered Herb Sachet x1.",
                  "reverse-order ingredients use canonical engine discovery and consume one turn");
    session.keys({Key::Escape, Key::Escape, Key::Journal});
    checks.expect(has_row(panel_content(session.game, session.panel), "Herb Sachet") && session.game.turn() == 6,
                  "the reopened journal shows the discovery with no new turn");
}

void test_draft_capacity(TestChecks& checks)
{
    using Key = PanelKey;
    Session session(true);
    session.keys({Key::Craft, Key::Experiment, Key::Enter, Key::Tab, Key::Enter});
    session.keys({Key::Tab, Key::Enter});
    checks.expect(session.panel.draft.count == 2 && session.notice == "No more of that ingredient.",
                  "duplicate records cannot exceed the stack total");
    session.keys({Key::Down, Key::Enter, Key::Tab, Key::Down, Key::Down, Key::Enter});
    session.keys({Key::Tab, Key::Down, Key::Enter});
    checks.expect(session.panel.draft.count == 4 && session.notice == "Draft already has four records.",
                  "a fifth record is rejected");
    session.keys({Key::Tab, Key::Down, Key::Remove});
    checks.expect(session.panel.draft.count == 3 && session.panel.draft.entries[1].item == ItemId::PineWood
                      && session.game.turn() == 0 && session.quantity(ItemId::OakWood) == 2,
                  "removal compacts records without spending items");
}

void test_gather(TestChecks& checks)
{
    using Key = PanelKey;
    Session session;
    checks.expect(session.game.move(Direction::North) == MoveResult::Moved, "reach the garden");
    const auto invalid = session.game.gather(static_cast<Direction>(99));
    checks.expect(invalid.status == GatherStatus::NoAdjacentResource && session.game.turn() == 1,
                  "invalid explicit direction cannot harvest from the player tile");
    session.keys({Key::Gather, Key::Down, Key::Enter});
    checks.expect(session.game.turn() == 2 && session.quantity(ItemId::Berries) == 3
                      && session.quantity(ItemId::Chamomile) == 0 && !session.panel.open(),
                  "direct gathering can select berries ahead of the default chamomile target");
    session.keys({Key::Gather, Key::Down, Key::Enter});
    checks.expect(session.game.turn() == 2 && session.quantity(ItemId::Berries) == 3
                      && session.notice.find("depleted") != std::string::npos,
                  "choosing a depleted resource preserves turn and inventory");
    checks.expect(session.game.gather().species == ResourceSpecies::Chamomile && session.game.turn() == 3,
                  "default gathering still follows the original priority");
}

void test_adventure_panels(TestChecks& checks)
{
    using Key = PanelKey;
    Game game(42, 0, Mode::Adventure);
    PanelState panel;
    std::string notice;

    handle_panel(Key::Market, panel, game, notice, 10);
    checks.expect(panel.active == Panel::None
                      && notice == "Stand beside Mira, Rowan, Tamsin or Elin to trade.",
                  "the market refuses to open away from a merchant");

    checks.expect(game.move(Direction::North) == MoveResult::Moved && game.turn() == 1,
                  "step beside Mira to trade");
    handle_panel(Key::Market, panel, game, notice, 10);
    const auto market = panel_content(game, panel);
    checks.expect(panel.active == Panel::Market && panel.merchant == MerchantId::Mira
                      && market.title == "Market | Mira | Buy"
                      && has_detail(market, "Coins: 30 | Lifetime: 0 | Newcomer")
                      && market.rows.size() >= 2 && market.rows[1].label.find("Charcoal") != std::string::npos,
                  "the market opens beside Mira and sorts offers by name");

    handle_panel(Key::Down, panel, game, notice, 10);
    handle_panel(Key::Enter, panel, game, notice, 10);
    checks.expect(panel.pending_trade && game.turn() == 1 && game.coins() == 30,
                  "selecting an offer only stages the trade");
    handle_panel(Key::Yes, panel, game, notice, 10);
    checks.expect(game.coins() == 22 && game.turn() == 1
                      && game.inventory().find(ItemId::Charcoal) != nullptr,
                  "buying one Charcoal costs 8 coins without spending a turn");

    handle_panel(Key::Tab, panel, game, notice, 10);
    checks.expect(panel.market_tab == MarketTab::Sell, "Tab switches the market to selling");
    handle_panel(Key::Enter, panel, game, notice, 10);
    checks.expect(panel.pending_trade && game.coins() == 22, "selecting a stack stages the sale");
    handle_panel(Key::Yes, panel, game, notice, 10);
    checks.expect(game.coins() == 24 && game.turn() == 1
                      && game.inventory().find(ItemId::Charcoal) == nullptr,
                  "selling the Charcoal earns 2 coins and clears the stack");

    handle_panel(Key::Tab, panel, game, notice, 10);
    checks.expect(panel.market_tab == MarketTab::Contracts, "Tab reaches the contract tab");
    handle_panel(Key::Enter, panel, game, notice, 10);
    handle_panel(Key::Yes, panel, game, notice, 10);
    checks.expect(game.coins() == 24 && game.turn() == 1 && !notice.empty(),
                  "a failed contract keeps coins and time unchanged");
    handle_panel(Key::Escape, panel, game, notice, 10);
    checks.expect(panel.active == Panel::None, "Escape closes the market");

    handle_panel(Key::Map, panel, game, notice, 10);
    const auto map = panel_content(game, panel);
    checks.expect(panel.active == Panel::Map && map.title.rfind("Regional map", 0) == 0
                      && map.rows.size() == static_cast<std::size_t>(region_count)
                      && has_detail(map, "Brackenvale (you are here)")
                      && has_detail(map, "Quest: " + std::string(game.objective().text)),
                  "the map lists every region and the current quest");
    handle_panel(Key::Escape, panel, game, notice, 10);

    handle_panel(Key::Inspector, panel, game, notice, 10);
    const auto inspector = panel_content(game, panel);
    checks.expect(panel.active == Panel::Inspector
                      && inspector.title.find("DSA Inspector") != std::string::npos
                      && has_row(inspector, "Recipe BST")
                      && has_row(inspector, "Ingredient hash")
                      && has_row(inspector, "Regional graph"),
                  "the Inspector reports the live manual structures");
    handle_panel(Key::Escape, panel, game, notice, 10);

    panel.active = Panel::Dialogue;
    panel.dialogue_title = "Mira";
    panel.dialogue_text = "Welcome to Brackenvale.";
    const auto dialogue = panel_content(game, panel);
    checks.expect(dialogue.title == "Mira" && has_detail(dialogue, "Welcome to Brackenvale."),
                  "dialogue content renders from the engine reply");
    handle_panel(Key::Escape, panel, game, notice, 10);
    checks.expect(panel.active == Panel::None && game.turn() == 1,
                  "closing a conversation does not advance time");
}

void test_classic_panel_guard(TestChecks& checks)
{
    using Key = PanelKey;
    Session session;
    session.keys({Key::Market});
    checks.expect(session.panel.active == Panel::None
                      && session.notice == "Stand beside Mira, Rowan, Tamsin or Elin to trade.",
                  "classic mode has no merchants to trade with");
    session.keys({Key::Map});
    const auto map = panel_content(session.game, session.panel);
    checks.expect(map.title == "Regional map" && has_detail(map, "Classic mode has no regional map."),
                  "the map explains that classic mode has no regions");
}

void test_scroll_and_quit(TestChecks& checks)
{
    using Key = PanelKey;
    Session session;
    for (int index = 0; index < 20; ++index) {
        session.game.wait();
    }
    session.keys({Key::History, Key::PageDown});
    const auto history = panel_content(session.game, session.panel);
    const auto page = panel_page(session.panel.selected, history.rows.size(), 8);
    checks.expect(page.first == 8 && page.selected == 8 && page.count == 8
                      && history.rows[page.first].label == "Turn 12: waited",
                  "Page Down reaches older engine history");
    const auto resized = panel_page(session.panel.selected, history.rows.size(), 3);
    checks.expect(resized.first == 6 && resized.selected == 8 && resized.count == 3,
                  "resizing keeps the selected entry visible on its new page");
    session.keys({Key::PageDown, Key::PageDown, Key::Down});
    checks.expect(session.panel.selected == 19 && session.game.turn() == 20,
                  "scrolling clamps at the last record without advancing time");
    session.keys({Key::Quit, Key::Down, Key::No});
    checks.expect(session.panel.active == Panel::History && session.panel.selected == 19,
                  "canceling quit returns to the previous panel and selection");
    session.keys({Key::Quit});
    checks.expect(handle_panel(Key::Yes, session.panel, session.game, session.notice, 0)
                      && session.game.turn() == 20, "only confirmation quits, even below minimum size");
    checks.expect(panel_character('C') == Key::Craft && panel_character('i') == Key::Inventory
                      && panel_character('j') == Key::Journal && panel_character('h') == Key::History
                      && panel_character('k') == Key::None && panel_character('l') == Key::None
                      && panel_character('w') == Key::None && panel_character('.') == Key::None,
                  "panel keys do not map world movement, waiting or save/load shortcuts");
}

void test_help_bindings(TestChecks& checks)
{
    using Key = PanelKey;
    Session session;
    session.keys({Key::Help});
    const auto help = panel_content(session.game, session.panel);
    checks.expect(session.panel.active == Panel::Help && has_row(help, "K: save | L: load | ?: help")
                      && !has_row(help, "F5") && !has_row(help, "F9"),
                  "help lists the K and L save/load shortcuts");
    session.panel.quit_prompt = true;
    const auto quit = panel_content(session.game, session.panel);
    checks.expect(!quit.details.empty() && quit.details.front().find("Save with K first") != std::string::npos
                      && quit.details.front().find("F5") == std::string::npos,
                  "the quit prompt recommends the current save shortcut");
}

void test_field_guide(TestChecks& checks)
{
    using Key = PanelKey;
    Session session;
    session.keys({Key::Journal});
    const auto recipes = panel_content(session.game, session.panel);
    checks.expect(session.panel.active == Panel::Journal && has_row(recipes, "Berry Ration"),
                  "the journal opens on known recipes");
    session.keys({Key::Tab});
    const auto empty = panel_content(session.game, session.panel);
    checks.expect(session.panel.active == Panel::Catalogue
                      && empty.title == "Field guide | recorded resources" && empty.rows.empty()
                      && has_detail(empty, "Gather a resource to record it here.")
                      && has_detail(empty, "Recorded 0 of 11 resource species."),
                  "Tab opens an empty field guide before the first harvest");

    checks.expect(session.game.move(Direction::North) == MoveResult::Moved
                      && session.game.gather().species == ResourceSpecies::Chamomile
                      && session.game.resource_recorded(ResourceSpecies::Chamomile)
                      && !session.game.resource_recorded(ResourceSpecies::Oak),
                  "a successful harvest records only that species");
    const auto guide = panel_content(session.game, session.panel);
    checks.expect(guide.rows.size() == 1 && guide.rows[0].label == u8"\u2055 Chamomile | Herb"
                      && has_detail(guide, u8"\u2055 Chamomile")
                      && has_detail(guide, "Category: Herb")
                      && has_detail(guide, "Harvest: Chamomile x1")
                      && has_detail(guide, "Regrows in 8 turns.")
                      && has_detail(guide, "Recorded 1 of 11 resource species."),
                  "the field guide shows the tile glyph, harvest and regrowth data");
    session.keys({Key::Tab});
    checks.expect(session.panel.active == Panel::Journal, "Tab returns from the field guide to recipes");
}

void test_quit_wrap(TestChecks& checks)
{
    Game game(42);
    PanelState panel;
    panel.quit_prompt = true;
    const auto quit = panel_content(game, panel);
    checks.expect(quit.title == "Quit Genesis?" && quit.details.size() == 1,
                  "the quit prompt supplies its explanation as text");
    const auto lines = wrap_text_lines(quit.details.front(), 40);
    checks.expect(lines.size() >= 2 && lines.front().size() <= 40 && lines.back().size() <= 40
                      && lines.back().find("continue later.") != std::string::npos,
                  "the quit explanation wraps inside a narrow panel instead of running off screen");
}

} // namespace

int run_panel_suite()
{
    TestChecks checks;
    test_craft(checks);
    test_experiment(checks);
    test_draft_capacity(checks);
    test_gather(checks);
    test_adventure_panels(checks);
    test_classic_panel_guard(checks);
    test_scroll_and_quit(checks);
    test_help_bindings(checks);
    test_field_guide(checks);
    test_quit_wrap(checks);
    return checks.finish("Interactive panels");
}
