#include "world.hpp"
#include "../ds/queue.hpp"

namespace gen {

static const NodeInfo kNodes[] = {
    {"", "", -1, 0, 0, 0, 0, 0, 0, 0, 0, false},                                                     // None
    {"Oak Tree", "Chop", SK_WOODCUTTING, 1, 6, I_OAK, 2, 80, 1, 2, 1, true},
    {"Pine Tree", "Chop", SK_WOODCUTTING, 1, 6, I_PINE, 2, 80, 1, 2, 1, true},
    {"Mahogany Tree", "Chop", SK_WOODCUTTING, 2, 11, I_MAHOGANY, 3, 110, 1, 2, 1, true},
    {"Granite Boulder", "Mine", SK_MINING, 1, 8, I_GRANITE, 2, 110, 2, 2, 1, true},
    {"Limestone Deposit", "Mine", SK_MINING, 2, 10, I_LIMESTONE, 3, 120, 2, 2, 1, true},
    {"Berry Bush", "Pick", SK_HERBALISM, 1, 2, I_BERRIES, 1, 50, 0, 2, 2, true},
    {"Chamomile", "Pick", SK_HERBALISM, 1, 1, I_CHAMOMILE, 1, 45, 0, 1, 1, false},
    {"Lavender", "Pick", SK_HERBALISM, 1, 1, I_LAVENDER, 1, 45, 0, 1, 1, false},
    {"Workbench", "Craft", -1, 0, 0, 0, 0, 0, 0, 0, 0, true},
    {"Market Stall", "Trade", -1, 0, 0, 0, 0, 0, 0, 0, 0, true},
    {"Village Well", "Look", -1, 0, 0, 0, 0, 0, 0, 0, 0, true},
    {"Old Chest", "Open", -1, 0, 0, 0, 0, 0, 0, 0, 0, true},
    {"Inn Door", "Rest", -1, 0, 0, 0, 0, 0, 0, 0, 0, false},
    {"Cooking Stove", "Cook", -1, 0, 0, 0, 0, 0, 0, 0, 0, true},
    {"Garden Plot", "Tend", -1, 0, 0, 0, 0, 0, 0, 0, 0, false},
};
const NodeInfo* nodeInfo(Obj o) { return &kNodes[(int)o]; }

struct ZoneDef { const char* name; int x, y, r; };
static const ZoneDef kZones[LM_COUNT] = {
    {"Village Square", 50, 41, 0}, {"Market Stall", 55, 41, 0}, {"Workshop", 46, 40, 0}, {"The Inn", 58, 37, 0},
    {"Pine Forest", 22, 27, 15}, {"Oak Wood", 52, 15, 11}, {"Berry Glade", 31, 44, 7}, {"Granite Quarry", 80, 36, 10},
    {"Herb Meadow", 46, 60, 11}, {"Lake Shore", 29, 57, 0}, {"Limestone Cliffs", 60, 70, 9}, {"Mahogany Grove", 88, 70, 10},
    {"Old Ruins", 88, 12, 8},
};

World::World() { tiles_.resize(kWorldW, kWorldH, Tile::Grass); objs_.resize(kWorldW, kWorldH, ObjCell()); }

bool World::solid(int x, int y) const {
    if (!tiles_.in(x, y)) return true;
    Tile t = tiles_.at(x, y);
    if (t == Tile::Water || t == Tile::Wall || t == Tile::Roof) return true;
    const ObjCell& o = objs_.at(x, y);
    if (o.type != Obj::None && nodeInfo(o.type)->solid) {
        if (o.depleted && o.type != Obj::Chest && o.type != Obj::Berry && nodeInfo(o.type)->skill >= 0) return false;
        if (o.depleted && o.type == Obj::Berry) return false;
        return true;
    }
    return false;
}
bool World::boxFree(float cx, float cy, float half) const {
    int x0 = (int)std::floor(cx - half), x1 = (int)std::floor(cx + half);
    int y0 = (int)std::floor(cy - half), y1 = (int)std::floor(cy + half);
    for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) if (solid(x, y)) return false;
    return true;
}
int World::nearestLandmark(float x, float y) const {
    int best = 0; float bd = 1e9f;
    for (int i = 0; i < landmarks.size(); ++i) {
        float dx = landmarks[i].x - x, dy = landmarks[i].y - y, d = dx * dx + dy * dy;
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}
int World::countObjects(Obj o) const {
    int c = 0;
    for (int y = 0; y < kWorldH; ++y) for (int x = 0; x < kWorldW; ++x) if (objs_.at(x, y).type == o) ++c;
    return c;
}
bool World::resourceCount(Obj o) const { return countObjects(o) > 0; }

bool World::findPath(int sx, int sy, int gx, int gy, ds::DynArray<int>& out, bool goalAdjacent) const {
    out.clear();
    if (!tiles_.in(sx, sy) || !tiles_.in(gx, gy)) return false;
    ds::Grid2D<int> parent(kWorldW, kWorldH, -2);
    ds::Queue<int> q;
    q.enqueue(packTile(sx, sy)); parent.at(sx, sy) = -1;
    int found = -1;
    static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
    while (!q.empty()) {
        int cur = 0; q.dequeue(cur);
        int cx = cur % kWorldW, cy = cur / kWorldW;
        if (goalAdjacent) {
            int md = std::abs(cx - gx) + std::abs(cy - gy);
            if (md == 1 || (cx == gx && cy == gy)) { found = cur; break; }
        } else if (cx == gx && cy == gy) { found = cur; break; }
        for (int k = 0; k < 4; ++k) {
            int nx = cx + dx[k], ny = cy + dy[k];
            if (!tiles_.in(nx, ny) || parent.at(nx, ny) != -2) continue;
            if (solid(nx, ny) && !(nx == gx && ny == gy && !goalAdjacent)) continue;
            if (solid(nx, ny)) continue;
            parent.at(nx, ny) = cur; q.enqueue(packTile(nx, ny));
        }
    }
    if (found < 0) return false;
    ds::DynArray<int> rev;
    for (int v = found; v != -1; v = parent.at(v % kWorldW, v / kWorldW)) rev.push_back(v);
    for (int i = rev.size() - 1; i >= 0; --i) out.push_back(rev[i]);
    return true;
}

// ---------------- generation ----------------
float World::zone(int lm, int x, int y) const {
    const ZoneDef& z = kZones[lm];
    if (z.r <= 0) return -1;
    float n = fbm(x * 0.13f, y * 0.13f, seed_ + 97U * (lm + 1));
    float d = std::sqrt((float)((x - z.x) * (x - z.x) + (y - z.y) * (y - z.y)));
    return 1.0f - d / (z.r * (0.75f + 0.55f * n));
}

void World::stampHouse(int x0, int y0, int doorX) {
    for (int dy = 0; dy < 4; ++dy)
        for (int dx = 0; dx < 5; ++dx) {
            int x = x0 + dx, y = y0 + dy;
            Tile t = dy < 2 ? Tile::Roof : Tile::Wall;
            if (dy == 3 && x == doorX) t = Tile::Door;
            tiles_.at(x, y) = t;
            objs_.at(x, y) = ObjCell();
        }
}

void World::carveRoad(int ax, int ay, int bx, int by, int id) {
    float len = std::sqrt((float)((bx - ax) * (bx - ax) + (by - ay) * (by - ay)));
    int steps = (int)(len * 2) + 1;
    float px = -(float)(by - ay) / len, py = (float)(bx - ax) / len;
    for (int i = 0; i <= steps; ++i) {
        float t = (float)i / steps;
        float off = (fbm(t * 5.0f, (float)id * 13.7f, seed_ + 5U) - 0.5f) * 9.0f * std::sin(3.14159f * t);
        int x = (int)std::lround(ax + (bx - ax) * t + px * off), y = (int)std::lround(ay + (by - ay) * t + py * off);
        for (int oy = 0; oy < 2; ++oy) for (int ox = 0; ox < 2; ++ox) {
            int tx = x + ox, ty = y + oy;
            if (!tiles_.in(tx, ty)) continue;
            Tile cur = tiles_.at(tx, ty);
            if (cur == Tile::Wall || cur == Tile::Roof || cur == Tile::Door || cur == Tile::Cobble) continue;
            tiles_.at(tx, ty) = Tile::Path; objs_.at(tx, ty) = ObjCell();
        }
    }
}

static void placeObj(ds::Grid2D<ObjCell>& g, int x, int y, Obj o, uint32_t h) {
    ObjCell c; c.type = o; c.hp = (int8_t)nodeInfo(o)->maxHp; c.depleted = false; c.variant = (uint8_t)(h & 3);
    g.at(x, y) = c;
}

void World::populate() {
    for (int y = 1; y < kWorldH - 1; ++y)
        for (int x = 1; x < kWorldW - 1; ++x) {
            Tile t = tiles_.at(x, y);
            if (t != Tile::Grass && t != Tile::StoneGround && t != Tile::Jungle) continue;
            if (x >= 36 && x <= 64 && y >= 30 && y <= 50) continue;               // village clearing
            bool nearAnchor = false;
            for (int i = 0; i < LM_COUNT; ++i) if (std::abs(x - kZones[i].x) <= 2 && std::abs(y - kZones[i].y) <= 2) nearAnchor = true;
            if (nearAnchor) continue;
            uint32_t h = hash2(x, y, seed_ + 11U);
            float r = rand01(h);
            float r2 = rand01(hash32(h));
            float patch = fbm(x * 0.35f, y * 0.35f, seed_ + 3U);
            Obj place = Obj::None;
            float sPine = zone(LM_PINE, x, y), sOak = zone(LM_OAK, x, y), sBerry = zone(LM_BERRY, x, y), sQuar = zone(LM_QUARRY, x, y);
            float sMead = zone(LM_MEADOW, x, y), sCliff = zone(LM_CLIFFS, x, y), sMah = zone(LM_MAHOGANY, x, y), sRuin = zone(LM_RUINS, x, y);
            if (sPine > 0) { if (r < 0.10f + 0.28f * sPine) place = r2 < 0.9f ? Obj::Pine : Obj::Oak; else if (r > 0.992f) place = Obj::Granite; }
            else if (sOak > 0) { if (r < 0.10f + 0.26f * sOak) place = r2 < 0.92f ? Obj::Oak : Obj::Pine; else if (r > 0.99f) place = Obj::Berry; }
            else if (sBerry > 0) { if (r < 0.05f + 0.15f * sBerry) place = Obj::Berry; else if (r > 0.95f) place = Obj::Oak; }
            else if (sQuar > 0) { if (r < 0.07f + 0.17f * sQuar) place = r2 < 0.86f ? Obj::Granite : Obj::Limestone; }
            else if (sMead > 0) { if (r < 0.06f + 0.10f * sMead) place = patch > 0.5f ? Obj::Chamomile : Obj::Lavender; else if (r > 0.985f) place = Obj::Oak; }
            else if (sCliff > 0) { if (r < 0.12f + 0.20f * sCliff) place = r2 < 0.93f ? Obj::Limestone : Obj::Granite; }
            else if (sMah > 0) { if (r < 0.10f + 0.24f * sMah) place = r2 < 0.93f ? Obj::Mahogany : Obj::Granite; }
            else if (sRuin > 0) { if (r < 0.05f) place = r2 < 0.6f ? Obj::Pine : Obj::Granite; }
            else {   // wilderness scatter so nothing feels empty
                if (r < 0.020f) place = Obj::Oak;
                else if (r < 0.032f && x < 45) place = Obj::Pine;
                else if (r < 0.037f) place = Obj::Granite;
                else if (r < 0.041f) place = patch > 0.5f ? Obj::Chamomile : Obj::Lavender;
                else if (r < 0.043f) place = Obj::Berry;
            }
            if (place != Obj::None) placeObj(objs_, x, y, place, h >> 8);
        }
}

void World::ensureReachable() {
    ds::Grid2D<uint8_t> seen(kWorldW, kWorldH, 0);
    ds::Queue<int> q;
    q.enqueue(packTile(kZones[LM_SQUARE].x, kZones[LM_SQUARE].y)); seen.at(kZones[LM_SQUARE].x, kZones[LM_SQUARE].y) = 1;
    static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
    while (!q.empty()) {
        int c = 0; q.dequeue(c); int cx = c % kWorldW, cy = c / kWorldW;
        for (int k = 0; k < 4; ++k) {
            int nx = cx + dx[k], ny = cy + dy[k];
            if (!tiles_.in(nx, ny) || seen.at(nx, ny) || solid(nx, ny)) continue;
            seen.at(nx, ny) = 1; q.enqueue(packTile(nx, ny));
        }
    }
    for (int i = 1; i < LM_COUNT; ++i) {
        if (seen.at(kZones[i].x, kZones[i].y)) continue;
        // Fallback: bulldoze a straight corridor from the unreachable anchor to the square.
        int x = kZones[i].x, y = kZones[i].y, tx = kZones[LM_SQUARE].x, ty = kZones[LM_SQUARE].y;
        while (x != tx || y != ty) {
            if (tiles_.at(x, y) == Tile::Water) tiles_.at(x, y) = Tile::Path;
            objs_.at(x, y) = ObjCell();
            if (x != tx) x += tx > x ? 1 : -1; else y += ty > y ? 1 : -1;
        }
    }
}

void World::generate(uint32_t seed) {
    seed_ = seed;
    tiles_.fill(Tile::Grass);
    objs_.fill(ObjCell());
    landmarks.clear(); graph.reset();
    for (int i = 0; i < LM_COUNT; ++i) { landmarks.push_back(Landmark{kZones[i].name, kZones[i].x, kZones[i].y, i < 4 ? 4 : kZones[i].r}); graph.addNode(); }
    static const int edges[][2] = {{LM_SQUARE, LM_MARKET}, {LM_SQUARE, LM_WORKSHOP}, {LM_SQUARE, LM_INN}, {LM_SQUARE, LM_BERRY}, {LM_SQUARE, LM_OAK},
        {LM_SQUARE, LM_MEADOW}, {LM_SQUARE, LM_QUARRY}, {LM_BERRY, LM_PINE}, {LM_PINE, LM_OAK}, {LM_MEADOW, LM_LAKE}, {LM_MEADOW, LM_CLIFFS},
        {LM_QUARRY, LM_RUINS}, {LM_CLIFFS, LM_MAHOGANY}, {LM_QUARRY, LM_MAHOGANY}, {LM_OAK, LM_RUINS}};
    const int ne = (int)(sizeof(edges) / sizeof(edges[0]));
    for (int i = 0; i < ne; ++i) graph.addEdge(edges[i][0], edges[i][1]);

    // Ground and water
    for (int y = 0; y < kWorldH; ++y)
        for (int x = 0; x < kWorldW; ++x) {
            if (zone(LM_QUARRY, x, y) > 0.05f || zone(LM_RUINS, x, y) > 0.1f) tiles_.at(x, y) = Tile::StoneGround;
            if (zone(LM_MAHOGANY, x, y) > 0.0f) tiles_.at(x, y) = Tile::Jungle;
            float lake = 1.0f - std::sqrt((float)((x - 17) * (x - 17) + (y - 63) * (y - 63))) / (11.0f * (0.75f + 0.6f * fbm(x * 0.12f, y * 0.12f, seed_ + 501U)));
            if (lake > 0.0f) tiles_.at(x, y) = Tile::Water;
            else if (lake > -0.14f) tiles_.at(x, y) = Tile::Sand;
        }
    for (int i = 0; i < LM_COUNT; ++i)   // keep every anchor on dry land
        for (int dy = -2; dy <= 2; ++dy) for (int dx = -2; dx <= 2; ++dx) {
            int x = kZones[i].x + dx, y = kZones[i].y + dy;
            if (tiles_.in(x, y) && tiles_.at(x, y) == Tile::Water) tiles_.at(x, y) = Tile::Sand;
        }

    // Village (handcrafted)
    for (int y = 32; y <= 49; ++y) for (int x = 38; x <= 62; ++x) { tiles_.at(x, y) = Tile::Grass; }
    for (int y = 39; y <= 43; ++y) for (int x = 46; x <= 54; ++x) tiles_.at(x, y) = Tile::Cobble;
    for (int y = 32; y <= 49; ++y) { tiles_.at(50, y) = Tile::Path; tiles_.at(51, y) = Tile::Path; }
    for (int x = 38; x <= 62; ++x) { tiles_.at(x, 41) = tiles_.at(x, 41) == Tile::Cobble ? Tile::Cobble : Tile::Path; tiles_.at(x, 42) = tiles_.at(x, 42) == Tile::Cobble ? Tile::Cobble : Tile::Path; }
    stampHouse(40, 33, 42); stampHouse(56, 33, 58); stampHouse(40, 44, 42); stampHouse(56, 44, 58);
    for (int x = 41; x <= 43; ++x) for (int y = 37; y <= 38; ++y) if (tiles_.at(x, y) == Tile::Grass) tiles_.at(x, y) = Tile::Path;
    for (int y = 37; y <= 38; ++y) { tiles_.at(58, y) = Tile::Path; tiles_.at(57, y) = Tile::Path; tiles_.at(59, y) = Tile::Path; }
    for (int y = 48; y <= 49; ++y) { tiles_.at(42, y) = Tile::Path; tiles_.at(58, y) = Tile::Path; }

    for (int i = 0; i < ne; ++i) carveRoad(kZones[edges[i][0]].x, kZones[edges[i][0]].y, kZones[edges[i][1]].x, kZones[edges[i][1]].y, i + 1);

    placeObj(objs_, 45, 39, Obj::Workbench, 0);
    placeObj(objs_, 56, 39, Obj::Stall, 0);
    placeObj(objs_, 50, 37, Obj::Well, 0);
    placeObj(objs_, 58, 36, Obj::Inn, 0);
    placeObj(objs_, 53, 38, Obj::Stove, 0);
    for (int py = 46; py <= 48; ++py) for (int px = 46; px <= 49; ++px) placeObj(objs_, px, py, Obj::Plot, 0);   // village garden
    objs_.at(58, 36).hp = 0;
    // Ruins: broken wall and a chest
    for (int i = 0; i < 6; ++i) { int x = 84 + i, y = 9; if (tiles_.in(x, y) && hash2(x, y, seed_) % 3 != 0) tiles_.at(x, y) = Tile::Wall; }
    for (int i = 0; i < 4; ++i) { int x = 91, y = 9 + i; if (tiles_.in(x, y) && hash2(x, y, seed_) % 3 != 0) tiles_.at(x, y) = Tile::Wall; }
    placeObj(objs_, 88, 11, Obj::Chest, 0);

    populate();
    // Clear anchors of objects (the chest tile is left alone because it is not a natural anchor).
    for (int i = 0; i < LM_COUNT; ++i) for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
        int x = kZones[i].x + dx, y = kZones[i].y + dy;
        if (!tiles_.in(x, y)) continue;
        Obj o = objs_.at(x, y).type;
        if (o != Obj::None && o != Obj::Workbench && o != Obj::Stall && o != Obj::Well && o != Obj::Inn && o != Obj::Chest && o != Obj::Stove && o != Obj::Plot) objs_.at(x, y) = ObjCell();
    }
    ensureReachable();
}

}
