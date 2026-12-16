#include "genesis/game/world.hpp"

#include <stdexcept>

namespace genesis::game {
namespace {

struct TerrainPatch {
    int left;
    int top;
    int right;
    int bottom;
    Tile tile;
};

// Coordinates are inclusive. Later patches carve paths and entrances into earlier ones.
constexpr TerrainPatch settlement[] = {
    {4, 3, 28, 16, Tile::Wall},
    {5, 4, 27, 15, Tile::Grass},

    // The woods are ground with a separate resource layer. The pond is terrain.
    {32, 12, 37, 16, Tile::Water},
    {34, 11, 36, 17, Tile::Water},

    // The crossing at the center of town meets the four wall gates.
    {0, 10, 31, 10, Tile::Path},
    {16, 0, 16, 19, Tile::Path},
    {World::west_gate.x, World::west_gate.y, World::west_gate.x, World::west_gate.y, Tile::Door},
    {World::east_gate.x, World::east_gate.y, World::east_gate.x, World::east_gate.y, Tile::Door},
    {World::north_gate.x, World::north_gate.y, World::north_gate.x, World::north_gate.y, Tile::Door},
    {World::south_gate.x, World::south_gate.y, World::south_gate.x, World::south_gate.y, Tile::Door},

    // Four buildings face the east-west road via short paths.
    {7, 5, 12, 8, Tile::Building},
    {20, 5, 25, 8, Tile::Building},
    {7, 12, 12, 14, Tile::Building},
    {20, 12, 25, 14, Tile::Building},
    {9, 9, 9, 9, Tile::Path},
    {22, 9, 22, 9, Tile::Path},
    {9, 11, 9, 11, Tile::Path},
    {22, 11, 22, 11, Tile::Path},
    {9, 8, 9, 8, Tile::Door},
    {22, 8, 22, 8, Tile::Door},
    {9, 12, 9, 12, Tile::Door},
    {22, 12, 22, 12, Tile::Door},
};

} // namespace

World::World(Seed seed, Region region) : seed_(seed), region_(region)
{
    if (region != Region::Brackenvale) {
        build_region();
        return;
    }
    terrain_.fill(Tile::Grass);
    for (const TerrainPatch& patch : settlement) {
        for (int y = patch.top; y <= patch.bottom; ++y) {
            for (int x = patch.left; x <= patch.right; ++x) {
                if (!terrain_.set(y, x, patch.tile)) {
                    throw std::logic_error("Settlement tile is outside the map");
                }
            }
        }
    }
    place_resources();
}

const Tile* World::tile_at(Position position) const noexcept
{
    return terrain_.get(position.y, position.x);
}

const ResourceNode* World::resource_at(Position position) const noexcept
{
    const auto* node = resources_.get(position.y, position.x);
    return node && node->species != ResourceSpecies::None ? node : nullptr;
}

ResourceNode* World::resource_slot(Position position) noexcept
{
    return resources_.get(position.y, position.x);
}

bool World::can_enter(Position position) const noexcept
{
    const Tile* tile = tile_at(position);
    if (!tile || (*tile != Tile::Grass && *tile != Tile::Path && *tile != Tile::Door
                  && *tile != Tile::Scree && *tile != Tile::Flagstone)) {
        return false;
    }

    const auto* node = resource_at(position);
    if (!node) {
        return true;
    }
    // Walkability does not depend on availability or the resource's display symbol.
    const auto category = resource_definition(node->species)->category;
    return category != ResourceCategory::Tree && category != ResourceCategory::Rock;
}

Seed World::seed() const noexcept
{
    return seed_;
}

} // namespace genesis::game
