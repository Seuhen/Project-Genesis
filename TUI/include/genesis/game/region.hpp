#ifndef GENESIS_GAME_REGION_HPP
#define GENESIS_GAME_REGION_HPP

#include <cstdint>
#include <string_view>

namespace genesis::game {

enum class Region : std::uint8_t { Brackenvale, Elderwood, Stonefall, Silvermere, Ruins, Count };
inline constexpr int region_count = static_cast<int>(Region::Count);
inline constexpr unsigned region_bit(Region region) noexcept
{
    return static_cast<int>(region) < region_count ? 1u << static_cast<unsigned>(region) : 0u;
}
std::string_view region_name(Region region) noexcept;

} // namespace genesis::game

#endif
