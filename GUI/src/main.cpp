// Genesis: game loop, world rendering, HUD and input.
#include "app.hpp"
#include "ui/ui.hpp"
#include "rlgl.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <string>
#include <algorithm>

using namespace gen;

static App A;
static bool g_dev = false;    // --dev: logs notices/hotbar to stdout and grants test items (used by automated input tests)
static const float T = 32.0f;

// ---------------- settings ----------------
static void loadSettings(App& a) {
    std::ifstream f("genesis_settings.cfg");
    std::string k; int v;
    while (f >> k >> v) {
        if (k == "ui") a.set.uiScalePct = std::max(80, std::min(150, v));
        else if (k == "fullscreen") a.set.fullscreen = v != 0;
        else if (k == "minimap") a.set.minimap = v != 0;
        else if (k == "hints") a.set.hints = v != 0;
    }
}
void saveSettings(const App& a) {
    std::ofstream f("genesis_settings.cfg");
    f << "ui " << a.set.uiScalePct << "\nfullscreen " << a.set.fullscreen << "\nminimap " << a.set.minimap << "\nhints " << a.set.hints << "\n";
}

bool menuOpen(const App& a) { return !a.screens.empty(); }
void openMenu(App& a, Tab t) {
    a.tab = t;
    const Scr* top = a.screens.peek();
    if (!top || *top != Scr::Menu) a.screens.push(Scr::Menu);
}

static void rebuildMinimap(App& a) { if (a.minimap.id) UnloadTexture(a.minimap); a.minimap = art::buildMinimap(a.game.world); }

void refreshSaves(App& a) {
    gen::saves::list(a.saveList);
    a.hasSave = false;
    for (int i = 0; i < a.saveList.size(); ++i) if (a.saveList[i].status == gen::saves::Status::Ok) a.hasSave = true;
}
void saveNow(App& a, bool quiet) {
    if (!a.inGame) return;
    if (a.slotPath.empty()) a.slotPath = gen::saves::newSlotPath();
    gen::saves::ensureDirectory();
    std::string err;
    bool ok = a.game.save(a.slotPath, &err);
    if (!quiet || !ok) a.game.notify(ok ? "Game saved." : "SAVE FAILED: " + err, ok ? 1 : 2);
    else a.game.notify("Autosaved.", 0);
}
void startNew(App& a, const std::string& name) {
    a.seed = a.seed ? a.seed : (uint32_t)time(nullptr);
    a.game.newGame(a.seed, name);
    a.seed = 0;
    rebuildMinimap(a);
    a.inGame = true; a.screens.clear(); a.parts.clear();
    a.camX = a.game.p.x; a.camY = a.game.p.y;
    a.slotPath = gen::saves::newSlotPath();       // always a fresh slot: existing saves are never overwritten
    gen::saves::ensureDirectory();
    a.game.save(a.slotPath);
    a.autosaveT = 0; a.hintT = 0;
    refreshSaves(a);
}
bool loadSlot(App& a, const std::string& path) {
    if (a.inGame) saveNow(a, true);
    std::string err;
    if (!a.game.load(path, &err)) { a.loadMsg = err; return false; }
    rebuildMinimap(a);
    a.slotPath = path; a.loadMsg.clear();
    a.inGame = true; a.screens.clear(); a.parts.clear();
    a.camX = a.game.p.x; a.camY = a.game.p.y;
    a.autosaveT = 0; a.hintT = 60;
    return true;
}

// ---------------- particles ----------------
static void burst(App& a, float tx, float ty, Color c, int n, float speed, float size = 3) {
    for (int i = 0; i < n; ++i) {
        float ang = GetRandomValue(0, 628) / 100.0f, sp = speed * (0.4f + GetRandomValue(0, 100) / 100.0f);
        Particle p; p.x = tx * T; p.y = ty * T; p.vx = std::cos(ang) * sp; p.vy = std::sin(ang) * sp - speed * 0.5f;
        p.life = p.maxLife = 0.5f + GetRandomValue(0, 40) / 100.0f; p.size = size; p.c = c;
        if (a.parts.size() > 400) a.parts.removeAt(0);
        a.parts.push_back(p);
    }
}
static Color chipColor(int obj) {
    switch ((Obj)obj) {
        case Obj::Oak: return Color{120, 84, 52, 255}; case Obj::Pine: return Color{102, 72, 46, 255}; case Obj::Mahogany: return Color{140, 62, 44, 255};
        case Obj::Granite: return Color{150, 150, 160, 255}; case Obj::Limestone: return Color{232, 220, 184, 255};
        case Obj::Berry: return Color{210, 40, 62, 255}; case Obj::Chamomile: return Color{250, 250, 240, 255}; case Obj::Lavender: return Color{160, 110, 214, 255};
        default: return Color{200, 190, 160, 255};
    }
}
struct Shake { int x = -1, y = -1; float t = 0; };
static Shake shakes[8];
static float swingT = 0; static int swingItem = 0; static bool swingEnemy = false;
struct Mote { float x, y, vx, vy, ph; };
static Mote motes[48]; static bool motesInit = false;
static int shakeIdx = 0;

static void handleEvents(App& a) {
    GameEvent e;
    while (a.game.popEvent(e)) {
        switch (e.t) {
            case EvType::Hit: swingT = 0.28f; swingEnemy = false; swingItem = e.a == (int)Obj::Oak || e.a == (int)Obj::Pine || e.a == (int)Obj::Mahogany ? a.game.equipped[0] : (e.a == (int)Obj::Granite || e.a == (int)Obj::Limestone ? a.game.equipped[1] : 0); burst(a, e.x, e.y, chipColor(e.a), 4, 70, 3); shakes[shakeIdx] = Shake{(int)e.x, (int)e.y, 0.25f}; shakeIdx = (shakeIdx + 1) % 8; break;
            case EvType::Break: burst(a, e.x, e.y, chipColor(e.a), 14, 110, 4); break;
            case EvType::EnemyHit: swingT = 0.28f; swingEnemy = true; swingItem = a.game.equipped[2]; burst(a, e.x, e.y, Color{230, 60, 60, 255}, 6, 90); break;
            case EvType::EnemyDie: burst(a, e.x, e.y, e.a ? Color{190, 190, 200, 255} : Color{90, 200, 100, 255}, 16, 120, 4); break;
            case EvType::Hurt: burst(a, e.x, e.y, Color{220, 50, 50, 255}, 8, 90); break;
            case EvType::LevelUp: case EvType::Discover: case EvType::Craft: case EvType::Chest: burst(a, e.x, e.y - 0.5f, Color{255, 220, 110, 255}, 18, 130, 3); break;
            case EvType::Heal: burst(a, e.x, e.y - 0.4f, Color{120, 230, 130, 255}, 12, 80, 3); break;
            default: break;
        }
    }
}

// ---------------- world rendering ----------------
static void drawTile(const App& a, int x, int y, double t) {
    const World& w = a.game.world;
    uint32_t h = hash2(x, y, 99);
    const Texture2D* tex = nullptr;
    switch (w.tile(x, y)) {
        case Tile::Grass: { int v = (h & 15) == 0 ? 3 : (int)(h >> 4) % 3; tex = &a.spr.grass[v]; break; }
        case Tile::Path: tex = &a.spr.path[(h >> 3) % 3]; break;
        case Tile::Water: tex = &a.spr.water[((int)(t * 2.0) + (x + y) / 3) % 3]; break;
        case Tile::Sand: tex = &a.spr.sand[h & 1]; break;
        case Tile::Cobble: tex = &a.spr.cobble[(x + y) & 1]; break;
        case Tile::StoneGround: tex = &a.spr.stoneGround[h & 1]; break;
        case Tile::Jungle: tex = &a.spr.jungle[h & 1]; break;
        case Tile::Floor: tex = &a.spr.floorT; break;
        case Tile::Wall: tex = &a.spr.wall[(x % 3 == 1) ? 1 : 0]; break;
        case Tile::Roof: tex = &a.spr.roof[w.tile(x, y + 1) == Tile::Wall ? 1 : 0]; break;
        case Tile::Door: tex = &a.spr.door; break;
    }
    DrawTexture(*tex, x * 32, y * 32, WHITE);
    Tile tt = w.tile(x, y);
    if (tt == Tile::Water) {   // animated foam where water meets land
        unsigned char al = (unsigned char)(90 + 70 * std::sin(t * 2.0 + x * 0.9 + y * 0.6));
        Color foam = {235, 245, 255, al};
        if (w.inBounds(x, y - 1) && w.tile(x, y - 1) != Tile::Water) DrawRectangle(x * 32, y * 32, 32, 3, foam);
        if (w.inBounds(x, y + 1) && w.tile(x, y + 1) != Tile::Water) DrawRectangle(x * 32, y * 32 + 29, 32, 3, foam);
        if (w.inBounds(x - 1, y) && w.tile(x - 1, y) != Tile::Water) DrawRectangle(x * 32, y * 32, 3, 32, foam);
        if (w.inBounds(x + 1, y) && w.tile(x + 1, y) != Tile::Water) DrawRectangle(x * 32 + 29, y * 32, 3, 32, foam);
    } else if (tt == Tile::Wall && x % 3 == 1 && a.game.light() < 0.7f) {   // lit windows at dusk
        float glow = (0.7f - a.game.light()) / 0.55f; if (glow > 1) glow = 1;
        DrawRectangle(x * 32 + 10, y * 32 + 8, 12, 14, Color{255, 214, 120, (unsigned char)(230 * glow)});
        DrawRectangle(x * 32 + 15, y * 32 + 8, 2, 14, Color{120, 80, 40, (unsigned char)(255 * glow)});
        DrawRectangle(x * 32 + 10, y * 32 + 14, 12, 2, Color{120, 80, 40, (unsigned char)(255 * glow)});
    }
}
// Pixel-art friendly sway: the sprite is drawn in thin horizontal strips shifted by a wave that grows towards the top.
static void drawSway(const Texture2D& t, float x, float y, float amp, double time, float phase, Color tint = WHITE) {
    for (int sy = 0; sy < t.height; sy += 2) {
        float k = 1.0f - (float)sy / t.height;
        float off = std::round(amp * k * k * (float)std::sin(time * 1.7 + phase));
        DrawTexturePro(t, {0, (float)sy, (float)t.width, 2}, {x + off, y + sy, (float)t.width, 2}, {0, 0}, 0, tint);
    }
}
static void drawObject(const App& a, int x, int y, double time) {
    const ObjCell& c = a.game.world.obj(x, y);
    if (c.type == Obj::None) return;
    if (c.type == Obj::Plot) {   // soil, then the crop for its growth stage
        DrawTexture(a.spr.obj[(int)Obj::Plot][plotWet(c) ? 1 : 0], x * 32, y * 32, WHITE);
        if (c.variant >= 1 && c.variant <= 3) {
            const Texture2D& ct = a.spr.crop[c.variant - 1][plotStage(c)];
            drawSway(ct, (float)(x * 32), (float)(y * 32 - 4), 1.2f, time, x * 0.9f + y * 0.5f);
            if (plotStage(c) == 3) DrawCircle(x * 32 + 26, y * 32 + 6 + (int)(std::sin(time * 3 + x) * 1.5), 2, Color{255, 240, 150, (unsigned char)(150 + 90 * std::sin(time * 4 + y))});
        }
        return;
    }
    const Texture2D& tx = a.spr.obj[(int)c.type][c.depleted ? 1 : 0];
    if (!tx.id) return;
    float ox = 0;
    for (auto& s : shakes) if (s.t > 0 && s.x == x && s.y == y) ox = std::sin(s.t * 60.0f) * 2.0f * (s.t / 0.25f);
    float py = (y + 1) * 32 - tx.height;
    if (c.type == Obj::Inn) py = y * 32 - 26;
    float amp = 0;
    if (!c.depleted) switch (c.type) {
        case Obj::Oak: case Obj::Pine: amp = 1.6f; break; case Obj::Mahogany: amp = 1.2f; break;
        case Obj::Berry: amp = 0.8f; break; case Obj::Chamomile: case Obj::Lavender: amp = 1.8f; break; default: break;
    }
    if (amp > 0) drawSway(tx, x * 32 + ox, py, amp, time, x * 0.7f + y * 1.3f);
    else DrawTexture(tx, (int)(x * 32 + ox), (int)py, WHITE);
    if (c.type == Obj::Inn) ui::textC("INN", x * 32 + 16, y * 32 - 30, 12, Color{255, 240, 200, 255}, true);
    if (!c.depleted && c.type != Obj::None && nodeInfo(c.type)->skill >= 0 && c.hp < nodeInfo(c.type)->maxHp && c.hp > 0) {
        float f = (float)c.hp / nodeInfo(c.type)->maxHp;
        DrawRectangle(x * 32 + 4, (int)py - 6, 24, 5, Color{20, 14, 10, 230});
        DrawRectangle(x * 32 + 5, (int)py - 5, (int)(22 * f), 3, Color{240, 200, 90, 255});
    }
}
static void drawSprite(const Texture2D& t, float cx, float footY, bool flip, Color tint = WHITE) {
    Rectangle src = {0, 0, (float)(flip ? -t.width : t.width), (float)t.height};
    Rectangle dst = {std::floor(cx - t.width / 2.0f), std::floor(footY - t.height), (float)t.width, (float)t.height};
    DrawTexturePro(t, src, dst, Vector2{0, 0}, 0, tint);
}
static void dirOf(int facing, int& d, bool& flip) { flip = false; if (facing == 0) d = 0; else if (facing == 1) d = 1; else { d = 2; flip = facing == 2; } }

static void drawWorld(App& a, int sw, int sh, double t) {
    Game& g = a.game;
    Camera2D cam; cam.zoom = (float)a.zoom; cam.rotation = 0; cam.offset = {sw / 2.0f, sh / 2.0f}; cam.target = {a.camX * T, a.camY * T};
    BeginMode2D(cam);
    float hw = sw / a.zoom / 2.0f / T + 1, hh = sh / a.zoom / 2.0f / T + 1;
    int x0 = std::max(0, (int)(a.camX - hw)), x1 = std::min(kWorldW - 1, (int)(a.camX + hw));
    int y0 = std::max(0, (int)(a.camY - hh)), y1 = std::min(kWorldH - 1, (int)(a.camY + hh + 2));
    for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) drawTile(a, x, y, t);

    // hover selection under the cursor
    Vector2 wm = GetScreenToWorld2D(GetMousePosition(), cam);
    int mtx = (int)std::floor(wm.x / T), mty = (int)std::floor(wm.y / T);
    bool overUi = a.screens.size() > 0 || ui::overPrev;
    if (a.inGame && !overUi && g.world.inBounds(mtx, mty)) {
        bool usable = false;
        std::string lbl = g.describeTile(mtx, mty, &usable);
        Color c = lbl.empty() ? Color{255, 255, 255, 70} : (usable ? Color{250, 220, 90, 255} : Color{240, 240, 240, 200});
        int px = mtx * 32, py = mty * 32;
        DrawRectangleLines(px, py, 32, 32, Color{c.r, c.g, c.b, (unsigned char)(lbl.empty() ? 50 : 120)});
        for (int k = 0; k < 4; ++k) {
            int cx = px + (k % 2) * 32, cy = py + (k / 2) * 32, sx = (k % 2) ? -1 : 1, sy = (k / 2) ? -1 : 1;
            DrawRectangle(cx - (sx < 0 ? 7 : 0), cy - (sy < 0 ? 2 : 0), 7, 2, c); DrawRectangle(cx - (sx < 0 ? 2 : 0), cy - (sy < 0 ? 7 : 0), 2, 7, c);
        }
        if (!lbl.empty()) DrawCircleLines((int)(g.p.x * T), (int)(g.p.y * T), kInteractRange * T, Color{250, 220, 90, usable ? (unsigned char)130 : (unsigned char)60});
    }
    // path preview
    const auto& wp = g.walkPath();
    for (int i = g.walkIndex(); i < wp.size(); i += 2) DrawCircle((wp[i] % kWorldW) * 32 + 16, (wp[i] / kWorldW) * 32 + 16, 3, Color{255, 240, 160, 150});
    if (g.hasTarget()) DrawRectangleLines(g.targetX() * 32 - 1, g.targetY() * 32 - 1, 34, 34, Color{255, 120, 80, 220});

    // y-sorted objects and entities
    int pf = (int)std::floor(g.p.y);
    for (int y = y0; y <= y1 + 1 && y < kWorldH; ++y) {
        for (int x = x0; x <= x1; ++x) drawObject(a, x, y, t);
        for (int i = 0; i < g.npcs().size(); ++i) {
            const Npc& n = g.npcs()[i];
            if ((int)std::floor(n.y) != y) continue;
            int d = 0; bool fl = false; dirOf(n.kind == 0 ? 2 : 0, d, fl);
            const Texture2D& tx = n.kind == 0 ? a.spr.merchant[d][0] : a.spr.elder[d][0];
            DrawTexture(a.spr.shadow, (int)(n.x * T) - 16, (int)(n.y * T) + 4, WHITE);
            drawSprite(tx, n.x * T, n.y * T + 12, false);
            float dx = n.x - g.p.x, dy = n.y - g.p.y;
            if (dx * dx + dy * dy < 25) ui::textC(n.name, n.x * T, n.y * T - 28, 11, Color{255, 240, 200, 255}, true);
        }
        for (int i = 0; i < g.enemyList().size(); ++i) {
            const Enemy& e = g.enemyList()[i];
            if ((int)std::floor(e.y) != y) continue;
            int fr = ((int)(t * 4 + i)) & 1;
            const Texture2D& tx = e.type == 0 ? a.spr.slime[fr] : a.spr.wolf[fr];
            drawSprite(tx, e.x * T, e.y * T + 12, e.type == 1 && e.facing == 2, e.hurt > 0 ? Color{255, 120, 120, 255} : WHITE);
            const EnemyDef& d = enemyDef(e.type);
            if (e.hp < d.hp) { DrawRectangle((int)(e.x * T) - 14, (int)(e.y * T) - 26, 28, 4, BLACK); DrawRectangle((int)(e.x * T) - 13, (int)(e.y * T) - 25, (int)(26.0f * e.hp / d.hp), 2, Color{220, 60, 60, 255}); }
        }
        if (y == pf) {
            int d = 0; bool fl = false; dirOf(g.p.facing, d, fl);
            int fr = g.p.moving ? 1 + ((int)(t * 8) & 1) : 0;
            bool blink = g.p.invuln > 0 && ((int)(t * 20) & 1);
            DrawTexture(a.spr.shadow, (int)(g.p.x * T) - 16, (int)(g.p.y * T) + 3, WHITE);
            float lunge = swingT > 0 ? std::sin(swingT / 0.28f * 3.14159f) * 2.0f : 0;
            float dxl = g.p.facing == 3 ? lunge : (g.p.facing == 2 ? -lunge : 0), dyl = g.p.facing == 0 ? lunge : (g.p.facing == 1 ? -lunge : 0);
            drawSprite(a.spr.player[d][fr], g.p.x * T + dxl, g.p.y * T + 11 + dyl, fl, blink ? Color{255, 120, 120, 255} : WHITE);
            if (swingT > 0) {   // tool swing arc (bare-handed hits show a small gesture)
                float prog = 1.0f - swingT / 0.28f;
                bool left = g.p.facing == 2;
                float ang = (left ? -1 : 1) * (-70.0f + 140.0f * prog);
                if (g.p.facing == 1) ang = (-70.0f + 140.0f * prog) * 0.6f;
                const Texture2D& ic = art::itemIcon(a.spr, swingItem);
                float hx = g.p.x * T + (left ? -7 : 7) + dxl, hy = g.p.y * T - 2 + dyl + (g.p.facing == 0 ? 4 : 0);
                if (ic.id) DrawTexturePro(ic, {0, 0, (float)(left ? -32 : 32), 32}, {hx, hy, 26, 26}, {left ? 22.0f : 4.0f, 22.0f}, ang, WHITE);
                else DrawCircle((int)hx, (int)(hy - 6 + prog * 4), 3, Color{255, 240, 200, (unsigned char)(220 * (1 - prog))});
            }
        }
    }
    if (g.fishPhase() != FishPhase::Idle) {
        bool bite = g.fishPhase() == FishPhase::Bite;
        float bx = (g.fishX() + 0.5f) * T, by = (g.fishY() + 0.5f) * T + (float)std::sin(t * (bite ? 14 : 3)) * (bite ? 3.0f : 1.2f);
        float rx = g.p.x * T + (g.p.facing == 2 ? -10 : (g.p.facing == 3 ? 10 : 6)), ry = g.p.y * T - 16;
        DrawLineEx({rx, ry}, {(rx + bx) / 2, std::min(ry, by) - 10}, 1, Color{235, 235, 235, 200});
        DrawLineEx({(rx + bx) / 2, std::min(ry, by) - 10}, {bx, by}, 1, Color{235, 235, 235, 200});
        DrawCircle((int)bx, (int)by, 4, Color{245, 245, 245, 255}); DrawCircle((int)bx, (int)by - 1, 3, Color{220, 50, 50, 255});
        DrawCircleLines((int)bx, (int)by + 2, 6 + (float)std::fmod(t * 8, 6), Color{255, 255, 255, bite ? (unsigned char)200 : (unsigned char)90});
        if (bite) ui::textC("!", bx, by - 34, 28, Color{255, 230, 90, 255}, true);
    }
    // particles and floating texts
    for (int i = 0; i < a.parts.size(); ++i) { Particle& p = a.parts[i]; Color c = p.c; c.a = (unsigned char)(255 * std::max(0.0f, p.life / p.maxLife)); DrawRectangle((int)p.x, (int)p.y, (int)p.size, (int)p.size, c); }
    for (int i = 0; i < g.floats.size(); ++i) {
        const FloatText& f = g.floats[i];
        Color c = f.kind == 1 ? Color{250, 230, 120, 255} : (f.kind == 2 ? Color{255, 110, 100, 255} : Color{255, 255, 255, 255});
        c.a = (unsigned char)(255 * std::min(1.0f, f.ttl * 2.0f));
        ui::textC(f.text, f.x * T, f.y * T - 20, 14, c, true);
    }
    EndMode2D();

    // ambient life: pollen/dust by day, fireflies at night (screen space, follows the camera)
    if (a.inGame) {
        if (!motesInit) { motesInit = true; for (auto& m : motes) { m.x = (float)GetRandomValue(0, 1600); m.y = (float)GetRandomValue(0, 900); m.vx = GetRandomValue(-10, 10) / 10.0f; m.vy = GetRandomValue(-10, 4) / 10.0f; m.ph = GetRandomValue(0, 628) / 100.0f; } }
        bool night = g.light() < 0.5f;
        for (auto& m : motes) {
            m.x += (m.vx * 6 + std::sin((float)t * 0.9f + m.ph) * 10) * 0.016f; m.y += (m.vy * 6 + std::cos((float)t * 0.7f + m.ph) * 8) * 0.016f;
            if (m.x < 0) m.x += sw; if (m.x > sw) m.x -= sw; if (m.y < 0) m.y += sh; if (m.y > sh) m.y -= sh;
        }
        BeginBlendMode(BLEND_ADDITIVE);
        for (auto& m : motes) {
            if (night) { float tw = 0.5f + 0.5f * std::sin((float)t * 2.3f + m.ph * 5); DrawCircleGradient((int)m.x, (int)m.y, 9, Color{200, 255, 120, (unsigned char)(150 * tw)}, Color{0, 0, 0, 0}); DrawCircle((int)m.x, (int)m.y, 1.5f, Color{255, 255, 190, (unsigned char)(255 * tw)}); }
            else if (!g.raining) DrawCircle((int)m.x, (int)m.y, 1.2f, Color{255, 250, 200, 70});
        }
        EndBlendMode();
    }
    if (a.inGame && g.raining) {
        DrawRectangle(0, 0, sw, sh, Color{40, 60, 90, 60});
        for (int i = 0; i < 160; ++i) {
            float rx = std::fmod(i * 97.13f + (float)t * 60.0f, (float)sw + 100) - 50, ry = std::fmod(i * 53.71f + (float)t * 620.0f + i * 31.0f, (float)sh + 40) - 20;
            DrawLineEx({rx, ry}, {rx - 4, ry + 14}, 1.5f, Color{190, 210, 240, 120});
        }
    }
    // day / night
    float light = g.light();
    if (light < 0.99f) {
        float dark = 1.0f - light;
        DrawRectangle(0, 0, sw, sh, Color{14, 20, 66, (unsigned char)(dark * 175)});
        if (a.inGame) {
            Vector2 s = GetWorldToScreen2D(Vector2{g.p.x * T, g.p.y * T}, cam);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircleGradient((int)s.x, (int)s.y, 190.0f * a.zoom / 2, Color{255, 190, 100, (unsigned char)(dark * 120)}, Color{0, 0, 0, 0});
            EndBlendMode();
        }
    }
}

// ---------------- HUD ----------------
static void drawHud(App& a) {
    Game& g = a.game;
    float lw = a.lw, lh = a.lh;
    // status
    ui::panel({10, 10, 262, 92}, true);
    DrawTextureEx(a.spr.heart, {20, 18}, 0, 1.5f, WHITE);
    ui::bar({48, 18, 214, 20}, g.p.hp / g.maxHp(), Color{200, 52, 66, 255}, std::to_string((int)g.p.hp) + "/" + std::to_string(g.maxHp()));
    DrawTextureEx(a.spr.bolt, {20, 44}, 0, 1.5f, WHITE);
    ui::bar({48, 44, 214, 20}, g.p.stamina / g.maxStamina(), Color{100, 190, 80, 255}, std::to_string((int)g.p.stamina) + "/" + std::to_string(g.maxStamina()));
    DrawTextureEx(a.spr.coin, {20, 72}, 0, 1.5f, WHITE);
    ui::text(std::to_string(g.p.coins) + " coins", 48, 76, 18, ui::UGOLD, true);
    // clock
    float h = g.hour(); int hh = (int)h, mm = (int)((h - hh) * 60) / 10 * 10;
    char buf[32]; std::snprintf(buf, sizeof buf, "%02d:%02d", hh, mm);
    ui::panel({lw / 2 - 78, 8, 156, 32}, true);
    bool night = g.isNight();
    DrawCircle((int)lw / 2 - 56, 24, 8, night ? Color{210, 220, 255, 255} : Color{255, 214, 80, 255});
    if (night) DrawCircle((int)lw / 2 - 53, 22, 7, Color{38, 28, 22, 255});
    ui::text(buf, lw / 2 - 38, 12, 22, ui::UGOLD, true);
    if (g.raining) ui::text("Rain", lw / 2 + 30, 14, 18, Color{150, 190, 240, 255}, true);
    // active food buffs and selected seed
    for (int i = 0; i < g.buffList().size(); ++i) {
        const Buff& b = g.buffList()[i];
        const char* nm = b.type == BUFF_HARDY ? "Hardy +3 def" : (b.type == BUFF_ENERGETIC ? "Energetic" : "Forager");
        Color col = b.type == BUFF_HARDY ? Color{110, 130, 190, 255} : (b.type == BUFF_ENERGETIC ? Color{110, 190, 90, 255} : Color{214, 170, 70, 255});
        Rectangle r = {282, 12.0f + i * 26, 150, 22};
        DrawRectangleRec(r, Color{30, 22, 16, 220}); DrawRectangle((int)r.x, (int)r.y, 5, 22, col); DrawRectangleLinesEx(r, 1, Color{214, 170, 84, 255});
        ui::text(std::string(nm) + "  " + std::to_string((int)b.t) + "s", r.x + 12, r.y + 3, 15, Color{240, 230, 205, 255});
        if (ui::hit(r)) ui::tip(nm, "A food effect. It lasts " + std::to_string((int)b.t) + " more seconds.");
    }
    if (g.activeSeed && g.inv.count(g.activeSeed) > 0) ui::textC("Planting: " + g.catalog.item(g.activeSeed)->name + " x" + std::to_string(g.inv.count(g.activeSeed)), lw / 2, 44, 16, ui::UGOLD, true);
    // buttons
    struct B { const char* l; Tab t; const char* k; } bs[] = {{"Bag", Tab::Bag, "I"}, {"Craft", Tab::Craft, "C"}, {"Skills", Tab::Skills, "K"}, {"Journal", Tab::Journal, "J"}, {"Map", Tab::Map, "M"}};
    for (int i = 0; i < 5; ++i) {
        Rectangle r = {10, 112 + i * 36.0f, 130, 30};
        if (ui::button(r, std::string(bs[i].l) + " [" + bs[i].k + "]", true, 0, 18)) openMenu(a, bs[i].t);
    }
    if (ui::button({10, lh - 40, 70, 28}, "DSA", true, 0, 16)) a.inspect = !a.inspect;
    if (ui::hit({10, lh - 40, 70, 28})) ui::tip("DSA Inspector [F3]", "Live view of the linked list, stack, queues, graph, BST and hash tables.");
    // minimap
    float mx = lw - 170, my = 10;
    if (a.set.minimap && a.minimap.id) {
        ui::panel({mx - 6, my - 6, 172, 134}, true);
        DrawTexturePro(a.minimap, {0, 0, (float)kWorldW, (float)kWorldH}, {mx, my, 160, 122}, {0, 0}, 0, WHITE);
        for (int i = 0; i < g.world.landmarks.size(); ++i) { const Landmark& L = g.world.landmarks[i]; if (i == 1 || i == 2 || i == 3) continue; DrawCircle((int)(mx + L.x * 1.6f), (int)(my + L.y * 1.525f), 2, g.visited(i) ? Color{255, 220, 90, 255} : Color{200, 200, 200, 200}); }
        DrawCircle((int)(mx + g.p.x * 1.6f), (int)(my + g.p.y * 1.525f), 3.5f, Color{255, 60, 60, 255});
        DrawCircleLines((int)(mx + g.p.x * 1.6f), (int)(my + g.p.y * 1.525f), 5, WHITE);
    }
    // objective tracker
    const Quest* q = g.currentQuest();
    float ty = a.set.minimap ? 144 : 12;
    if (q) {
        ui::panel({lw - 272, ty, 262, 150}, true);
        ui::text("Objective", lw - 262, ty + 8, 14, ui::GREY);
        ui::text(q->title, lw - 262, ty + 24, 20, ui::UGOLD, true);
        float yy = ui::wrap(q->hint, lw - 262, ty + 48, 242, 14, Color{232, 222, 200, 255});
        (void)yy;
        ui::bar({lw - 262, ty + 132, 242, 12}, (float)q->progress / q->need, Color{214, 170, 70, 255}, q->need > 1 ? std::to_string(q->progress) + "/" + std::to_string(q->need) : "");
    } else {
        ui::panel({lw - 272, ty, 262, 50}, true);
        ui::text("All quests complete!", lw - 262, ty + 14, 18, ui::UGOLD, true);
    }
    // notifications
    for (int i = 0; i < g.notices.size(); ++i) {
        const Notice& n = g.notices.at(i);
        int idx = g.notices.size() - 1 - i;
        float alpha = std::min(1.0f, n.ttl);
        Color c = n.kind == 1 ? Color{250, 232, 130, 255} : (n.kind == 2 ? Color{255, 130, 120, 255} : Color{240, 236, 224, 255});
        float w = ui::measure(n.text, 16).x + 16;
        float y = lh - 150 - idx * 26;
        DrawRectangle(12, (int)y, (int)w, 22, Color{30, 22, 16, (unsigned char)(200 * alpha)});
        c.a = (unsigned char)(255 * alpha);
        ui::text(n.text, 20, y + 3, 16, c);
    }
    // hotbar + equipment
    float total = 4 * 50 + 24 + 6 * 58, sx = (lw - total) / 2, sy = lh - 70;
    ui::block({sx - 8, sy - 8, total + 16, 70});
    for (int s = 0; s < 4; ++s) {
        Rectangle r = {sx + s * 50, sy + 6, 44, 44};
        ui::inset(r, Color{58, 44, 34, 235});
        int it = g.equipped[s];
        if (it) DrawTexturePro(art::itemIcon(a.spr, it), {0, 0, 32, 32}, {r.x + 3, r.y + 3, 38, 38}, {0, 0}, 0, WHITE);
        else { static const char* nm[4] = {"Axe", "Pick", "Arms", "Armor"}; ui::textC(nm[s], r.x + 22, r.y + 15, 12, Color{140, 120, 100, 255}); }
        if (ui::hit(r)) { const ItemDef* d = g.catalog.item(it); ui::tip(d ? d->name : std::string("Empty ") + slotName((Slot)(s + 1)) + " slot", d ? d->desc : "Equipped tools are used automatically on the right target. Equip items from your Bag."); }
    }
    for (int s = 0; s < 6; ++s) {
        Rectangle r = {sx + 4 * 50 + 24 + s * 58, sy, 52, 52};
        bool hov = ui::hit(r);
        ui::inset(r, hov ? Color{88, 66, 46, 240} : Color{58, 44, 34, 235});
        int it = g.hotbar[s];
        if (it) {
            int cnt = g.inv.count(it); bool worn = false; for (int e = 0; e < 4; ++e) if (g.equipped[e] == it) worn = true;
            unsigned char al = (cnt > 0 || worn) ? 255 : 70;
            DrawTexturePro(art::itemIcon(a.spr, it), {0, 0, 32, 32}, {r.x + 6, r.y + 6, 40, 40}, {0, 0}, 0, Color{255, 255, 255, al});
            if (cnt > 0) ui::textR(std::to_string(cnt), r.x + 48, r.y + 34, 15, WHITE);
            if (worn) ui::text("E", r.x + 38, r.y + 2, 13, ui::UGOLD, true);
            if (hov) {
                const ItemDef* d = g.catalog.item(it);
                ui::tip(d->name, d->desc + "\nClick or press " + std::to_string(s + 1) + " to " + (d->slot != Slot::None ? "equip" : "use") + ". Right-click to clear this slot.");
                if (ui::pressed) g.useHotbar(s);
                if (ui::rpressed) g.assignHotbar(s, 0);
            }
        } else if (hov) {
            ui::tip("Empty hotbar slot " + std::to_string(s + 1), "Open your Bag (I), then drag an item here or select it and click this slot. Food and potions are added automatically.");
            if (ui::pressed) g.useHotbar(s);
        }
        ui::text(std::to_string(s + 1), r.x + 4, r.y + 1, 13, Color{220, 200, 160, 255});
    }
    if (a.set.hints && g.playSeconds < 90 + a.hintT && g.questsDone() == 0) {
        std::string hint = "WASD move  |  Click to gather  |  Tab: Bag and menus  |  1-6: hotbar";
        float w = ui::measure(hint, 16).x + 24;
        DrawRectangle((int)(lw / 2 - w / 2), 48, (int)w, 26, Color{30, 22, 16, 200});
        ui::textC(hint, lw / 2, 52, 16, Color{240, 230, 200, 255});
    }
    if (g.fishPhase() != FishPhase::Idle) {
        bool bite = g.fishPhase() == FishPhase::Bite;
        std::string m = bite ? "CLICK NOW!" : "Waiting for a bite...  (move or right-click to stop)";
        float w = ui::measure(m, 22).x + 28;
        DrawRectangle((int)(lw / 2 - w / 2), (int)(lh - 110), (int)w, 32, bite ? Color{170, 50, 46, 230} : Color{30, 22, 16, 220});
        ui::textC(m, lw / 2, lh - 106, 22, bite ? Color{255, 240, 200, 255} : ui::UGOLD, true);
    }
    // contextual prompt
    float best = kInteractRange * kInteractRange; int bx = -1, by = -1;
    for (int dy = -3; dy <= 3; ++dy) for (int dx = -3; dx <= 3; ++dx) {
        int x = g.tileX() + dx, y = g.tileY() + dy;
        if (!g.world.inBounds(x, y)) continue;
        const ObjCell& c = g.world.obj(x, y);
        if (c.type == Obj::None || c.depleted) continue;
        float ddx = x + 0.5f - g.p.x, ddy = y + 0.5f - g.p.y, d = ddx * ddx + ddy * ddy;
        if (d < best) { best = d; bx = x; by = y; }
    }
    if (bx >= 0 && a.set.hints) {
        std::string s = "[E] " + g.describeTile(bx, by);
        float w = ui::measure(s, 18).x + 20;
        DrawRectangle((int)(lw / 2 - w / 2), (int)(lh - 104), (int)w, 26, Color{30, 22, 16, 220});
        ui::textC(s, lw / 2, lh - 100, 18, ui::UGOLD, true);
    } else if (a.set.hints && !g.enemyList().empty()) {
        for (int i = 0; i < g.enemyList().size(); ++i) { float dx = g.enemyList()[i].x - g.p.x, dy = g.enemyList()[i].y - g.p.y; if (dx * dx + dy * dy < 3.2f) { ui::textC("[Space] Attack", lw / 2, lh - 100, 18, Color{255, 140, 120, 255}, true); break; } }
    }
    // hover label
    if (!ui::overPrev && !menuOpen(a)) {
        Vector2 m = GetMousePosition();
        Camera2D cam; cam.zoom = (float)a.zoom; cam.rotation = 0; cam.offset = {GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f}; cam.target = {a.camX * T, a.camY * T};
        Vector2 wm = GetScreenToWorld2D(m, cam);
        bool usable = false; std::string lbl = g.describeTile((int)std::floor(wm.x / T), (int)std::floor(wm.y / T), &usable);
        if (!lbl.empty() && !ui::tipOn) ui::tip(lbl, usable ? "Click to use." : "Too far. Click to walk there and use.");
    }
}

// ---------------- title ----------------
static void drawTitle(App& a) {
    float lw = a.lw, lh = a.lh, cx = lw / 2;
    DrawRectangle(0, 0, (int)lw, (int)lh, Color{10, 8, 20, 130});
    ui::titleC("GENESIS", cx, 78, 84, ui::UGOLD);
    ui::textC("A sandbox of gathering, crafting, farming and discovery", cx, 190, 22, Color{240, 230, 210, 255}, true);
    float y = 250, bw = 300, bh = 46, gap = 56;
    int latest = -1;
    for (int i = 0; i < a.saveList.size(); ++i) if (a.saveList[i].status == gen::saves::Status::Ok) { latest = i; break; }
    if (ui::button({cx - bw / 2, y, bw, bh}, "Continue", latest >= 0, 2, 24)) { if (latest >= 0) loadSlot(a, a.saveList[latest].path); }
    if (latest >= 0) { const auto& s = a.saveList[latest]; ui::textC(s.name + "  -  " + s.location + "  -  " + gen::saves::formatPlaytime(s.playSeconds), cx, y + bh + 1, 14, Color{210, 200, 180, 255}, true); }
    y += gap + 10;
    if (ui::button({cx - bw / 2, y, bw, bh}, "New Game", true, 0, 24)) { a.nameInput = "Traveller"; a.screens.push(Scr::NewGame); }
    if (ui::button({cx - bw / 2, y + gap, bw, bh}, "Load Game", true, 0, 24)) { refreshSaves(a); a.saveScroll = 0; a.loadMsg.clear(); a.screens.push(Scr::LoadGame); }
    if (ui::button({cx - bw / 2, y + gap * 2, bw, bh}, "Settings", true, 0, 24)) a.screens.push(Scr::Settings);
    if (ui::button({cx - bw / 2, y + gap * 3, bw, bh}, "Controls", true, 0, 24)) a.screens.push(Scr::Controls);
    if (ui::button({cx - bw / 2, y + gap * 4, bw, bh}, "Exit", true, 1, 24)) a.quit = true;
    if (!a.loadMsg.empty()) ui::textC(a.loadMsg, cx, y + gap * 5 + 6, 18, Color{255, 140, 120, 255}, true);
    ui::textC("Version 0.2  |  Saves are kept in the 'saves' folder", cx, lh - 30, 14, Color{190, 180, 160, 255}, true);
}

// ---------------- frame ----------------
static void updateUiScale(App& a) {
    int w = GetScreenWidth(), h = GetScreenHeight();
    float s = std::min(w / 1280.0f, h / 720.0f) * a.set.uiScalePct / 100.0f;
    s = std::min(s, std::min(w / 1100.0f, h / 640.0f));
    a.uiS = std::max(0.5f, s); a.lw = w / a.uiS; a.lh = h / a.uiS;
    a.zoom = std::max(1, h / 340);
}

static void doInput(App& a, float dt) {
    Game& g = a.game;
    bool menu = menuOpen(a);
    if (IsKeyPressed(KEY_F11)) { a.set.fullscreen = !a.set.fullscreen; ToggleFullscreen(); saveSettings(a); }
    if (IsKeyPressed(KEY_F3) && a.inGame) a.inspect = !a.inspect;
    if (IsKeyPressed(KEY_ESCAPE)) {
        Scr s;
        if (menu) a.screens.pop(s);
        else if (a.inGame) a.screens.push(Scr::Pause);
    }
    if (!a.inGame) return;
    if (!menu) {
        if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_I)) openMenu(a, Tab::Bag);
        if (IsKeyPressed(KEY_C)) openMenu(a, Tab::Craft);
        if (IsKeyPressed(KEY_K)) openMenu(a, Tab::Skills);
        if (IsKeyPressed(KEY_J)) openMenu(a, Tab::Journal);
        if (IsKeyPressed(KEY_M)) openMenu(a, Tab::Map);
        float mx = 0, my = 0;
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) my -= 1;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) my += 1;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) mx -= 1;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) mx += 1;
        g.setMove(mx, my);
        if (IsKeyDown(KEY_E)) g.interactNearest();
        if (IsKeyDown(KEY_SPACE)) g.attackNearest();
        for (int i = 0; i < 6; ++i) if (IsKeyPressed(KEY_ONE + i)) g.useHotbar(i);
        if (IsKeyPressed(KEY_BACKSPACE)) g.goBack();
        // mouse
        if (!ui::overPrev) {
            Camera2D cam; cam.zoom = (float)a.zoom; cam.rotation = 0; cam.offset = {GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f}; cam.target = {a.camX * T, a.camY * T};
            Vector2 wm = GetScreenToWorld2D(GetMousePosition(), cam);
            float wx = wm.x / T, wy = wm.y / T; int tx = (int)std::floor(wx), ty = (int)std::floor(wy);
            bool lp = IsMouseButtonPressed(MOUSE_BUTTON_LEFT), ld = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
            if (lp && g.fishPhase() != FishPhase::Idle) g.reelIn();
            else if (ld) {
                bool handled = g.attackAt(wx, wy);
                if (!handled) {
                    int npc = -1;
                    for (int i = 0; i < g.npcs().size(); ++i) { float dx = g.npcs()[i].x - wx, dy = g.npcs()[i].y - 0.2f - wy; if (dx * dx + dy * dy < 0.8f) npc = i; }
                    if (npc >= 0 && lp) g.interactNpc(npc);
                    else if (g.world.inBounds(tx, ty) && g.world.obj(tx, ty).type != Obj::None && !g.world.obj(tx, ty).depleted) g.interactTile(tx, ty);
                    else if (lp && g.world.inBounds(tx, ty) && g.world.tile(tx, ty) == Tile::Water) g.interactWater(tx, ty);
                    else if (lp && g.world.inBounds(tx, ty)) g.walkTo(tx, ty);
                }
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) { g.clearTarget(); g.cancelWalk(); g.cancelFishing(); }
        }
    } else g.setMove(0, 0);
    (void)dt;
}

static void takeShot(const char* name) { rlDrawRenderBatchActive(); TakeScreenshot(name); }

static void selftestUi(App& a, int f) {
    switch (f) {
        case 1: {
            a.seed = 11; startNew(a, "Aldric"); a.game.p.coins = 42; a.game.xp[SK_MINING] = 60; a.game.playSeconds = 3725; saveNow(a, true);
            a.seed = 12; startNew(a, "Brenna the Bold"); a.game.p.coins = 310; a.game.p.x = 22.5f; a.game.p.y = 27.5f; a.game.playSeconds = 540; saveNow(a, true);
            { std::ofstream bad("saves/slot_77.gen"); bad << "GENESIS_SAVE 2\nseed 5\nvitals 1 2"; }
            { std::ofstream newer("saves/slot_78.gen"); newer << "GENESIS_SAVE 9\nseed 5\nend\n"; }
            a.inGame = false; a.screens.clear(); refreshSaves(a); break; }
        case 3: takeShot("shot_00_title.png"); break;
        case 4: a.nameInput = "Wanderer"; a.screens.push(Scr::NewGame); break;
        case 6: takeShot("shot_00_newgame.png"); break;
        case 7: a.screens.clear(); a.screens.push(Scr::LoadGame); break;
        case 10: takeShot("shot_00_load.png"); break;
        case 11: a.deleteIdx = 1; a.screens.push(Scr::ConfirmDelete); break;
        case 14: takeShot("shot_00_confirm_delete.png"); break;
        case 15: a.screens.clear(); a.screens.push(Scr::Controls); break;
        case 18: takeShot("shot_00_controls.png"); a.screens.clear(); break;
        default: break;
    }
}

static void selftest(App& a, int f) {
    if (f < 20) { selftestUi(a, f); return; }
    f -= 20;
    Game& g = a.game;
    switch (f) {
        case 3: takeShot("shot_01_title.png"); break;
        case 4: a.seed = 20260; startNew(a); break;
        case 40: takeShot("shot_02_village.png"); break;
        case 41: g.p.x = 22.5f; g.p.y = 30.5f; break;
        case 80: takeShot("shot_03_pine_forest.png"); break;
        case 81: g.p.x = 46.5f; g.p.y = 62.5f; break;
        case 120: takeShot("shot_04_meadow.png"); break;
        case 121: g.p.x = 80.5f; g.p.y = 38.5f; break;
        case 160: takeShot("shot_05_quarry.png"); break;
        case 161: g.p.x = 88.5f; g.p.y = 66.5f; break;
        case 200: takeShot("shot_06_mahogany.png"); break;
        case 201: g.p.x = 47.5f; g.p.y = 40.5f; g.inv.add(I_PINE, 14); g.inv.add(I_GRANITE, 9); g.inv.add(I_OAK, 11); g.inv.add(I_BERRIES, 8); g.inv.add(I_CHAMOMILE, 4); g.inv.add(I_LAVENDER, 3); g.inv.add(I_BERRY_JAM, 2); g.inv.add(I_BREAD, 3); g.autoFillHotbar(); g.xp[SK_WOODCUTTING] = 130; g.xp[SK_MINING] = 50; g.xp[SK_COMBAT] = 70; g.xp[SK_EXPLORATION] = 30; g.xp[SK_HERBALISM] = 45; g.p.hp = 72; break;
        case 210: g.craft(1); g.craft(2); break;
        case 212: openMenu(a, Tab::Bag); a.selItem = I_PINE; break;
        case 216: takeShot("shot_07_bag.png"); break;
        case 217: openMenu(a, Tab::Craft); a.selRecipe = 1; break;
        case 221: takeShot("shot_08_craft.png"); break;
        case 222: a.craftSub = 1; a.exp[0] = I_CHAMOMILE; a.exp[1] = I_BERRIES; break;
        case 226: takeShot("shot_09_experiment.png"); break;
        case 227: a.craftSub = 0; openMenu(a, Tab::Gear); g.useItem(I_GRANITE_AXE); break;
        case 231: takeShot("shot_10_gear.png"); break;
        case 232: openMenu(a, Tab::Skills); break;
        case 236: takeShot("shot_11_skills.png"); break;
        case 237: openMenu(a, Tab::Journal); break;
        case 241: takeShot("shot_12_journal.png"); break;
        case 242: openMenu(a, Tab::Map); a.mapSel = LM_MAHOGANY; { g.world.graph.bfs(g.world.nearestLandmark(g.p.x, g.p.y), LM_MAHOGANY, a.mapRoute, nullptr); } break;
        case 246: takeShot("shot_13_map.png"); break;
        case 247: a.screens.clear(); a.screens.push(Scr::Trade); break;
        case 251: takeShot("shot_14_trade.png"); break;
        case 252: a.screens.clear(); a.inspect = true; a.inspTab = 0; break;
        case 256: takeShot("shot_15_dsa_list.png"); break;
        case 257: a.inspTab = 3; g.travelTo(LM_MAHOGANY); g.cancelWalk(); break;
        case 261: takeShot("shot_16_dsa_graph.png"); break;
        case 262: a.inspTab = 4; break;
        case 266: takeShot("shot_17_dsa_bst.png"); break;
        case 267: a.inspTab = 5; break;
        case 271: takeShot("shot_18_dsa_hash.png"); break;
        case 272: a.inspTab = 2; break;
        case 276: takeShot("shot_19_dsa_queue.png"); break;
        case 277: a.inspect = false; g.p.x = 52.5f; g.p.y = 15.5f; break;
        case 300: takeShot("shot_20_oakwood.png"); break;
        case 301: g.p.x = 50.5f; g.p.y = 44.5f; g.debugSetHour(21.5f); g.debugSetRain(true); break;
        case 330: takeShot("shot_21_night_rain_village.png"); break;
        case 331: { g.debugSetRain(false); g.debugSetHour(12.0f); int px = -1, py = -1; for (int y = 25; y < 35 && px < 0; ++y) for (int x = 15; x < 30; ++x) if (g.world.obj(x, y).type == Obj::Pine && !g.world.solid(x + 1, y)) { px = x; py = y; break; } if (px >= 0) { g.p.x = px + 1.5f; g.p.y = py + 0.5f; g.p.stamina = 100; g.interactTile(px, py); } } break;
        case 340: case 343: case 346: takeShot(f == 340 ? "shot_22_swing_a.png" : (f == 343 ? "shot_22_swing_b.png" : "shot_22_swing_c.png")); break;
        case 350: { g.debugSetHour(12.0f); g.debugSetRain(false); g.p.x = 47.5f; g.p.y = 45.5f; g.inv.add(I_WATERING_CAN, 1); g.inv.add(I_TURNIP_SEED, 3);
            for (int y = 46; y <= 48; ++y) for (int x = 46; x <= 49; ++x) { ObjCell& c = g.world.obj(x, y); c.variant = (uint8_t)((x + y) % 3 + 1); c.hp = (int8_t)((x - 46) | (((x + y) % 2) ? 4 : 0)); }
            g.world.obj(49, 46).variant = 0; g.world.obj(49, 46).hp = 0; } break;
        case 380: takeShot("shot_23_garden.png"); break;
        case 381: { int wx = -1, wy = -1; for (int y = 55; y < 70 && wx < 0; ++y) for (int x = 10; x < 28; ++x) if (g.world.tile(x, y) == Tile::Water && !g.world.solid(x + 1, y) && g.world.tile(x + 1, y) != Tile::Water) { wx = x; wy = y; break; }
            g.p.x = wx + 1.5f; g.p.y = wy + 0.5f; g.inv.add(I_FISHING_ROD, 1); g.p.stamina = 100; g.castLine(wx, wy); } break;
        case 400: takeShot("shot_24_fishing_wait.png"); g.debugForceBite(); break;
        case 410: takeShot("shot_24_fishing_bite.png"); g.reelIn(); break;
        case 411: g.p.x = 54.5f; g.p.y = 40.5f; g.applyBuff(BUFF_HARDY, 150); g.applyBuff(BUFF_ENERGETIC, 80); g.inv.add(I_WHEAT, 6); g.inv.add(I_BERRIES, 3); g.inv.add(I_CARROT, 2); g.inv.add(I_TURNIP, 2); g.inv.add(I_TROUT, 1); g.inv.add(I_CHAMOMILE, 2); g.giveItemForTest(I_WHEAT); g.giveItemForTest(I_CARROT); g.giveItemForTest(I_TROUT); break;
        case 420: takeShot("shot_25_stove_buffs.png"); openMenu(a, Tab::Craft); a.selRecipe = 19; break;
        case 426: takeShot("shot_26_cooking.png"); a.screens.clear(); a.screens.push(Scr::Trade); break;
        case 430: takeShot("shot_27_trade_seeds.png"); a.quit = true; break;
        default: break;
    }
}

int main(int argc, char** argv) {
    bool selft = false;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--seed") && i + 1 < argc) A.seed = (uint32_t)std::strtoul(argv[++i], nullptr, 10);
        else if (!std::strcmp(argv[i], "--selftest")) selft = true;
        else if (!std::strcmp(argv[i], "--dev")) g_dev = true;
    }
    loadSettings(A);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Genesis");
    SetWindowMinSize(960, 540);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    if (A.set.fullscreen && !selft) ToggleFullscreen();
    art::build(A.spr);
    {   // title backdrop uses a generated world
        A.game.newGame(777);
        rebuildMinimap(A);
    }
    ui::loadFonts();
    gen::saves::importLegacy(A.legacySave);
    refreshSaves(A);

    while (!WindowShouldClose() && !A.quit) {
        float dt = GetFrameTime();
        if (selft) dt = 1.0f / 30.0f;
        A.time += dt;
        updateUiScale(A);
        Vector2 m = GetMousePosition(); m.x /= A.uiS; m.y /= A.uiS;
        ui::frameBegin(m, IsMouseButtonPressed(MOUSE_BUTTON_LEFT), IsMouseButtonPressed(MOUSE_BUTTON_RIGHT), IsMouseButtonDown(MOUSE_BUTTON_LEFT));

        if (selft) { ++A.selftestFrame; }
        doInput(A, dt);
        if (A.inGame && !menuOpen(A)) {
            A.game.update(dt);
            A.autosaveT += dt; if (A.autosaveT > 120) { A.autosaveT = 0; saveNow(A, true); }
            Pending pd = A.game.takePending();
            if (pd == Pending::Craft) openMenu(A, Tab::Craft);
            else if (pd == Pending::Trade) A.screens.push(Scr::Trade);
            else if (pd == Pending::Dialog) A.screens.push(Scr::Dialog);
            else if (pd == Pending::Rest) { A.game.restAtInn(); saveNow(A); refreshSaves(A); }
        } else if (!A.inGame) {
            A.titleT += dt;
            A.camX = 50 + std::cos(A.titleT * 0.08f) * 18; A.camY = 40 + std::sin(A.titleT * 0.11f) * 12;
            A.game.update(dt * 0.0f);
        }
        if (A.inGame) {
            handleEvents(A);
            if (g_dev) {
                static long lastN = 0; static std::string lastHb; static bool given = false; static std::string lastSlot;
                if (!given) { given = true; Game& gg = A.game; gg.inv.add(I_BERRIES, 5); gg.inv.add(I_BERRY_JAM, 2); gg.inv.add(I_BREAD, 2); gg.inv.add(I_PINE, 10); gg.inv.add(I_GRANITE, 6); gg.inv.add(I_GRANITE_AXE, 1); gg.autoFillHotbar(); gg.p.stamina = 40; gg.p.hp = 60; }
                if (A.game.notifyCount != lastN) { lastN = A.game.notifyCount; std::printf("NOTICE: %s\n", A.game.lastNotice.c_str()); }
                std::string hb; for (int i = 0; i < 6; ++i) hb += std::to_string(A.game.hotbar[i]) + " ";
                if (hb != lastHb) { lastHb = hb; std::printf("HOTBAR: %s\n", hb.c_str()); }
                char st[96]; std::snprintf(st, sizeof st, "VITALS: hp %d stamina %d", (int)A.game.p.hp, (int)A.game.p.stamina);
                static float vt = 0; vt += dt; if (vt > 1.0f && lastSlot != st) { vt = 0; lastSlot = st; std::printf("%s\n", st); }
                std::fflush(stdout);
            }
            float k = std::min(1.0f, dt * 6.0f);
            A.camX += (A.game.p.x - A.camX) * k; A.camY += (A.game.p.y - A.camY) * k;
            int sw = GetScreenWidth(), sh = GetScreenHeight();
            float hw = sw / A.zoom / 2.0f / T, hh = sh / A.zoom / 2.0f / T;
            if (kWorldW > hw * 2) A.camX = std::max(hw, std::min(kWorldW - hw, A.camX)); else A.camX = kWorldW / 2.0f;
            if (kWorldH > hh * 2) A.camY = std::max(hh, std::min(kWorldH - hh, A.camY)); else A.camY = kWorldH / 2.0f;
            for (int i = A.parts.size() - 1; i >= 0; --i) {
                Particle& p = A.parts[i]; p.life -= dt; p.vy += 260 * dt; p.x += p.vx * dt; p.y += p.vy * dt;
                if (p.life <= 0) A.parts.removeAt(i);
            }
            for (auto& s : shakes) if (s.t > 0) s.t -= dt;
            if (swingT > 0) swingT -= dt;
        }
        A.time += 0;

        BeginDrawing();
        ClearBackground(Color{20, 28, 20, 255});
        drawWorld(A, GetScreenWidth(), GetScreenHeight(), A.time);
        rlPushMatrix(); rlScalef(A.uiS, A.uiS, 1);
        if (!A.inGame) { if (!menuOpen(A)) drawTitle(A); }
        else drawHud(A);
        drawScreens(A);
        if (A.inGame && A.inspect) drawInspector(A);
        ui::tipDraw(A.lw, A.lh);
        rlPopMatrix();
        if (selft) selftest(A, A.selftestFrame);
        EndDrawing();
    }
    if (A.inGame) saveNow(A, true);
    saveSettings(A);
    if (ui::fontsOk) { UnloadFont(ui::fBody); UnloadFont(ui::fTitle); }
    art::unload(A.spr);
    CloseWindow();
    return 0;
}
