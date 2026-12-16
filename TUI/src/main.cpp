#include "genesis/game/game.hpp"
#include "genesis/launch_seed.hpp"
#include "genesis/terminal/terminal.hpp"

#if defined(GENESIS_WITH_TUI)
#include "tui/launch.hpp"
#endif

#include <exception>
#include <iostream>
#include <string_view>
#include <vector>

int main(int argc, char* argv[])
{
    std::vector<std::string_view> arguments;
    arguments.reserve(static_cast<std::size_t>(argc));
    for (int index = 1; index < argc; ++index) {
        arguments.emplace_back(argv[index]);
    }

    bool classic = false;
    std::vector<std::string_view> remaining;
    for (const auto argument : arguments) {
        if (argument == "--classic") {
            classic = true;
        } else {
            remaining.push_back(argument);
        }
    }

    if (!classic) {
#if defined(GENESIS_WITH_TUI)
        return genesis::tui::launch(argc, argv);
#else
        std::cerr << "This build contains only the classic frontend. Run genesis --classic.\n";
        return 1;
#endif
    }

    using genesis::game::Seed;
    Seed seed = 0;
    if (remaining.empty()) {
        seed = genesis::clock_seed();
    } else {
        if (remaining.size() != 2 || remaining[0] != "--seed") {
            std::cerr << "Usage: genesis --classic [--seed <0..4294967295>]\n";
            return 1;
        }
        if (!genesis::parse_seed(remaining[1], seed)) {
            std::cerr << "Invalid seed: expected an integer from 0 to 4294967295.\n";
            return 1;
        }
    }

    try {
        genesis::game::Game game(seed, 0, genesis::game::Mode::Classic);
        genesis::terminal::run(game);
    } catch (const std::exception& error) {
        std::cerr << "Genesis could not continue: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
