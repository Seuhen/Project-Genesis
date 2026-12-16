#include "genesis/game/world.hpp"

#include "genesis/dsa/circular_queue.hpp"

#include <random>
#include <stdexcept>

namespace genesis::game {
namespace {

struct Region {
    Position top_left;
    Position bottom_right;

    bool contains(Position position) const noexcept
    {
        return position.x >= top_left.x && position.x <= bottom_right.x
            && position.y >= top_left.y && position.y <= bottom_right.y;
    }
};

struct Planting {
    Position position;
    ResourceSpecies species;
};

constexpr Region woods[] = {
    {{1, 2}, {2, 6}}, {{0, 3}, {3, 4}}, {{1, 15}, {3, 18}},
    {{32, 2}, {37, 5}}, {{34, 6}, {36, 7}},
};
constexpr Region southeast_bank{{31, 8}, {39, 19}};
constexpr Planting starter_nodes[] = {
    {{15, 9}, ResourceSpecies::Chamomile},
    {{17, 9}, ResourceSpecies::WildBerries},
    {{17, 11}, ResourceSpecies::Lavender},
    {World::tutorial_pine, ResourceSpecies::Pine},
    {World::tutorial_granite, ResourceSpecies::Granite},
};
static_assert(sizeof(starter_nodes) / sizeof(*starter_nodes) == World::garden_count + World::workshop_count);
constexpr Position offsets[] = {{0, -1}, {-1, 0}, {0, 1}, {1, 0}};
constexpr int layout_attempts = 16;
constexpr std::size_t cell_count = World::width * World::height;

bool in_woods(Position position) noexcept
{
    for (const auto& region : woods) {
        if (region.contains(position)) {
            return true;
        }
    }
    return false;
}

} // namespace

void World::place_resources()
{
    std::mt19937 random(seed_);
    constexpr ResourceSpecies trees[] = {ResourceSpecies::Oak, ResourceSpecies::Pine, ResourceSpecies::Mahogany};
    constexpr ResourceSpecies rocks[] = {ResourceSpecies::Granite, ResourceSpecies::Limestone};
    constexpr ResourceSpecies forage[] = {ResourceSpecies::WildBerries, ResourceSpecies::Chamomile, ResourceSpecies::Lavender};
    const auto can_place = [this](Position position) {
        const auto* tile = tile_at(position);
        return tile && *tile == Tile::Grass && !resource_at(position)
            && (position.x != spawn.x || position.y != spawn.y);
    };

    for (int attempt = 0; attempt < layout_attempts; ++attempt) {
        resources_.fill({});
        // A small fixed garden introduces interaction before the player reaches the woods.
        for (const Planting& planting : starter_nodes) {
            const auto position = planting.position;
            if (!can_place(position)) {
                throw std::logic_error("The starter garden must use unoccupied grass");
            }
            resources_.set(position.y, position.x, {planting.species});
        }

        Position forest_sites[cell_count];
        Position bank_sites[cell_count];
        std::size_t forest_size = 0;
        std::size_t bank_size = 0;
        const auto forest_row_parity = static_cast<int>(random() % 2);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const Position position{x, y};
                if (!can_place(position)) {
                    continue;
                }
                if (in_woods(position)) {
                    // Leave open rows through the woods for places to stand and gather.
                    if (y % 2 == forest_row_parity) {
                        forest_sites[forest_size++] = position;
                    }
                } else if (southeast_bank.contains(position)) {
                    bank_sites[bank_size++] = position;
                }
            }
        }
        if (forest_size < forest_count || bank_size < rock_count + forage_count) {
            continue;
        }

        // Draw without replacement by filling a chosen entry with the last candidate.
        const auto place = [&](Position* sites, std::size_t& size, ResourceSpecies species) {
            const std::size_t index = random() % size;
            const Position position = sites[index];
            sites[index] = sites[--size];
            resources_.set(position.y, position.x, {species});
        };
        static_assert(forest_count >= 3 && rock_count >= 2 && forage_count >= 3);
        for (std::size_t index = 0; index < forest_count; ++index) {
            place(forest_sites, forest_size, trees[index % 3]);
        }
        for (std::size_t index = 0; index < rock_count; ++index) {
            place(bank_sites, bank_size, rocks[index % 2]);
        }
        for (std::size_t index = 0; index < forage_count; ++index) {
            place(bank_sites, bank_size, forage[index % 3]);
        }
        if (resources_are_accessible()) {
            return;
        }
    }
    throw std::runtime_error("Could not place accessible resources within the generation attempt limit");
}

bool World::resources_are_accessible() const
{
    dsa::Array2D<bool, height, width> reached;
    dsa::CircularQueue<Position, cell_count> frontier;
    if (!can_enter(spawn) || !frontier.enqueue(spawn)) {
        return false;
    }
    reached.set(spawn.y, spawn.x, true);

    Position current;
    while (frontier.dequeue(current)) {
        for (const Position offset : offsets) {
            const Position next{current.x + offset.x, current.y + offset.y};
            bool* seen = reached.get(next.y, next.x);
            if (!seen || *seen || !can_enter(next)) {
                continue;
            }
            if (!frontier.enqueue(next)) {
                return false;
            }
            *seen = true;
        }
    }

    constexpr Position gates[] = {west_gate, east_gate, north_gate, south_gate};
    for (const Position gate : gates) {
        const bool* seen = reached.get(gate.y, gate.x);
        if (!seen || !*seen) {
            return false;
        }
    }
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (!resource_at({x, y})) {
                continue;
            }
            bool has_interaction_tile = false;
            for (const Position offset : offsets) {
                const bool* neighbor = reached.get(y + offset.y, x + offset.x);
                if (neighbor && *neighbor) {
                    has_interaction_tile = true;
                    break;
                }
            }
            if (!has_interaction_tile) {
                return false;
            }
        }
    }
    return true;
}

} // namespace genesis::game
