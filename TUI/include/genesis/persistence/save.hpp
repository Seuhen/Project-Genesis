#ifndef GENESIS_PERSISTENCE_SAVE_HPP
#define GENESIS_PERSISTENCE_SAVE_HPP

#include "genesis/game/game.hpp"

#include <filesystem>

namespace genesis::persistence {

enum class SaveStatus { Ok, Missing, Invalid, Incompatible, IoError };

struct LoadResult {
    SaveStatus status;
    std::unique_ptr<game::Game> game{};
};

// A valid classic slot may be promoted to an adventure without writing to the file.
[[nodiscard]] LoadResult load(const std::filesystem::path& path, bool promote_classic = false);
[[nodiscard]] SaveStatus save(const game::Game& game, const std::filesystem::path& path);

} // namespace genesis::persistence

#endif
