// World: tile grid + object grid (2D arrays), landmark graph, BFS pathfinding.
#pragma once
#include <string>
#include "../ds/grid.hpp"
#include "../ds/graph.hpp"
#include "../ds/dynarray.hpp"
#include "common.hpp"
#include "items.hpp"

namespace gen {

enum class Tile : uint8_t { Grass, Path, Water, Sand, Cobble, StoneGround, Jungle, Floor, Wall, Roof, Door };
enum class Obj : uint8_t { None, Oak, Pine, Mahogany, Granite, Limestone, Berry, Chamomile, Lavender, Workbench, Stall, Well, Chest, Inn, Stove, Plot };

struct ObjCell {
    Obj type = Obj::None;
    int8_t hp = 0;
    bool depleted = false;
    uint8_t variant = 0;
};

// Garden plot state is packed into the object cell: variant = crop (0 empty, 1 turnip, 2 carrot, 3 wheat), hp bits 0-1 = growth stage (3 = ripe), bit 2 = watered.
inline int plotStage(const ObjCell& c) { return c.hp & 3; }
inline bool plotWet(const ObjCell& c) { return (c.hp & 4) != 0; }

struct NodeInfo {
    const char* name;
    const char* verb;
    int skill;          // Skill enum, -1 for none
    int hardness;       // minimum tool power
    int maxHp;
    int item;           // yielded item
    int staminaCost;
    float regenSec;
    int regenClass;     // 0 herb/bush, 1 tree, 2 rock
    int baseYield, yieldVar;
    bool solid;
};
const NodeInfo* nodeInfo(Obj o);

enum Landmarks { LM_SQUARE = 0, LM_MARKET, LM_WORKSHOP, LM_INN, LM_PINE, LM_OAK, LM_BERRY, LM_QUARRY, LM_MEADOW, LM_LAKE,
                 LM_CLIFFS, LM_MAHOGANY, LM_RUINS, LM_COUNT };
struct Landmark { std::string name; int x, y, radius; };

constexpr int kWorldW = 100;
constexpr int kWorldH = 80;

class World {
public:
    World();
    void generate(uint32_t seed);
    uint32_t seed() const { return seed_; }
    int w() const { return kWorldW; }
    int h() const { return kWorldH; }
    Tile tile(int x, int y) const { return tiles_.in(x, y) ? tiles_.at(x, y) : Tile::Water; }
    ObjCell& obj(int x, int y) { return objs_.at(x, y); }
    const ObjCell& obj(int x, int y) const { return objs_.at(x, y); }
    bool inBounds(int x, int y) const { return tiles_.in(x, y); }
    bool solid(int x, int y) const;
    bool boxFree(float cx, float cy, float half) const;
    // BFS over the tile grid. If goalAdjacent is true the path ends on a free tile next to the goal.
    bool findPath(int sx, int sy, int gx, int gy, ds::DynArray<int>& out, bool goalAdjacent) const;
    int nearestLandmark(float x, float y) const;
    bool resourceCount(Obj o) const;   // unused helper kept for tests
    int countObjects(Obj o) const;

    ds::DynArray<Landmark> landmarks;
    ds::Graph graph;                   // landmark connectivity graph (nodes = landmarks)
    ds::Grid2D<uint8_t> zoneMap;       // not persisted; unused spare layer for tools
private:
    void stampHouse(int x0, int y0, int doorX);
    void carveRoad(int ax, int ay, int bx, int by, int id);
    float zone(int lm, int x, int y) const;
    void populate();
    void ensureReachable();
    uint32_t seed_ = 0;
    ds::Grid2D<Tile> tiles_;
    ds::Grid2D<ObjCell> objs_;
};

inline int packTile(int x, int y) { return y * kWorldW + x; }

}
