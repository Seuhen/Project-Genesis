#ifndef GENESIS_LAUNCH_SEED_HPP
#define GENESIS_LAUNCH_SEED_HPP

#include "genesis/game/resources.hpp"

#include <charconv>
#include <chrono>
#include <string_view>

namespace genesis {

inline bool parse_seed(std::string_view value, game::Seed& seed)
{
    if (value.empty()) {
        return false;
    }
    const auto end = value.data() + value.size();
    const auto parsed = std::from_chars(value.data(), end, seed);
    return parsed.ec == std::errc{} && parsed.ptr == end;
}

inline game::Seed clock_seed()
{
    const auto ticks = std::chrono::system_clock::now().time_since_epoch().count();
    return static_cast<game::Seed>(ticks);
}

} // namespace genesis

#endif
