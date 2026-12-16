#ifndef GENESIS_GAME_ADVENTURE_HPP
#define GENESIS_GAME_ADVENTURE_HPP

#include "genesis/dsa/undirected_graph.hpp"
#include "genesis/game/navigation.hpp"

#include <memory>

namespace genesis::game {

enum class Mode { Classic, Adventure };
enum class Chapter { Newcomer, BeyondWalls, Discovery, Echoes, Complete };
enum class SiteId { Mira, Rowan, Tamsin, Elin, ForestShrine, QuarrySign, ShoreMarker, WestSeal, EastSeal, Relic, Workshop, Count };
inline constexpr unsigned site_count = static_cast<unsigned>(SiteId::Count);
inline constexpr unsigned site_bit(SiteId id) noexcept { return 1u << static_cast<unsigned>(id); }

struct Site {
    SiteId id;
    Region region;
    Position tile;
    std::string_view name;
    std::string_view role;
    bool person;
};

struct Passage {
    Region from;
    Position exit;
    Region to;
    Position arrival; // A walkable tile one step inward from the reciprocal exit.
};

const Site* find_site(Region region, Position tile) noexcept;
const Site& site_definition(SiteId id) noexcept; // Requires a valid catalogue ID.
const Passage* find_passage(Region region, Position tile) noexcept;
std::string_view chapter_name(Chapter chapter) noexcept;
Position region_anchor(Region region) noexcept;

struct AdventureProgress {
    Region region = Region::Brackenvale;
    unsigned discovered = region_bit(Region::Brackenvale);
    unsigned inspected = 0;
    Chapter chapter = Chapter::Newcomer;
    bool mined_moonstone = false;
};

struct Interaction {
    std::string_view title;
    std::string_view text;
    bool chapter_completed = false;
};

struct QuestObjective {
    std::string_view text;
    int done = 0;
    int total = 1;
};

// Owns four outlying worlds and their immutable-while-playing topology snapshots.
// Brackenvale remains in Game, shared with the classic frontends.
class Adventure {
public:
    using RegionGraph = dsa::UndirectedGraph<region_count, region_count - 1>;
    explicit Adventure(Seed seed);

    World& world(Region region) noexcept { return worlds_[static_cast<int>(region) - 1]->world; }
    const World& world(Region region) const noexcept { return worlds_[static_cast<int>(region) - 1]->world; }
    const WorldNavigation& navigation(Region region) const noexcept
    {
        return worlds_[static_cast<int>(region) - 1]->navigation;
    }
    const RegionGraph& connections() const noexcept { return connections_; }

    AdventureProgress progress;

private:
    struct RegionWorld {
        RegionWorld(Seed seed, Region region) : world(seed, region), navigation(world) {}
        World world;
        WorldNavigation navigation;
    };
    std::unique_ptr<RegionWorld> worlds_[region_count - 1];
    RegionGraph connections_;
};

} // namespace genesis::game

#endif
