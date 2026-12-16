#include "genesis/game/adventure.hpp"

#include <random>
#include <stdexcept>

namespace genesis::game {
namespace {
using R = Region;
using T = Tile;
using S = ResourceSpecies;

struct Patch { int x1, y1, x2, y2; Tile tile; };
struct Grove { int x1, y1, x2, y2; ResourceSpecies first, second, third; };

constexpr Patch forest[] = {
    {0,0,39,19,T::Wall}, {1,1,38,18,T::Grass},
    {6,1,10,8,T::Water}, {7,8,9,13,T::Water}, {7,15,9,18,T::Water},
    {1,14,24,14,T::Path}, {23,10,39,10,T::Path}, {24,5,24,14,T::Path},
    {21,4,27,6,T::Flagstone}, {39,10,39,10,T::Door}
};
constexpr Grove forest_groves[] = {
    {26,7,28,7,S::Mahogany,S::Mahogany,S::Mahogany}, {29,7,35,8,S::Oak,S::Pine,S::Oak},
    {29,12,36,13,S::Oak,S::Mahogany,S::Pine}, {12,10,21,11,S::Mahogany,S::Oak,S::Pine},
    {3,11,5,13,S::Chamomile,S::Lavender,S::WildBerries},
    {12,4,16,5,S::Oak,S::Pine,S::Oak}, {17,7,20,8,S::Oak,S::Mahogany,S::Pine},
    {31,15,36,17,S::Pine,S::Oak,S::Pine}
};
constexpr Patch quarry[] = {
    {0,0,39,19,T::Wall}, {1,1,38,18,T::Scree},
    {5,1,6,7,T::Wall}, {12,7,12,18,T::Wall}, {22,1,23,12,T::Wall},
    {29,9,34,12,T::Wall}, {0,10,10,10,T::Path}, {10,5,10,10,T::Path},
    {10,5,19,5,T::Path}, {19,5,19,15,T::Path}, {19,15,38,15,T::Path},
    {35,3,35,15,T::Path}, {30,3,35,3,T::Flagstone}, {0,10,0,10,T::Door}
};
constexpr Grove quarry_deposits[] = {
    {2,2,4,4,S::IronOre,S::IronOre,S::Granite},
    {8,7,9,8,S::Limestone,S::Granite,S::Limestone}, {13,3,16,4,S::Granite,S::Limestone,S::Granite},
    {17,10,18,11,S::Granite,S::Limestone,S::Granite}, {25,13,29,13,S::Moonstone,S::Moonstone,S::Granite},
    {34,4,35,6,S::Moonstone,S::Moonstone,S::Limestone}
};
constexpr Patch lake[] = {
    {0,0,39,19,T::Wall}, {1,1,38,18,T::Grass},
    {3,5,19,17,T::Water}, {20,7,29,17,T::Water}, {27,4,37,11,T::Water},
    {16,0,16,4,T::Path}, {16,4,23,4,T::Path}, {23,4,23,13,T::Path},
    {23,13,35,13,T::Path}, {35,12,35,17,T::Path}, {35,17,39,17,T::Path},
    {16,0,16,0,T::Door}, {39,17,39,17,T::Door}
};
constexpr Grove lake_reeds[] = {
    {18,2,21,2,S::Chamomile,S::Lavender,S::WildBerries}, {24,5,25,6,S::Silverleaf,S::Silverleaf,S::Lavender},
    {30,14,33,16,S::Silverleaf,S::Lavender,S::Silverleaf}, {36,14,38,15,S::WildBerries,S::Silverleaf,S::Chamomile}
};
constexpr Patch ruins[] = {
    {0,0,39,19,T::Wall}, {1,1,38,18,T::Flagstone}, {0,17,8,17,T::Path},
    {9,2,9,18,T::Wall}, {9,5,9,5,T::Door},
    {19,1,19,17,T::Wall}, {19,14,19,14,T::Door},
    {29,4,29,18,T::Wall}, {29,10,29,10,T::Door},
    {4,7,6,13,T::Water}, {13,3,15,11,T::Water}, {22,7,25,11,T::Water},
    {32,2,36,5,T::Water}, {34,13,36,17,T::Wall},
    {0,17,0,17,T::Door}
};

constexpr Site sites[] = {
    {SiteId::Mira,R::Brackenvale,{16,8},"Mira","Settlement keeper",true},
    {SiteId::Rowan,R::Elderwood,{31,10},"Rowan","Forester",true},
    {SiteId::Tamsin,R::Stonefall,{9,10},"Tamsin","Quarry smith",true},
    {SiteId::Elin,R::Silvermere,{20,4},"Elin","Herbalist and researcher",true},
    {SiteId::ForestShrine,R::Elderwood,{23,5},"Redbough Shrine","Field clue",false},
    {SiteId::QuarrySign,R::Stonefall,{20,15},"Surveyor's post","Field clue",false},
    {SiteId::ShoreMarker,R::Silvermere,{34,13},"Silvermere cairn","Field clue",false},
    {SiteId::WestSeal,R::Ruins,{7,4},"West seal","Ancient marker",false},
    {SiteId::EastSeal,R::Ruins,{24,4},"East seal","Ancient marker",false},
    {SiteId::Relic,R::Ruins,{37,9},"Heart of Bracken","Ancient relic",false},
    {SiteId::Workshop,R::Brackenvale,{9,8},"Brackenvale Workshop","Crafting",false}
};
static_assert(sizeof(sites) / sizeof(*sites) == site_count);
constexpr Passage passages[] = {
    {R::Brackenvale,{0,10},R::Elderwood,{38,10}}, {R::Elderwood,{39,10},R::Brackenvale,{1,10}},
    {R::Brackenvale,{31,10},R::Stonefall,{1,10}}, {R::Stonefall,{0,10},R::Brackenvale,{30,10}},
    {R::Brackenvale,{16,19},R::Silvermere,{16,1}}, {R::Silvermere,{16,0},R::Brackenvale,{16,18}},
    {R::Silvermere,{39,17},R::Ruins,{1,17}}, {R::Ruins,{0,17},R::Silvermere,{38,17}}
};
} // namespace

std::string_view region_name(Region region) noexcept
{
    constexpr std::string_view names[] = {"Brackenvale","Elderwood Forest","Stonefall Quarry","Silvermere Lakeside","Forgotten Ruins"};
    return region_bit(region) ? names[static_cast<unsigned>(region)] : "Unknown region";
}

const Site* find_site(Region region, Position tile) noexcept
{
    for (const auto& site : sites) {
        if (site.region == region && site.tile == tile) return &site;
    }
    return nullptr;
}

const Site& site_definition(SiteId id) noexcept
{
    return sites[static_cast<unsigned>(id)];
}

const Passage* find_passage(Region region, Position tile) noexcept
{
    for (const auto& passage : passages) {
        if (passage.from == region && passage.exit == tile) return &passage;
    }
    return nullptr;
}

Position region_anchor(Region region) noexcept
{
    if (region == Region::Brackenvale) return World::spawn;
    for (const auto& passage : passages) {
        if (passage.to == region) return passage.arrival;
    }
    return World::spawn;
}

Adventure::Adventure(Seed seed)
{
    for (int i = 0; i < region_count; ++i) connections_.add_vertex();
    for (const auto& passage : passages) {
        if (passage.from < passage.to
            && connections_.connect(static_cast<int>(passage.from), static_cast<int>(passage.to)) != dsa::ConnectionResult::Added) {
            throw std::logic_error("Invalid regional connection");
        }
    }
    for (int i = 1; i < region_count; ++i) {
        const auto region = static_cast<Region>(i);
        worlds_[i - 1] = std::make_unique<RegionWorld>(seed, region);
        const auto& nav = navigation(region);
        WorldRoute route;
        const auto anchor = region_anchor(region);
        for (const auto& passage : passages) {
            if (passage.from == region && !nav.find_route(anchor, passage.exit, route)) {
                throw std::logic_error("Unreachable regional passage");
            }
        }
        for (const auto& site : sites) {
            if (site.region == region && !nav.find_route(anchor, site.tile, route)) {
                throw std::logic_error("Unreachable regional site");
            }
        }
        const auto& map = world(region);
        for (int y = 1; y < World::height - 1; ++y) {
            for (int x = 1; x < World::width - 1; ++x) {
                if (!map.resource_at({x, y})) continue;
                if (!nav.find_route(anchor, {x - 1, y}, route) && !nav.find_route(anchor, {x + 1, y}, route)
                    && !nav.find_route(anchor, {x, y - 1}, route) && !nav.find_route(anchor, {x, y + 1}, route)) {
                    throw std::logic_error("Unreachable regional resource");
                }
            }
        }
    }
}

void World::build_region()
{
    const auto paint = [&](const auto& patches) {
        for (const auto& area : patches) {
            for (int y = area.y1; y <= area.y2; ++y) {
                for (int x = area.x1; x <= area.x2; ++x) terrain_.set(y, x, area.tile);
            }
        }
    };
    std::mt19937 random(seed_ ^ (0x9e3779b9u * static_cast<unsigned>(region_)));
    const auto plant = [&](const auto& groves) {
        static_assert(sizeof(groves) / sizeof(Grove) * 3 <= outlying_capacity);
        for (const auto& grove : groves) {
            Position candidates[World::width * World::height];
            std::size_t count = 0;
            for (int y = grove.y1; y <= grove.y2; ++y) {
                for (int x = grove.x1; x <= grove.x2; ++x) {
                    const Position cell{x, y};
                    if (!find_site(region_, cell) && !resource_at(cell) && can_enter(cell)) candidates[count++] = cell;
                }
            }
            if (count < 3) throw std::logic_error("Regional resource clearing is too small");
            for (const auto species : {grove.first, grove.second, grove.third}) {
                const std::size_t index = random() % count;
                const Position cell = candidates[index];
                candidates[index] = candidates[--count];
                resources_.set(cell.y, cell.x, {species});
            }
        }
    };
    switch (region_) {
    case R::Elderwood: paint(forest); plant(forest_groves); break;
    case R::Stonefall: paint(quarry); plant(quarry_deposits); break;
    case R::Silvermere: paint(lake); plant(lake_reeds); break;
    case R::Ruins: paint(ruins); break;
    default: throw std::logic_error("Invalid world region");
    }
}

} // namespace genesis::game
