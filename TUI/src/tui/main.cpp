#include "launch.hpp"
#include "panels.hpp"
#include "view.hpp"

#include "genesis/game/saved_game.hpp"
#include "genesis/launch_seed.hpp"
#include "genesis/persistence/save.hpp"
#include "genesis/terminal/action_text.hpp"

#include <ftxui/component/app.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/color.hpp>
#include <ftxui/screen/terminal.hpp>

#include <algorithm>
#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef RGB
#else
#include <unistd.h>
#endif

namespace genesis::tui {
namespace {

namespace fs = std::filesystem;

#ifdef _WIN32
class ConsoleSession {
public:
    ConsoleSession() = default;
    ConsoleSession(const ConsoleSession&) = delete;
    ConsoleSession& operator=(const ConsoleSession&) = delete;

    ~ConsoleSession()
    {
        if (interactive_) {
            SetConsoleMode(input_, input_mode_);
            SetConsoleMode(output_, output_mode_);
        }
    }

    bool interactive() const { return interactive_; }

private:
    HANDLE input_ = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE output_ = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD input_mode_ = 0;
    DWORD output_mode_ = 0;
    bool interactive_ = GetConsoleMode(input_, &input_mode_) && GetConsoleMode(output_, &output_mode_);
};
#else
struct ConsoleSession {
    bool interactive() const { return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO); }
};
#endif

struct Options {
    std::optional<game::Seed> seed;
    bool ascii = false;
    bool mouse = true;
};

fs::path save_slot()
{
    return fs::path("saves") / "genesis-terminal.genesis";
}

bool read_options(int argc, char* argv[], Options& options)
{
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument = argv[index];
        if (argument == "--ascii") {
            options.ascii = true;
        } else if (argument == "--no-mouse") {
            options.mouse = false;
        } else if (argument == "--seed" && !options.seed && index + 1 < argc) {
            game::Seed seed = 0;
            if (!parse_seed(argv[++index], seed)) {
                std::cerr << "Invalid seed: expected an integer from 0 to 4294967295.\n";
                return false;
            }
            options.seed = seed;
        } else {
            std::cerr << "Usage: genesis [--seed <0..4294967295>] [--ascii] [--no-mouse] [--classic]\n";
            return false;
        }
    }
    return true;
}

std::string save_status_text(persistence::SaveStatus status)
{
    switch (status) {
    case persistence::SaveStatus::Ok: return "Saved";
    case persistence::SaveStatus::Missing: return "No save file found";
    case persistence::SaveStatus::Invalid: return "The save file is not valid";
    case persistence::SaveStatus::Incompatible: return "The save file version is not supported";
    case persistence::SaveStatus::IoError: return "The save file could not be read or written";
    }
    return "Unknown save error";
}

std::unique_ptr<game::Game> new_adventure(const Options& options)
{
    return std::make_unique<game::Game>(options.seed ? *options.seed : genesis::clock_seed(),
                                        0, game::Mode::Adventure);
}

std::unique_ptr<game::Game> load_adventure(std::string& notice)
{
    auto loaded = persistence::load(save_slot(), true);
    if (loaded.status != persistence::SaveStatus::Ok || !loaded.game) {
        notice = save_status_text(loaded.status) + ". Start a new adventure instead.";
        return nullptr;
    }
    notice = "Loaded " + save_slot().string() + " at turn " + std::to_string(loaded.game->turn()) + ".";
    return std::move(loaded.game);
}

bool is_enter(const ftxui::Event& event)
{
    // Native consoles and pseudo-consoles disagree on whether Enter arrives as
    // the Return event or as a raw carriage-return/line-feed character.
    return event == ftxui::Event::Return || event == ftxui::Event::CtrlM
        || (event.is_character() && (event.character() == "\r" || event.character() == "\n"));
}

enum class TitleResult { NewGame, Continue, Quit };

TitleResult title_screen(bool save_available, std::string& notice)
{
    using namespace ftxui;
    const auto brass = Color::RGB(224, 178, 99);
    const auto parchment = Color::RGB(229, 213, 180);
    const auto umber = Color::RGB(25, 21, 24);
    const auto oak = Color::RGB(39, 27, 24);
    const std::vector<std::string> entries{
        "New adventure",
        save_available ? "Continue saved adventure" : "Continue (no save yet)",
        "Quit"
    };
    int selected = 0;
    TitleResult result = TitleResult::Quit;
    auto app = App::FullscreenAlternateScreen();
    app.TrackMouse(false);

    auto renderer = Renderer([&] {
        Elements menu;
        for (std::size_t index = 0; index < entries.size(); ++index) {
            auto row = text((index == static_cast<std::size_t>(selected) ? "> " : "  ") + entries[index]);
            menu.push_back(index == static_cast<std::size_t>(selected)
                ? row | bold | color(brass) | bgcolor(oak) : row);
        }
        return vbox(
            filler(),
            text("GENESIS") | bold | center | color(brass),
            text("A Data Structures-Driven Sandbox RPG") | center | color(parchment),
            text("Academic Edition 2.0 | Terminal") | center | color(parchment),
            text(""),
            vbox(std::move(menu)) | center,
            text(""),
            text(notice.empty() ? " " : notice) | center | color(parchment),
            text(save_available ? "Save: " + save_slot().string() : "No save file yet")
                | center | color(brass),
            filler(),
            text("Up/Down select | Enter confirm | Esc quit") | center | color(parchment))
            | color(parchment) | bgcolor(umber);
    });
    auto interactive = CatchEvent(renderer, [&](const Event& event) {
        if (event == Event::ArrowUp) {
            selected = (selected + static_cast<int>(entries.size()) - 1) % static_cast<int>(entries.size());
            return true;
        }
        if (event == Event::ArrowDown || event == Event::Tab) {
            selected = (selected + 1) % static_cast<int>(entries.size());
            return true;
        }
        if (event == Event::Escape) {
            result = TitleResult::Quit;
            app.Exit();
            return true;
        }
        if (event.is_character() && event.character().size() == 1) {
            const char key = event.character().front();
            if (key == 'q' || key == 'Q') {
                result = TitleResult::Quit;
                app.Exit();
                return true;
            }
        }
        if (is_enter(event)) {
            if (selected == 0) {
                result = TitleResult::NewGame;
                app.Exit();
            } else if (selected == 1) {
                if (save_available) {
                    result = TitleResult::Continue;
                    app.Exit();
                } else {
                    notice = "No save yet. Choose New adventure and press K to save.";
                }
            } else {
                result = TitleResult::Quit;
                app.Exit();
            }
            return true;
        }
        return false;
    });
    app.Loop(interactive);

    return result;
}

Command key_command(const ftxui::Event& event)
{
    using ftxui::Event;
    if (event == Event::ArrowUp) return Command::North;
    if (event == Event::ArrowLeft) return Command::West;
    if (event == Event::ArrowDown) return Command::South;
    if (event == Event::ArrowRight) return Command::East;
    if (event == Event::Tab || event == Event::TabReverse) return Command::ChangeFocus;
    if (event == Event::Escape) return Command::Escape;
    if (event.is_character() && event.character().size() == 1) {
        return character_command(event.character().front());
    }
    return Command::None;
}

PanelKey panel_key(const ftxui::Event& event)
{
    using ftxui::Event;
    if (event == Event::ArrowUp) return PanelKey::Up;
    if (event == Event::ArrowDown) return PanelKey::Down;
    if (event == Event::ArrowLeft) return PanelKey::Left;
    if (event == Event::ArrowRight) return PanelKey::Right;
    if (event == Event::PageUp) return PanelKey::PageUp;
    if (event == Event::PageDown) return PanelKey::PageDown;
    if (event == Event::Tab || event == Event::TabReverse) return PanelKey::Tab;
    if (is_enter(event)) return PanelKey::Enter;
    if (event == Event::Delete || event == Event::Backspace) return PanelKey::Remove;
    if (event == Event::Escape) return PanelKey::Escape;
    if (event == Event::F1) return PanelKey::Help;
    if (event == Event::F2) return PanelKey::Inspector;
    if (event.is_character() && event.character().size() == 1) {
        return panel_character(event.character().front());
    }
    return PanelKey::None;
}

bool opens_panel(PanelKey key)
{
    switch (key) {
    case PanelKey::Inventory:
    case PanelKey::Journal:
    case PanelKey::History:
    case PanelKey::Craft:
    case PanelKey::Gather:
    case PanelKey::Map:
    case PanelKey::Market:
    case PanelKey::Inspector:
    case PanelKey::Help:
        return true;
    default:
        return false;
    }
}

void refresh_route(const game::Game& game, ViewState& state)
{
    if (state.show_route && game.region() == game::Region::Brackenvale) {
        game.navigation().find_route(game.player_position(), game::World::west_gate, state.route,
                                     game.adventure() ? game.region() : game::Region::Count);
    } else {
        state.route.length = 0;
    }
}

void talk(game::Game& game, ViewState& state)
{
    if (!game.adventure()) {
        state.notice = "The classic sandbox has nobody to talk to.";
        return;
    }
    for (const auto direction : game::interaction_order) {
        auto target = game.player_position();
        switch (direction) {
        case game::Direction::North: --target.y; break;
        case game::Direction::West: --target.x; break;
        case game::Direction::South: ++target.y; break;
        case game::Direction::East: ++target.x; break;
        }
        if (!game.site_at(target)) continue;
        const auto reply = game.interact(target);
        if (!reply) break;
        state.panel = PanelState{};
        state.panel.active = Panel::Dialogue;
        state.panel.dialogue_title = std::string(reply->title);
        state.panel.dialogue_text = std::string(reply->text);
        state.notice = reply->chapter_completed
            ? std::string(reply->title) + " advanced the quest."
            : "Spoke with " + std::string(reply->title) + ".";
        return;
    }
    state.notice = "No person or landmark within reach. Stand beside one and press T.";
}

void dispatch(Command command, game::Game& game, ViewState& state)
{
    if (const auto direction = movement_direction(command)) {
        const auto before = game.region();
        const auto result = game.move(*direction);
        state.notice = terminal::movement_message(result);
        if (result == game::MoveResult::Moved && (state.show_route || before != game.region())) {
            refresh_route(game, state);
        }
        return;
    }

    switch (command) {
    case Command::Gather:
        state.notice = terminal::gathering_message(game.gather());
        break;
    case Command::Interact:
        talk(game, state);
        break;
    case Command::Wait:
        state.notice = terminal::waiting_message(game.wait());
        break;
    case Command::Route:
        state.show_route = !state.show_route;
        refresh_route(game, state);
        break;
    case Command::Glyphs:
        state.ascii = !state.ascii;
        break;
    case Command::ChangeFocus:
        state.focus = state.focus == Focus::World ? Focus::Panel : Focus::World;
        break;
    default:
        break;
    }
}

void run(std::unique_ptr<game::Game>& game, const Options& options, std::string notice)
{
    ViewState state;
    state.ascii = options.ascii;
    state.notice = std::move(notice);
    PanelBounds bounds;
    auto app = ftxui::App::FullscreenAlternateScreen();
    app.TrackMouse(options.mouse);
    auto layout_for = [&](ftxui::Dimensions dimensions) {
        return calculate_layout(dimensions.dimx, dimensions.dimy, game->player_position());
    };
    auto view = ftxui::Renderer([&] {
        const auto dimensions = ftxui::Terminal::Size();
        return render_game(*game, state, layout_for(dimensions), dimensions.dimx, bounds);
    });
    view = ftxui::CatchEvent(view, [&](ftxui::Event event) {
        const auto layout = layout_for(ftxui::Terminal::Size());
        const auto mode = layout.mode;
        const int rows = panel_body_rows(layout);

        if (event.is_character() && event.character().size() == 1) {
            const auto action = save_load_action(event.character().front());
            if (action == SaveLoadAction::Save) {
                const auto status = persistence::save(*game, save_slot());
                state.notice = save_status_text(status) + (status == persistence::SaveStatus::Ok
                    ? " to " + save_slot().string() : ".");
                return true;
            }
            if (action == SaveLoadAction::Load) {
                std::string notice;
                auto loaded = load_adventure(notice);
                if (loaded) {
                    game = std::move(loaded);
                    state.panel = PanelState{};
                    state.focus = Focus::World;
                    state.show_route = false;
                    state.route.length = 0;
                }
                state.notice = notice;
                return true;
            }
        }

        if (event.is_mouse()) {
            const auto& mouse = event.mouse();
            if (!options.mouse || mode == LayoutMode::TooSmall) {
                return true;
            }
            const bool pressed = mouse.button == ftxui::Mouse::Left && mouse.motion == ftxui::Mouse::Pressed;
            if (state.panel.open()) {
                if (bounds.page.count != 0 && bounds.overlay.Contain(mouse.x, mouse.y)) {
                    if (pressed && bounds.list.Contain(mouse.x, mouse.y)) {
                        const auto row = static_cast<std::size_t>(mouse.y - bounds.list.y_min);
                        if (row < bounds.page.count) {
                            state.panel.selected = bounds.page.first + row;
                        }
                    } else if (mouse.button == ftxui::Mouse::WheelUp || mouse.button == ftxui::Mouse::WheelDown) {
                        const auto key = mouse.button == ftxui::Mouse::WheelUp ? PanelKey::Up : PanelKey::Down;
                        handle_panel(key, state.panel, *game, state.notice, rows);
                    }
                }
            } else if (pressed) {
                if (bounds.sidebar.Contain(mouse.x, mouse.y)) {
                    state.focus = Focus::Panel;
                } else if (bounds.world.Contain(mouse.x, mouse.y)) {
                    state.focus = Focus::World;
                }
            }
            return true;
        }

        const auto panel_input = panel_key(event);
        if (state.panel.open() && !state.panel.quit_prompt && rows > 0 && key_command(event) == Command::Glyphs) {
            state.ascii = !state.ascii;
            return true;
        }
        if (state.panel.open() || opens_panel(panel_input)) {
            if (handle_panel(panel_input, state.panel, *game, state.notice, rows)) {
                app.Exit();
            }
            // The FTXUI loop still needs terminal/unknown events, such as resize.
            return panel_input != PanelKey::None;
        }

        const auto key = key_command(event);
        const auto active = active_command(key, mode, state.focus);
        if (active == Command::Quit) {
            handle_panel(PanelKey::Quit, state.panel, *game, state.notice, rows);
        } else {
            dispatch(active, *game, state);
        }
        return key != Command::None;
    });
    app.Loop(view);
}

} // namespace
} // namespace genesis::tui

int genesis::tui::launch(int argc, char* argv[])
{
    using namespace genesis::tui;

    Options options;
    if (!read_options(argc, argv, options)) {
        return 1;
    }

    // Capture modes before FTXUI probes or initializes any colors.
    const ConsoleSession console;
    if (!console.interactive()) {
        std::cerr << "genesis needs an interactive terminal for the fullscreen edition.\n"
                     "Use genesis --classic for the dependency-free fallback.\n";
        return 1;
    }

    try {
        const bool save_available = fs::exists(save_slot());
        std::string notice;
        const auto choice = title_screen(save_available, notice);
        if (choice == TitleResult::Quit) {
            return 0;
        }
        std::unique_ptr<game::Game> game;
        if (choice == TitleResult::Continue) {
            game = load_adventure(notice);
        }
        if (!game) {
            game = new_adventure(options);
            notice = "New adventure. Press ? for controls, then speak to Mira with T.";
        }
        run(game, options, notice);
    } catch (const std::exception& error) {
        std::cerr << "Genesis could not continue: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
