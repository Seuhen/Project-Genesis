#ifndef GENESIS_GAME_WORLD_HPP
#define GENESIS_GAME_WORLD_HPP

#include "genesis/dsa/array_2d.hpp"
#include "genesis/game/resources.hpp"
#include "genesis/game/region.hpp"

#include <cstddef>

namespace genesis::game {

enum class Tile { Grass, Path, Wall, Water, Building, Door, Scree, Flagstone };

struct Position {
    int x = 0; // Column, increasing east.
    int y = 0; // Row, increasing south.
};

inline constexpr bool operator==(Position first, Position second) noexcept
{
    return first.x == second.x && first.y == second.y;
}

enum class Direction { North, West, South, East };

class World {
public:
    static constexpr int width = 40;
    static constexpr int height = 20;
    static constexpr Position spawn{16, 10};
    static constexpr Position west_gate{4, 10};
    static constexpr Position east_gate{28, 10};
    static constexpr Position north_gate{16, 3};
    static constexpr Position south_gate{16, 16};
    static constexpr std::size_t forest_count = 24;
    static constexpr std::size_t rock_count = 6;
    static constexpr std::size_t forage_count = 6;
    static constexpr std::size_t garden_count = 3;
    static constexpr Position tutorial_pine{18, 9};
    static constexpr Position tutorial_granite{18, 11};
    static constexpr std::size_t workshop_count = 2;
    static constexpr std::size_t resource_capacity =
        forest_count + rock_count + forage_count + garden_count + workshop_count;
    static constexpr std::size_t outlying_capacity = 24;
    static constexpr std::size_t adventure_resource_capacity = resource_capacity + (region_count - 1) * outlying_capacity;

    explicit World(Seed seed = 0, Region region = Region::Brackenvale);

    // Borrows a terrain cell from this world, or returns nullptr outside the map.
    const Tile* tile_at(Position position) const noexcept;
    // Borrows a placed resource from this world, or returns nullptr for an empty or invalid cell.
    const ResourceNode* resource_at(Position position) const noexcept;
    bool can_enter(Position position) const noexcept;
    Seed seed() const noexcept;
    Region region() const noexcept { return region_; }

private:
    friend class Game;

    void place_resources();
    void build_region();
    bool resources_are_accessible() const;
    ResourceNode* resource_slot(Position position) noexcept;

    Seed seed_;
    Region region_;
    dsa::Array2D<Tile, height, width> terrain_;
    dsa::Array2D<ResourceNode, height, width> resources_;
};

} // namespace genesis::game

#endif
