#include "art.hpp"
#include "../game/common.hpp"
#include <cmath>
#include <cstdlib>

using namespace gen;

namespace art {
namespace {

typedef unsigned char u8;
inline Color C(int r, int g, int b, int a = 255) { return Color{(u8)r, (u8)g, (u8)b, (u8)a}; }
inline int clampi(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }
inline Color shade(Color c, int d) { return C(clampi(c.r + d), clampi(c.g + d), clampi(c.b + d), c.a); }

// Small software canvas on top of a raylib Image.
struct Cv {
    Image img; int w, h;
    Cv(int w_, int h_) : img(GenImageColor(w_, h_, BLANK)), w(w_), h(h_) {}
    void px(int x, int y, Color c) { if (x >= 0 && y >= 0 && x < w && y < h) ImageDrawPixel(&img, x, y, c); }
    void rect(int x, int y, int rw, int rh, Color c) { for (int j = 0; j < rh; ++j) for (int i = 0; i < rw; ++i) px(x + i, y + j, c); }
    void ell(float cx, float cy, float rx, float ry, Color c) {
        for (int y = (int)(cy - ry - 1); y <= (int)(cy + ry + 1); ++y)
            for (int x = (int)(cx - rx - 1); x <= (int)(cx + rx + 1); ++x) {
                float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
                if (dx * dx + dy * dy <= 1.0f) px(x, y, c);
            }
    }
    void disc(float cx, float cy, float r, Color c) { ell(cx, cy, r, r, c); }
    void line(int x0, int y0, int x1, int y1, Color c, int thick = 1) {
        int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
        while (true) {
            for (int j = 0; j < thick; ++j) for (int i = 0; i < thick; ++i) px(x0 + i, y0 + j, c);
            if (x0 == x1 && y0 == y1) break;
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }
    void tri(int x0, int y0, int x1, int y1, int x2, int y2, Color c) {
        int minx = std::min(x0, std::min(x1, x2)), maxx = std::max(x0, std::max(x1, x2));
        int miny = std::min(y0, std::min(y1, y2)), maxy = std::max(y0, std::max(y1, y2));
        for (int y = miny; y <= maxy; ++y) for (int x = minx; x <= maxx; ++x) {
            float d1 = (float)((x - x1) * (y0 - y1) - (x0 - x1) * (y - y1));
            float d2 = (float)((x - x2) * (y1 - y2) - (x1 - x2) * (y - y2));
            float d3 = (float)((x - x0) * (y2 - y0) - (x2 - x0) * (y - y0));
            bool neg = d1 < 0 || d2 < 0 || d3 < 0, pos = d1 > 0 || d2 > 0 || d3 > 0;
            if (!(neg && pos)) px(x, y, c);
        }
    }
    // 1px dark outline around opaque pixels
    void outline(Color oc) {
        Color* cols = LoadImageColors(img);
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            if (cols[y * w + x].a > 40) continue;
            bool near = false;
            static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
            for (int k = 0; k < 4; ++k) { int nx = x + dx[k], ny = y + dy[k]; if (nx >= 0 && ny >= 0 && nx < w && ny < h && cols[ny * w + nx].a > 200) near = true; }
            if (near) ImageDrawPixel(&img, x, y, oc);
        }
        UnloadImageColors(cols);
    }
    Texture2D tex() { Texture2D t = LoadTextureFromImage(img); SetTextureFilter(t, TEXTURE_FILTER_POINT); UnloadImage(img); return t; }
};

const Color OUT = {36, 26, 32, 255};
uint32_t g_seed = 1;
float rnd(int x, int y, int salt) { return rand01(hash2(x, y, g_seed + (uint32_t)salt * 977U)); }

// ---------- terrain ----------
Texture2D mkGrass(int v) {
    Cv c(32, 32);
    Color base = C(92, 156, 68), dark = C(70, 130, 56), light = C(118, 180, 84);
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 32; ++x) {
        float r = rnd(x, y, v * 3 + 1);
        c.px(x, y, r < 0.12f ? dark : (r > 0.93f ? light : base));
    }
    for (int i = 0; i < 9; ++i) {
        int x = (int)(rnd(i, 0, v + 40) * 30) + 1, y = (int)(rnd(0, i, v + 50) * 28) + 3;
        c.px(x, y, light); c.px(x, y - 1, light); c.px(x + 1, y - 2, shade(light, 10));
        c.px(x + 2, y + 1, dark); c.px(x + 2, y, dark);
    }
    if (v == 3) {
        Color pet[3] = {C(250, 250, 240), C(250, 220, 90), C(238, 150, 190)};
        for (int i = 0; i < 3; ++i) {
            int x = (int)(rnd(i, 7, 61) * 26) + 3, y = (int)(rnd(7, i, 62) * 26) + 3;
            c.px(x, y, pet[i]); c.px(x + 1, y, pet[i]); c.px(x, y + 1, pet[i]); c.px(x + 1, y + 1, C(240, 190, 60));
        }
    }
    return c.tex();
}
Texture2D mkPath(int v) {
    Cv c(32, 32);
    Color base = C(160, 124, 82), dark = C(134, 102, 66), light = C(184, 148, 100);
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 32; ++x) {
        float r = rnd(x, y, 100 + v);
        c.px(x, y, r < 0.16f ? dark : (r > 0.9f ? light : base));
    }
    for (int i = 0; i < 6; ++i) {
        int x = (int)(rnd(i, 3, 70 + v) * 28) + 2, y = (int)(rnd(3, i, 80 + v) * 28) + 2;
        c.rect(x, y, 2, 2, C(120, 114, 108)); c.px(x, y, C(160, 154, 146)); c.px(x + 1, y + 1, C(90, 84, 80));
    }
    return c.tex();
}
Texture2D mkWater(int f) {
    Cv c(32, 32);
    Color base = C(54, 118, 190), dark = C(42, 98, 168), light = C(120, 176, 232);
    c.rect(0, 0, 32, 32, base);
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 32; ++x) if (rnd(x, y, 200) < 0.08f) c.px(x, y, dark);
    for (int row = 0; row < 4; ++row) {
        int y = 4 + row * 8;
        for (int x = 0; x < 32; ++x) {
            float wave = std::sin((x + f * 5 + row * 7) * 0.4f);
            if (wave > 0.55f) { c.px(x, y + (int)(wave > 0.9f ? 0 : 1), light); }
        }
    }
    return c.tex();
}
Texture2D mkSand(int v) {
    Cv c(32, 32);
    Color base = C(222, 202, 144), dark = C(200, 178, 120), light = C(240, 224, 172);
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 32; ++x) { float r = rnd(x, y, 300 + v); c.px(x, y, r < 0.14f ? dark : (r > 0.92f ? light : base)); }
    return c.tex();
}
Texture2D mkCobble(int v) {
    Cv c(32, 32);
    Color gap = C(86, 82, 84);
    c.rect(0, 0, 32, 32, gap);
    for (int row = 0; row < 4; ++row) {
        int off = (row % 2) * 4 + v * 2;
        for (int k = -1; k < 4; ++k) {
            int x = k * 8 + off, y = row * 8;
            float r = rnd(k + 5, row, 400 + v);
            Color s = C(150 + (int)(r * 30), 146 + (int)(r * 26), 146 + (int)(r * 22));
            c.rect(x + 1, y + 1, 7, 7, s);
            c.rect(x + 1, y + 1, 7, 1, shade(s, 18)); c.rect(x + 1, y + 7, 7, 1, shade(s, -22)); c.rect(x + 7, y + 1, 1, 7, shade(s, -14));
        }
    }
    return c.tex();
}
Texture2D mkStoneGround(int v) {
    Cv c(32, 32);
    Color base = C(120, 124, 112), dark = C(98, 102, 92), light = C(144, 148, 134);
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 32; ++x) { float r = rnd(x, y, 500 + v); c.px(x, y, r < 0.18f ? dark : (r > 0.9f ? light : base)); }
    for (int i = 0; i < 4; ++i) { int x = (int)(rnd(i, 1, 510 + v) * 26) + 2, y = (int)(rnd(1, i, 520 + v) * 26) + 2; c.rect(x, y, 3, 2, light); c.px(x + 2, y + 1, dark); }
    return c.tex();
}
Texture2D mkJungle(int v) {
    Cv c(32, 32);
    Color base = C(56, 112, 62), dark = C(40, 88, 52), light = C(82, 140, 76);
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 32; ++x) { float r = rnd(x, y, 600 + v); c.px(x, y, r < 0.2f ? dark : (r > 0.92f ? light : base)); }
    for (int i = 0; i < 4; ++i) {   // fern fronds
        int x = (int)(rnd(i, 2, 610 + v) * 24) + 4, y = (int)(rnd(2, i, 620 + v) * 24) + 4;
        c.line(x, y, x + 4, y - 3, light); c.line(x, y, x - 4, y - 3, light); c.line(x, y, x, y - 5, shade(light, 12));
    }
    return c.tex();
}
Texture2D mkFloor() {
    Cv c(32, 32); Color b = C(168, 126, 80);
    for (int row = 0; row < 4; ++row) { c.rect(0, row * 8, 32, 7, shade(b, (row % 2) * 8)); c.rect(0, row * 8 + 7, 32, 1, shade(b, -40)); }
    return c.tex();
}
Texture2D mkWall(int v) {
    Cv c(32, 32);
    Color mortar = C(110, 96, 88);
    c.rect(0, 0, 32, 32, mortar);
    for (int row = 0; row < 4; ++row) {
        int off = (row % 2) * 6;
        for (int k = -1; k < 3; ++k) {
            float r = rnd(k + 9, row, 700);
            Color s = C(176 + (int)(r * 16), 150 + (int)(r * 14), 120 + (int)(r * 12));
            c.rect(k * 14 + off + 1, row * 8 + 1, 13, 7, s);
            c.rect(k * 14 + off + 1, row * 8 + 1, 13, 1, shade(s, 16)); c.rect(k * 14 + off + 1, row * 8 + 7, 13, 1, shade(s, -22));
        }
    }
    if (v == 1) {   // window
        c.rect(8, 6, 16, 18, C(70, 48, 32)); c.rect(10, 8, 12, 14, C(110, 170, 214));
        c.rect(10, 8, 12, 4, C(160, 212, 240)); c.rect(15, 8, 2, 14, C(70, 48, 32)); c.rect(10, 14, 12, 2, C(70, 48, 32));
        c.rect(7, 24, 18, 3, C(120, 84, 56));
    }
    return c.tex();
}
Texture2D mkRoof(int v) {
    Cv c(32, 32);
    Color b = C(176, 72, 58), d = C(130, 48, 44), l = C(212, 104, 78);
    c.rect(0, 0, 32, 32, d);
    for (int row = 0; row < 4; ++row) {
        int off = (row % 2) * 4;
        for (int k = -1; k < 5; ++k) {
            int x = k * 8 + off, y = row * 8;
            c.ell(x + 4, y + 3, 4.2f, 4.6f, b); c.ell(x + 3, y + 2, 2.6f, 2.2f, l);
        }
    }
    for (int row = 0; row < 4; ++row) c.rect(0, row * 8 + 7, 32, 1, d);
    if (v == 1) { c.rect(0, 26, 32, 6, C(86, 34, 36)); c.rect(0, 26, 32, 1, C(60, 24, 26)); }   // eave shadow
    return c.tex();
}
Texture2D mkDoor() {
    Texture2D wall = mkWall(0); (void)wall;
    UnloadTexture(wall);
    Cv c(32, 32);
    Color mortar = C(110, 96, 88);
    c.rect(0, 0, 32, 32, mortar);
    for (int row = 0; row < 4; ++row) for (int k = -1; k < 3; ++k) { int off = (row % 2) * 6; c.rect(k * 14 + off + 1, row * 8 + 1, 13, 7, C(180, 154, 124)); }
    c.rect(6, 3, 20, 29, C(60, 38, 26));
    c.ell(16, 8, 10, 7, C(60, 38, 26));
    c.rect(8, 6, 16, 26, C(120, 78, 46));
    c.ell(16, 9, 8, 6, C(120, 78, 46));
    for (int i = 0; i < 3; ++i) c.rect(10 + i * 5, 7, 1, 25, C(92, 58, 34));
    c.rect(8, 18, 16, 2, C(70, 44, 28));
    c.disc(21, 21, 1.6f, C(240, 200, 80));
    return c.tex();
}

// ---------- objects ----------
void groundShadow(Cv& c, float cx, float cy, float rx, float ry) { c.ell(cx, cy, rx, ry, C(30, 40, 30, 70)); }

Texture2D mkOak(bool stump) {
    if (stump) {
        Cv c(32, 32); groundShadow(c, 16, 26, 11, 4);
        c.rect(9, 17, 14, 9, C(112, 78, 50)); c.ell(16, 26, 7, 2.5f, C(88, 60, 38));
        c.ell(16, 17, 7.5f, 4.2f, C(214, 172, 118)); c.ell(16, 17, 5, 2.8f, C(190, 146, 96)); c.ell(16, 17, 2.4f, 1.5f, C(214, 172, 118));
        c.rect(9, 17, 2, 9, C(136, 98, 64));
        c.outline(OUT); return c.tex();
    }
    Cv c(32, 48); groundShadow(c, 16, 43, 12, 4);
    c.rect(13, 28, 7, 16, C(106, 74, 48)); c.rect(13, 28, 2, 16, C(134, 98, 64)); c.rect(18, 28, 2, 16, C(82, 56, 36));
    c.rect(10, 41, 13, 3, C(106, 74, 48)); c.rect(10, 41, 13, 1, C(134, 98, 64));
    Color dk = C(44, 104, 46), md = C(66, 140, 56), lt = C(104, 184, 84);
    c.disc(10, 22, 8, dk); c.disc(22, 22, 8, dk); c.disc(16, 13, 10, dk); c.disc(16, 24, 9, dk);
    c.disc(9, 20, 6.5f, md); c.disc(21, 20, 6.5f, md); c.disc(15, 11, 8.5f, md); c.disc(15, 22, 7, md);
    c.disc(11, 9, 4.5f, lt); c.disc(7, 18, 3.2f, lt); c.disc(17, 5, 3, lt); c.disc(19, 16, 2.4f, lt);
    for (int i = 0; i < 6; ++i) { int x = 6 + (int)(rnd(i, 4, 801) * 20), y = 6 + (int)(rnd(4, i, 802) * 20); c.px(x, y, shade(dk, -10)); c.px(x + 1, y, shade(dk, -10)); }
    c.outline(OUT); return c.tex();
}
Texture2D mkPine(bool stump) {
    if (stump) {
        Cv c(32, 32); groundShadow(c, 16, 26, 9, 3.5f);
        c.rect(11, 18, 10, 8, C(98, 70, 46)); c.ell(16, 26, 5.5f, 2, C(78, 54, 36));
        c.ell(16, 18, 5.5f, 3.2f, C(226, 196, 134)); c.ell(16, 18, 3.4f, 2, C(204, 170, 108)); c.rect(11, 18, 2, 8, C(124, 92, 60));
        c.outline(OUT); return c.tex();
    }
    Cv c(32, 48); groundShadow(c, 16, 43, 10, 3.5f);
    c.rect(14, 34, 5, 10, C(92, 64, 42)); c.rect(14, 34, 1, 10, C(120, 88, 58)); c.rect(18, 34, 1, 10, C(70, 48, 32));
    Color dk = C(28, 84, 62), md = C(40, 112, 76), lt = C(76, 154, 98);
    int tiers[4][3] = {{16, 2, 7}, {16, 10, 10}, {16, 19, 13}, {16, 28, 15}};   // apex x, apex y, half width
    for (int i = 3; i >= 0; --i) {
        int ax = tiers[i][0], ay = tiers[i][1], hw = tiers[i][2];
        int by = ay + 11;
        c.tri(ax, ay, ax - hw, by, ax + hw, by, dk);
        c.tri(ax, ay + 1, ax - hw + 2, by - 1, ax + 2, by - 1, md);
        c.tri(ax, ay + 2, ax - hw + 3, by - 2, ax - 3, by - 2, lt);
        c.rect(ax - hw + 1, by - 1, hw * 2 - 1, 1, shade(dk, -14));
    }
    c.outline(OUT); return c.tex();
}
Texture2D mkMahogany(bool stump) {
    if (stump) {
        Cv c(32, 32); groundShadow(c, 16, 26, 12, 4);
        c.rect(8, 16, 16, 10, C(122, 56, 40)); c.ell(16, 26, 8, 3, C(92, 40, 30));
        c.ell(16, 16, 8.5f, 4.8f, C(188, 88, 62)); c.ell(16, 16, 6, 3.4f, C(166, 70, 48)); c.ell(16, 16, 3, 1.8f, C(196, 98, 70)); c.ell(16, 16, 1.2f, 0.8f, C(150, 60, 42));
        c.rect(8, 16, 2, 10, C(150, 74, 52));
        c.outline(OUT); return c.tex();
    }
    Cv c(32, 48); groundShadow(c, 16, 44, 13, 4);
    c.rect(12, 20, 9, 24, C(128, 58, 42)); c.rect(12, 20, 2, 24, C(166, 84, 58)); c.rect(19, 20, 2, 24, C(92, 38, 30));
    for (int i = 0; i < 5; ++i) c.rect(14 + (i % 3) * 2, 22 + i * 4, 1, 3, C(100, 42, 32));
    c.rect(9, 40, 15, 4, C(128, 58, 42)); c.rect(9, 40, 15, 1, C(166, 84, 58));
    Color dk = C(26, 90, 74), md = C(44, 124, 94), lt = C(86, 170, 120);
    c.ell(16, 16, 15.5f, 8, dk); c.ell(9, 10, 9, 5.5f, dk); c.ell(23, 9, 8, 5, dk);
    c.ell(15, 15, 13, 6, md); c.ell(9, 9, 7, 4, md); c.ell(22, 8, 6, 3.5f, md);
    c.ell(11, 11, 6, 2.6f, lt); c.ell(20, 6, 4, 2, lt); c.ell(7, 16, 3, 1.5f, lt);
    for (int i = 0; i < 7; ++i) { int x = 5 + (int)(rnd(i, 5, 851) * 22), y = 5 + (int)(rnd(5, i, 852) * 14); c.px(x, y, C(214, 104, 80)); c.px(x + 1, y, C(190, 80, 60)); }
    c.outline(OUT); return c.tex();
}
Texture2D mkGranite(bool rubble) {
    Cv c(32, 32); groundShadow(c, 16, 27, 13, 4);
    Color md = C(132, 132, 140), lt = C(176, 176, 184), dk = C(86, 88, 98);
    if (rubble) {
        c.ell(11, 25, 5, 3, dk); c.ell(11, 24, 4, 2.2f, md); c.ell(21, 26, 4, 2.4f, dk); c.ell(21, 25, 3, 1.8f, md); c.ell(16, 27, 3, 1.6f, md);
        c.px(10, 23, lt); c.px(20, 24, lt); c.outline(OUT); return c.tex();
    }
    c.tri(3, 27, 8, 9, 19, 5, md); c.tri(19, 5, 29, 14, 28, 27, dk); c.tri(3, 27, 19, 5, 28, 27, md);
    c.tri(3, 27, 8, 9, 14, 12, lt); c.tri(8, 9, 19, 5, 14, 12, lt);
    c.tri(19, 5, 29, 14, 22, 14, md); c.tri(22, 14, 29, 14, 28, 27, dk); c.tri(14, 12, 22, 14, 18, 27, shade(md, -12));
    for (int i = 0; i < 26; ++i) {
        int x = 5 + (int)(rnd(i, 6, 901) * 22), y = 8 + (int)(rnd(6, i, 902) * 18);
        c.px(x, y, rnd(i, 2, 903) > 0.5f ? C(236, 236, 240) : C(50, 50, 58));
    }
    c.outline(OUT); return c.tex();
}
Texture2D mkLimestone(bool rubble) {
    Cv c(32, 32); groundShadow(c, 16, 27, 13, 4);
    Color md = C(224, 212, 176), lt = C(246, 238, 208), dk = C(182, 168, 130), ln = C(160, 146, 108);
    if (rubble) {
        c.rect(7, 24, 8, 3, dk); c.rect(7, 24, 8, 1, lt); c.rect(17, 25, 9, 2, dk); c.rect(17, 25, 9, 1, lt); c.rect(12, 22, 6, 2, md);
        c.outline(OUT); return c.tex();
    }
    c.rect(4, 21, 24, 7, md); c.rect(6, 14, 20, 7, md); c.rect(9, 8, 14, 6, md);
    c.rect(4, 21, 24, 1, lt); c.rect(6, 14, 20, 1, lt); c.rect(9, 8, 14, 1, lt);
    c.rect(4, 27, 24, 1, dk); c.rect(6, 20, 20, 1, ln); c.rect(9, 13, 14, 1, ln);
    c.rect(24, 21, 4, 7, dk); c.rect(22, 14, 4, 7, dk); c.rect(19, 8, 4, 6, dk);
    for (int k = 0; k < 3; ++k) c.rect(8 + k * 8, 23 + (k % 2) * 2, 5, 1, ln);
    for (int k = 0; k < 2; ++k) c.rect(10 + k * 7, 16, 4, 1, ln);
    c.px(13, 10, ln); c.px(16, 11, ln);
    c.outline(OUT); return c.tex();
}
Texture2D mkBerry(bool empty) {
    Cv c(32, 32); groundShadow(c, 16, 27, 12, 3.5f);
    Color dk = C(42, 100, 48), md = C(64, 134, 58), lt = C(98, 176, 82);
    if (empty) { dk = C(70, 96, 52); md = C(92, 120, 64); lt = C(116, 142, 78); }
    c.disc(9, 20, 7, dk); c.disc(23, 20, 7, dk); c.disc(16, 15, 9.5f, dk); c.rect(7, 22, 18, 5, dk);
    c.disc(9, 19, 5.2f, md); c.disc(22, 19, 5.2f, md); c.disc(15, 13, 7.5f, md);
    c.disc(11, 11, 3.5f, lt); c.disc(6, 17, 2.2f, lt); c.disc(18, 8, 2, lt);
    if (!empty) {
        int bx[8] = {10, 16, 21, 13, 24, 7, 18, 14}, by[8] = {14, 10, 16, 20, 21, 20, 17, 15};
        for (int i = 0; i < 8; ++i) { c.disc(bx[i], by[i], 2.1f, C(204, 36, 58)); c.px(bx[i] - 1, by[i] - 1, C(255, 150, 160)); c.px(bx[i] + 1, by[i] + 1, C(140, 16, 40)); }
    } else { c.px(12, 14, C(112, 82, 50)); c.px(20, 17, C(112, 82, 50)); c.px(16, 20, C(112, 82, 50)); }
    c.outline(OUT); return c.tex();
}
Texture2D mkChamomile(bool empty) {
    Cv c(32, 32); groundShadow(c, 16, 28, 9, 2.5f);
    Color st = C(64, 142, 60);
    if (empty) { c.line(16, 27, 16, 21, st); c.disc(14, 21, 2, C(92, 164, 74)); c.disc(18, 22, 2, C(92, 164, 74)); c.outline(OUT); return c.tex(); }
    int fx[3] = {9, 16, 23}, fy[3] = {14, 8, 15};
    for (int i = 0; i < 3; ++i) {
        c.line(fx[i], fy[i] + 3, 16 + (fx[i] - 16) / 3, 28, st, 1);
        c.line(16 + (fx[i] - 16) / 3, 24, 16 + (fx[i] - 16) / 3 + (i == 1 ? 4 : -4), 21, st, 1);
        for (int k = 0; k < 8; ++k) { float a = k * 0.785f; c.disc(fx[i] + std::cos(a) * 3.6f, fy[i] + std::sin(a) * 3.6f, 1.7f, C(250, 250, 244)); }
        c.disc(fx[i], fy[i], 2.3f, C(244, 196, 40)); c.px(fx[i] - 1, fy[i] - 1, C(255, 232, 120));
    }
    c.outline(OUT); return c.tex();
}
Texture2D mkLavender(bool empty) {
    Cv c(32, 32); groundShadow(c, 16, 28, 9, 2.5f);
    Color st = C(76, 138, 74);
    if (empty) { c.line(16, 27, 16, 22, st); c.disc(14, 22, 2, C(100, 160, 84)); c.disc(18, 23, 2, C(100, 160, 84)); c.outline(OUT); return c.tex(); }
    int sx[5] = {8, 12, 16, 20, 24}, top[5] = {9, 4, 2, 5, 10};
    for (int i = 0; i < 5; ++i) {
        c.line(sx[i], top[i] + 8, 16 + (sx[i] - 16) / 3, 28, st, 1);
        for (int k = 0; k < 6; ++k) {
            int y = top[i] + k * 2;
            Color pc = (k % 2) ? C(160, 110, 214) : C(126, 80, 188);
            c.rect(sx[i] - 1, y, 3, 2, pc); c.px(sx[i] - 2 + (k % 2) * 4, y + 1, pc);
        }
        c.px(sx[i], top[i] - 1, C(186, 140, 232));
    }
    c.outline(OUT); return c.tex();
}
Texture2D mkWorkbench() {
    Cv c(32, 32); groundShadow(c, 16, 28, 14, 3.5f);
    c.rect(4, 22, 3, 6, C(96, 64, 40)); c.rect(25, 22, 3, 6, C(96, 64, 40)); c.rect(7, 24, 18, 2, C(84, 56, 36));
    c.rect(2, 14, 28, 9, C(176, 134, 84)); c.rect(2, 14, 28, 2, C(212, 172, 116)); c.rect(2, 21, 28, 2, C(122, 86, 52));
    c.rect(10, 14, 1, 7, C(130, 94, 58)); c.rect(21, 14, 1, 7, C(130, 94, 58));
    c.rect(5, 9, 10, 5, C(140, 140, 150)); c.rect(5, 9, 10, 1, C(190, 190, 200)); c.rect(14, 10, 4, 3, C(100, 100, 110));   // saw
    c.rect(20, 9, 2, 6, C(120, 80, 44)); c.rect(18, 7, 6, 3, C(130, 130, 140)); c.rect(18, 7, 6, 1, C(180, 180, 190));   // hammer
    c.outline(OUT); return c.tex();
}
Texture2D mkStall() {
    Cv c(32, 48); groundShadow(c, 16, 44, 15, 3.5f);
    c.rect(3, 14, 2, 30, C(104, 70, 44)); c.rect(27, 14, 2, 30, C(104, 70, 44));
    for (int i = 0; i < 8; ++i) c.rect(2 + i * 4, 4, 4, 11, (i % 2) ? C(246, 240, 224) : C(196, 56, 52));
    for (int i = 0; i < 8; ++i) c.ell(4 + i * 4, 15, 2.2f, 1.8f, (i % 2) ? C(246, 240, 224) : C(196, 56, 52));
    c.rect(2, 4, 28, 1, C(230, 120, 100));
    c.rect(3, 30, 26, 14, C(156, 112, 70)); c.rect(3, 30, 26, 3, C(196, 150, 96)); c.rect(3, 41, 26, 3, C(112, 78, 48));
    c.disc(9, 28, 2.4f, C(210, 50, 50)); c.disc(14, 28, 2.4f, C(236, 160, 40)); c.disc(19, 28, 2.4f, C(210, 50, 50)); c.disc(24, 28, 2.4f, C(126, 180, 70));
    c.outline(OUT); return c.tex();
}
Texture2D mkWell() {
    Cv c(32, 48); groundShadow(c, 16, 44, 13, 4);
    c.rect(5, 36, 22, 4, C(120, 118, 124));
    c.ell(16, 34, 12, 6, C(150, 148, 156)); c.ell(16, 34, 12, 6, C(150, 148, 156));
    c.rect(4, 34, 24, 8, C(150, 148, 156)); c.ell(16, 42, 12, 4, C(112, 110, 118));
    c.ell(16, 34, 9, 4, C(40, 90, 150)); c.ell(15, 33, 5, 2, C(90, 150, 210));
    for (int i = 0; i < 4; ++i) c.rect(5 + i * 6, 36, 1, 6, C(110, 108, 114));
    c.rect(5, 12, 2, 24, C(110, 76, 48)); c.rect(25, 12, 2, 24, C(110, 76, 48));
    c.tri(2, 14, 16, 2, 30, 14, C(168, 78, 62)); c.tri(4, 14, 16, 4, 28, 14, C(196, 100, 76)); c.rect(2, 14, 28, 2, C(128, 52, 46));
    c.line(16, 14, 16, 26, C(200, 180, 130)); c.rect(14, 26, 5, 4, C(130, 88, 54));
    c.outline(OUT); return c.tex();
}
Texture2D mkChest(bool open) {
    Cv c(32, 32); groundShadow(c, 16, 27, 12, 3.5f);
    c.rect(5, 15, 22, 12, C(132, 88, 52)); c.rect(5, 15, 22, 2, C(168, 120, 72)); c.rect(5, 25, 22, 2, C(94, 60, 36));
    c.rect(5, 19, 22, 2, C(220, 180, 70)); c.rect(9, 15, 2, 12, C(220, 180, 70)); c.rect(21, 15, 2, 12, C(220, 180, 70));
    if (!open) {
        c.rect(5, 9, 22, 7, C(150, 102, 60)); c.ell(16, 9, 11, 3, C(168, 120, 72)); c.rect(5, 9, 22, 1, C(190, 140, 88));
        c.rect(9, 9, 2, 7, C(220, 180, 70)); c.rect(21, 9, 2, 7, C(220, 180, 70));
        c.rect(14, 17, 4, 5, C(250, 214, 90)); c.px(16, 19, C(80, 56, 20));
    } else {
        c.rect(5, 3, 22, 6, C(120, 80, 46)); c.rect(7, 4, 18, 4, C(70, 46, 28));
        c.rect(6, 14, 20, 2, C(250, 214, 90)); c.disc(12, 13, 2.5f, C(255, 226, 110)); c.disc(19, 12, 2.5f, C(255, 226, 110)); c.disc(16, 11, 2, C(255, 240, 160));
    }
    c.outline(OUT); return c.tex();
}
Texture2D mkInn() {
    Cv c(32, 32);
    c.rect(15, 0, 2, 5, C(70, 50, 36));
    c.rect(4, 4, 24, 12, C(120, 78, 46)); c.rect(5, 5, 22, 10, C(176, 126, 74)); c.rect(5, 5, 22, 1, C(210, 164, 104));
    c.rect(11, 8, 8, 6, C(250, 240, 214)); c.rect(19, 9, 2, 4, C(250, 240, 214)); c.rect(12, 8, 6, 2, C(250, 200, 70));   // beer mug
    c.rect(8, 16, 1, 3, C(70, 50, 36)); c.rect(23, 16, 1, 3, C(70, 50, 36));
    c.outline(OUT); return c.tex();
}

// ---------- characters ----------
void human(Cv& c, int dir, int frame, Color tunic, Color hair, Color skin, bool hat) {
    int bob = (frame == 1) ? -1 : 0;
    int ox = 4;                                         // 24x32 canvas, character centred
    c.ell(12, 29, 7, 2.5f, C(30, 40, 30, 70));
    int legA = frame == 0 ? 0 : (frame == 1 ? 2 : -2);
    Color pants = C(86, 66, 52), boots = C(60, 42, 32);
    if (dir == 2) {   // side view
        c.rect(ox + 5 + legA / 2, 21 + bob, 4, 7, pants); c.rect(ox + 5 + legA / 2, 27 + bob, 5, 2, boots);
        c.rect(ox + 5 - legA / 2, 21 + bob, 4, 7, shade(pants, -16)); c.rect(ox + 5 - legA / 2, 27 + bob, 5, 2, shade(boots, -10));
    } else {
        c.rect(ox + 3, 21 + bob, 4, 7 - (frame == 1 ? 1 : 0), pants); c.rect(ox + 3, 27 + bob - (frame == 1 ? 1 : 0), 4, 2, boots);
        c.rect(ox + 9, 21 + bob, 4, 7 - (frame == 2 ? 1 : 0), pants); c.rect(ox + 9, 27 + bob - (frame == 2 ? 1 : 0), 4, 2, boots);
    }
    c.rect(ox + 2, 11 + bob, 12, 11, tunic); c.rect(ox + 2, 11 + bob, 12, 2, shade(tunic, 24)); c.rect(ox + 2, 20 + bob, 12, 2, shade(tunic, -26));
    c.rect(ox + 2, 18 + bob, 12, 1, C(70, 46, 30));                       // belt
    if (dir == 2) { c.rect(ox + 5, 12 + bob, 5, 8, shade(tunic, -12)); c.rect(ox + 6, 13 + bob, 3, 6, skin); }
    else {
        c.rect(ox, 12 + bob, 3, 8, shade(tunic, -8)); c.rect(ox + 13, 12 + bob, 3, 8, shade(tunic, -8));
        c.rect(ox, 19 + bob, 3, 2, skin); c.rect(ox + 13, 19 + bob, 3, 2, skin);
    }
    c.rect(ox + 3, 2 + bob, 10, 10, skin); c.rect(ox + 3, 2 + bob, 10, 1, shade(skin, 14));
    if (dir == 0) {
        c.rect(ox + 2, 1 + bob, 12, 4, hair); c.rect(ox + 2, 4 + bob, 2, 3, hair); c.rect(ox + 12, 4 + bob, 2, 3, hair);
        c.rect(ox + 5, 7 + bob, 2, 2, C(40, 30, 40)); c.rect(ox + 9, 7 + bob, 2, 2, C(40, 30, 40)); c.px(ox + 7, 10 + bob, shade(skin, -40)); c.px(ox + 8, 10 + bob, shade(skin, -40));
    } else if (dir == 1) {
        c.rect(ox + 2, 1 + bob, 12, 10, hair); c.rect(ox + 4, 9 + bob, 8, 2, shade(hair, -16));
    } else {
        c.rect(ox + 2, 1 + bob, 11, 4, hair); c.rect(ox + 2, 4 + bob, 5, 6, hair);
        c.rect(ox + 10, 7 + bob, 2, 2, C(40, 30, 40)); c.px(ox + 13, 8 + bob, shade(skin, -20));
    }
    if (hat) { c.rect(ox + 1, 2 + bob, 14, 2, C(110, 70, 40)); c.rect(ox + 4, -1 + bob, 8, 4, C(130, 84, 48)); }
    c.outline(OUT);
}
Texture2D mkHuman(int dir, int frame, Color tunic, Color hair, Color skin, bool hat) { Cv c(24, 32); human(c, dir, frame, tunic, hair, skin, hat); return c.tex(); }

Texture2D mkSlime(int f) {
    Cv c(28, 24); c.ell(14, 21, 11, 2.5f, C(30, 40, 30, 70));
    int sq = f == 0 ? 0 : 2;
    c.ell(14, 14 + sq / 2, 11 + sq, 8 - sq, C(70, 170, 80)); c.rect(3 - sq, 15 + sq / 2, 22 + sq * 2, 5 - sq / 2, C(70, 170, 80));
    c.ell(14, 14 + sq / 2, 9 + sq, 6 - sq, C(110, 214, 110)); c.ell(10, 10 + sq / 2, 3, 2, C(190, 250, 190));
    c.rect(3 - sq, 19, 22 + sq * 2, 1, C(48, 128, 62));
    c.disc(10, 14 + sq / 2, 1.7f, C(30, 40, 30)); c.disc(18, 14 + sq / 2, 1.7f, C(30, 40, 30)); c.px(10, 13 + sq / 2, C(255, 255, 255)); c.px(18, 13 + sq / 2, C(255, 255, 255));
    c.outline(OUT); return c.tex();
}
Texture2D mkWolf(int f) {
    Cv c(40, 28); c.ell(20, 25, 14, 2.5f, C(30, 40, 30, 70));
    Color fur = C(128, 130, 142), dk = C(84, 86, 98), lt = C(176, 178, 190);
    int l = f == 0 ? 0 : 2;
    c.rect(9 - l, 18, 3, 7, dk); c.rect(25 + l, 18, 3, 7, dk); c.rect(13 + l, 18, 3, 7, fur); c.rect(29 - l, 18, 3, 7, fur);
    c.ell(18, 15, 12, 6, fur); c.ell(17, 12, 9, 3.5f, lt);
    c.ell(7, 12, 4, 3, fur); c.tri(2, 10, 8, 4, 10, 9, dk);   // tail
    c.ell(30, 11, 5.5f, 5, fur); c.rect(33, 11, 7, 4, fur); c.rect(37, 11, 3, 2, C(40, 34, 40));
    c.tri(27, 7, 30, 1, 32, 7, dk); c.px(33, 9, C(250, 220, 90)); c.px(34, 9, C(250, 220, 90));
    c.rect(34, 15, 3, 1, C(240, 240, 244));
    c.outline(OUT); return c.tex();
}

// ---------- icons (32x32) ----------
void iconLog(Cv& c, Color bark, Color endc) {
    for (int k = 0; k < 2; ++k) {
        int y = 8 + k * 11, x = 4 + k * 3;
        c.rect(x, y, 20, 10, bark); c.rect(x, y, 20, 2, shade(bark, 22)); c.rect(x, y + 8, 20, 2, shade(bark, -24));
        c.ell(x + 20, y + 5, 3, 5, endc); c.ell(x + 20, y + 5, 1.6f, 3, shade(endc, -26)); c.px(x + 20, y + 5, endc);
        c.rect(x + 4, y + 3, 5, 1, shade(bark, -30)); c.rect(x + 11, y + 6, 4, 1, shade(bark, -30));
    }
    c.outline(OUT);
}
void iconTool(Cv& c, int kind, Color handle, Color head) {      // 0 axe 1 pick 2 club 3 spear 4 blade
    if (kind == 0) {
        c.line(6, 27, 22, 9, handle, 3); c.line(6, 27, 22, 9, shade(handle, 22), 1);
        c.tri(17, 6, 28, 8, 24, 17, head); c.tri(17, 6, 24, 17, 19, 15, shade(head, -30)); c.tri(17, 6, 28, 8, 22, 9, shade(head, 34));
    } else if (kind == 1) {
        c.line(6, 27, 24, 9, handle, 3); c.line(6, 27, 24, 9, shade(handle, 22), 1);
        c.tri(10, 7, 28, 5, 30, 13, head); c.tri(10, 7, 20, 10, 30, 13, shade(head, -28)); c.tri(10, 7, 28, 5, 20, 8, shade(head, 34));
    } else if (kind == 2) {
        c.line(6, 27, 20, 13, handle, 4); c.ell(23, 9, 6, 5, handle); c.ell(22, 8, 4, 3, shade(handle, 28)); c.line(7, 26, 18, 15, shade(handle, -26), 1);
    } else if (kind == 3) {
        c.line(4, 28, 22, 10, handle, 2); c.tri(21, 3, 29, 3, 24, 13, head); c.tri(21, 3, 25, 12, 22, 12, shade(head, 36)); c.tri(25, 8, 29, 3, 24, 13, shade(head, -34));
    } else {
        c.line(6, 27, 22, 11, C(130, 130, 140), 3); c.line(6, 27, 22, 11, C(210, 210, 220), 1);
        c.tri(20, 4, 28, 4, 24, 14, head); c.rect(4, 22, 9, 3, handle); c.rect(8, 26, 3, 4, shade(handle, -20));
    }
    c.outline(OUT);
}
void iconBuckler(Cv& c) {
    c.disc(16, 16, 12, C(110, 76, 48)); c.disc(16, 16, 10, C(160, 114, 70)); c.disc(15, 14, 6, C(184, 138, 88)); c.disc(16, 16, 2.6f, C(150, 150, 160)); c.px(15, 15, C(220, 220, 230));
    for (int a = 0; a < 8; ++a) c.px(16 + (int)(std::cos(a * 0.785f) * 8.5f), 16 + (int)(std::sin(a * 0.785f) * 8.5f), C(150, 150, 160));
    c.outline(OUT);
}
void iconVest(Cv& c, Color body, Color trim) {
    c.rect(7, 6, 18, 20, body); c.rect(3, 6, 6, 9, body); c.rect(23, 6, 6, 9, body); c.rect(13, 6, 6, 5, C(60, 44, 36));
    c.rect(7, 6, 18, 2, shade(body, 22)); c.rect(7, 24, 18, 2, trim);
    for (int i = 0; i < 6; ++i) c.px(8 + i * 3, 25, shade(trim, 30));
    c.rect(15, 11, 2, 15, shade(body, -26));
    c.outline(OUT);
}
void iconPlate(Cv& c) {
    Color bd = C(150, 78, 58), lt = C(196, 118, 86);
    c.rect(7, 7, 18, 19, bd); c.rect(3, 7, 6, 8, bd); c.rect(23, 7, 6, 8, bd); c.rect(13, 7, 6, 4, C(60, 44, 36));
    c.rect(7, 7, 18, 2, lt); for (int i = 0; i < 4; ++i) { c.rect(8, 12 + i * 4, 16, 1, shade(bd, -34)); c.rect(8, 13 + i * 4, 16, 1, lt); }
    c.rect(3, 7, 6, 1, lt); c.rect(23, 7, 6, 1, lt);
    c.rect(14, 12, 4, 4, C(236, 230, 210)); c.px(15, 13, C(180, 170, 140));
    c.outline(OUT);
}
void iconJar(Cv& c, Color fill, bool lid) {
    c.rect(8, 10, 16, 18, C(190, 220, 230)); c.rect(9, 12, 14, 15, fill); c.rect(9, 12, 14, 3, shade(fill, 24));
    c.rect(10, 11, 2, 15, C(240, 250, 255)); c.rect(8, 6, 16, 5, lid ? C(150, 100, 60) : C(120, 90, 60));
    c.rect(8, 6, 16, 1, C(190, 140, 90)); c.rect(11, 15, 3, 2, shade(fill, 60));
    c.outline(OUT);
}
void iconCup(Cv& c) {
    c.rect(6, 12, 16, 12, C(246, 240, 226)); c.rect(6, 12, 16, 2, C(255, 255, 250)); c.rect(7, 13, 14, 3, C(190, 150, 70));
    c.rect(22, 14, 4, 2, C(246, 240, 226)); c.rect(25, 14, 2, 7, C(246, 240, 226)); c.rect(22, 20, 4, 2, C(246, 240, 226));
    c.rect(5, 24, 18, 3, C(230, 224, 210)); c.rect(6, 22, 16, 2, C(206, 200, 186));
    c.px(11, 7, C(220, 220, 220)); c.px(12, 5, C(220, 220, 220)); c.px(16, 8, C(220, 220, 220)); c.px(17, 5, C(220, 220, 220));
    c.disc(10, 18, 1.2f, C(120, 190, 90));
    c.outline(OUT);
}
void iconSalve(Cv& c) {
    c.ell(16, 21, 11, 7, C(140, 100, 160)); c.ell(16, 18, 11, 6, C(190, 150, 214)); c.ell(16, 17, 8, 3.6f, C(130, 86, 170)); c.ell(14, 16, 4, 1.8f, C(176, 130, 214));
    c.rect(5, 20, 22, 4, C(120, 82, 144)); c.rect(5, 18, 22, 1, C(220, 190, 236));
    c.outline(OUT);
}
void iconBottle(Cv& c) {
    c.ell(16, 21, 9, 8, C(210, 232, 240)); c.rect(13, 6, 6, 9, C(210, 232, 240)); c.ell(16, 21, 7.5f, 6.5f, C(214, 60, 90)); c.ell(16, 24, 6.5f, 4, C(80, 190, 110));
    c.rect(14, 3, 4, 4, C(150, 100, 60)); c.rect(14, 9, 4, 5, C(214, 60, 90)); c.ell(13, 19, 2, 3, C(255, 220, 230));
    c.outline(OUT);
}
void iconBread(Cv& c) {
    c.ell(16, 18, 13, 8, C(150, 94, 44)); c.ell(16, 16, 12, 6.5f, C(214, 152, 76)); c.ell(14, 14, 7, 3, C(240, 190, 110));
    for (int i = 0; i < 3; ++i) c.line(9 + i * 6, 12, 12 + i * 6, 18, C(166, 104, 48), 1);
    c.outline(OUT);
}
void iconBandage(Cv& c) {
    c.ell(16, 17, 11, 10, C(236, 232, 224)); c.ell(16, 17, 9, 8, C(252, 250, 244)); c.ell(16, 17, 4.6f, 4, C(150, 140, 130)); c.ell(16, 17, 2.4f, 2, C(120, 108, 100));
    c.rect(14, 8, 4, 2, C(214, 54, 54)); c.rect(14, 24, 4, 2, C(214, 54, 54)); c.rect(5, 16, 2, 4, C(214, 54, 54)); c.rect(25, 16, 2, 4, C(214, 54, 54));
    c.outline(OUT);
}
void iconBerries(Cv& c) {
    int bx[3] = {10, 21, 15}, by[3] = {20, 20, 12};
    for (int i = 0; i < 3; ++i) { c.disc(bx[i], by[i], 6, C(200, 34, 56)); c.disc(bx[i] - 1, by[i] - 1, 4, C(228, 62, 80)); c.px(bx[i] - 2, by[i] - 2, C(255, 190, 200)); c.px(bx[i] + 2, by[i] + 3, C(120, 14, 36)); }
    c.tri(12, 4, 20, 4, 16, 10, C(70, 150, 60)); c.tri(13, 4, 19, 4, 16, 6, C(110, 190, 90)); c.rect(15, 8, 2, 3, C(90, 64, 40));
    c.outline(OUT);
}
void iconDaisy(Cv& c) {
    c.line(16, 30, 16, 16, C(64, 142, 60), 2);
    c.tri(16, 26, 24, 20, 17, 23, C(90, 168, 76)); c.tri(16, 24, 8, 19, 15, 22, C(90, 168, 76));
    for (int k = 0; k < 8; ++k) { float a = k * 0.785f; c.disc(16 + std::cos(a) * 7.5f, 12 + std::sin(a) * 7.5f, 3.6f, C(252, 252, 246)); c.disc(16 + std::cos(a) * 6.5f, 12 + std::sin(a) * 6.5f, 2.2f, C(226, 226, 220)); }
    c.disc(16, 12, 4.4f, C(244, 196, 40)); c.disc(15, 11, 2, C(255, 232, 130));
    c.outline(OUT);
}
void iconLavender(Cv& c) {
    c.line(16, 30, 16, 12, C(76, 138, 74), 2); c.line(16, 28, 8, 20, C(76, 138, 74), 1); c.line(16, 28, 24, 18, C(76, 138, 74), 1);
    for (int k = 0; k < 7; ++k) { int y = 3 + k * 3; Color pc = (k % 2) ? C(168, 120, 220) : C(128, 82, 190); c.rect(14, y, 5, 3, pc); c.px(13, y + 1, pc); c.px(19, y + 1, pc); }
    for (int k = 0; k < 3; ++k) { c.rect(6, 12 + k * 3, 3, 3, C(150, 100, 204)); c.rect(23, 11 + k * 3, 3, 3, C(150, 100, 204)); }
    c.outline(OUT);
}
void iconRock(Cv& c, bool lime) {
    if (!lime) {
        Color md = C(132, 132, 140), lt = C(184, 184, 192), dk = C(86, 88, 98);
        c.tri(4, 26, 9, 9, 20, 5, md); c.tri(20, 5, 28, 14, 27, 26, dk); c.tri(4, 26, 20, 5, 27, 26, md); c.tri(4, 26, 9, 9, 15, 12, lt); c.tri(9, 9, 20, 5, 15, 12, lt);
        c.tri(15, 12, 22, 14, 18, 26, shade(md, -14));
        for (int i = 0; i < 12; ++i) c.px(7 + (int)(rnd(i, 8, 931) * 18), 10 + (int)(rnd(8, i, 932) * 14), rnd(i, 2, 933) > 0.5f ? C(236, 236, 240) : C(50, 50, 58));
    } else {
        Color md = C(226, 214, 178), lt = C(248, 240, 210), dk = C(184, 170, 132);
        c.rect(4, 19, 24, 8, md); c.rect(7, 12, 18, 7, md); c.rect(11, 6, 11, 6, md);
        c.rect(4, 19, 24, 1, lt); c.rect(7, 12, 18, 1, lt); c.rect(11, 6, 11, 1, lt);
        c.rect(24, 19, 4, 8, dk); c.rect(21, 12, 4, 7, dk); c.rect(18, 6, 4, 6, dk);
        c.rect(7, 22, 6, 1, dk); c.rect(16, 24, 6, 1, dk); c.rect(10, 15, 5, 1, dk);
    }
    c.outline(OUT);
}
void iconJelly(Cv& c) {
    c.ell(16, 20, 11, 8, C(70, 170, 80)); c.tri(16, 3, 8, 16, 24, 16, C(70, 170, 80)); c.ell(16, 19, 9, 6, C(112, 216, 112)); c.ell(12, 14, 3, 2.5f, C(200, 252, 200));
    c.px(15, 8, C(180, 250, 180)); c.outline(OUT);
}
void iconPelt(Cv& c) {
    Color fur = C(136, 138, 150), dk = C(92, 94, 106), lt = C(186, 188, 198);
    c.ell(16, 16, 12, 10, fur); c.tri(2, 8, 10, 6, 6, 16, fur); c.tri(30, 8, 22, 6, 26, 16, fur); c.tri(6, 24, 14, 22, 8, 30, fur); c.tri(26, 24, 18, 22, 24, 30, fur);
    c.ell(14, 12, 7, 4, lt);
    for (int i = 0; i < 16; ++i) { int x = 6 + (int)(rnd(i, 9, 941) * 20), y = 8 + (int)(rnd(9, i, 942) * 16); c.px(x, y, dk); c.px(x + 1, y + 1, dk); }
    c.outline(OUT);
}

// ---------- farming / cooking / fishing art ----------
Texture2D mkStove() {
    Cv c(32, 32); groundShadow(c, 16, 28, 14, 3.5f);
    c.rect(4, 12, 24, 16, C(128, 126, 134)); c.rect(4, 12, 24, 2, C(176, 174, 184)); c.rect(4, 26, 24, 2, C(86, 84, 94)); c.rect(26, 12, 2, 16, C(100, 98, 108));
    for (int r = 0; r < 3; ++r) for (int k = 0; k < 4; ++k) c.rect(6 + k * 6 + (r % 2) * 3, 15 + r * 4, 5, 1, C(100, 98, 108));
    c.rect(9, 16, 14, 11, C(40, 30, 28)); c.ell(16, 16, 7, 4, C(40, 30, 28));
    c.ell(16, 24, 5, 3.5f, C(230, 110, 30)); c.ell(16, 23, 3.4f, 2.6f, C(252, 200, 70)); c.px(16, 20, C(255, 240, 160));
    c.rect(20, 3, 6, 9, C(112, 110, 120)); c.rect(20, 3, 6, 2, C(160, 158, 168)); c.rect(19, 2, 8, 2, C(90, 88, 98));
    c.px(23, 0, C(200, 200, 210, 160)); c.px(24, 1, C(200, 200, 210, 120));
    c.outline(OUT); return c.tex();
}
Texture2D mkPlot(bool wet) {
    Cv c(32, 32);
    Color base = wet ? C(76, 52, 38) : C(122, 86, 58), dk = shade(base, -22), lt = shade(base, 20);
    c.rect(0, 0, 32, 32, base);
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 32; ++x) { float r = rnd(x, y, 1100 + (wet ? 1 : 0)); if (r < 0.14f) c.px(x, y, dk); else if (r > 0.93f) c.px(x, y, lt); }
    for (int i = 0; i < 4; ++i) { c.rect(1, 3 + i * 8, 30, 2, dk); c.rect(1, 5 + i * 8, 30, 1, lt); }
    c.rect(0, 0, 32, 1, shade(base, -34)); c.rect(0, 31, 32, 1, shade(base, -34)); c.rect(0, 0, 1, 32, shade(base, -34)); c.rect(31, 0, 1, 32, shade(base, -34));
    if (wet) for (int i = 0; i < 6; ++i) c.px(4 + (int)(rnd(i, 3, 1120) * 24), 4 + (int)(rnd(3, i, 1121) * 24), C(150, 190, 230, 200));
    return c.tex();
}
Texture2D mkCrop(int type, int stage) {
    Cv c(32, 32);
    Color leaf = type == 2 ? C(104, 190, 72) : C(78, 168, 76), leafD = shade(leaf, -34), leafL = shade(leaf, 30);
    if (stage == 0) { c.line(16, 24, 16, 19, leafD, 1); c.tri(16, 19, 11, 16, 15, 21, leaf); c.tri(16, 19, 21, 16, 17, 21, leaf); }
    else if (type == 2 || type == 1) {
        int n = stage + 2, h = 5 + stage * 4;
        for (int k = 0; k < n; ++k) { int dx = (k - (n - 1) / 2) * (4 + stage); c.line(16, 25, 16 + dx, 25 - h, k % 2 ? leaf : leafD, 2); c.disc(16 + dx, 25 - h, 2.2f + stage * 0.6f, k % 2 ? leafL : leaf); }
        if (stage == 3) {
            if (type == 1) { c.ell(16, 24, 6, 4.4f, C(240, 232, 244)); c.ell(16, 22, 6, 2.4f, C(170, 90, 170)); c.px(13, 23, C(255, 255, 255)); }
            else { c.tri(11, 22, 21, 22, 16, 30, C(240, 130, 30)); c.tri(12, 22, 16, 22, 15, 28, C(255, 170, 70)); }
        }
    } else {
        int n = 3 + stage; Color st = stage == 3 ? C(214, 184, 78) : C(130, 180, 80);
        for (int k = 0; k < n; ++k) {
            int x = 7 + k * 18 / (n - 1), h = 8 + stage * 5;
            c.line(x, 28, x + (k % 2 ? 1 : -1), 28 - h, st, 1);
            if (stage >= 2) for (int g = 0; g < 4; ++g) { c.px(x + (g % 2 ? 1 : -1) + (k % 2 ? 1 : -1), 28 - h + g * 2, stage == 3 ? C(240, 208, 96) : C(160, 200, 90)); c.px(x + (k % 2 ? 1 : -1), 28 - h - 1, stage == 3 ? C(250, 224, 120) : st); }
        }
    }
    c.outline(OUT); return c.tex();
}
void iconSeed(Cv& c, int type) {
    c.rect(8, 8, 16, 20, C(206, 180, 130)); c.rect(8, 8, 16, 3, C(232, 210, 160)); c.rect(8, 25, 16, 3, C(160, 132, 92)); c.rect(10, 5, 12, 4, C(176, 148, 104));
    Color k = type == 1 ? C(170, 90, 170) : (type == 2 ? C(240, 130, 30) : C(214, 184, 78));
    c.disc(16, 18, 4.5f, k); c.tri(16, 9 + 4, 12, 12, 16, 15, C(80, 170, 76)); c.tri(16, 13, 20, 12, 16, 15, C(80, 170, 76));
    c.outline(OUT);
}
void iconCrop(Cv& c, int type) {
    if (type == 1) { c.tri(16, 3, 9, 14, 16, 12, C(90, 180, 80)); c.tri(16, 3, 23, 14, 16, 12, C(70, 160, 70)); c.ell(16, 21, 10, 8, C(240, 232, 244)); c.ell(16, 17, 10, 4.4f, C(170, 90, 170)); c.ell(13, 20, 3, 2, C(255, 255, 255)); c.rect(15, 28, 2, 3, C(210, 200, 190)); }
    else if (type == 2) { c.tri(16, 4, 9, 12, 14, 12, C(96, 188, 72)); c.tri(16, 4, 23, 12, 18, 12, C(80, 168, 66)); c.tri(16, 3, 14, 12, 18, 12, C(116, 204, 84)); c.tri(8, 12, 24, 12, 16, 30, C(240, 130, 30)); c.tri(11, 12, 16, 12, 14, 26, C(255, 176, 76)); for (int i = 0; i < 3; ++i) c.rect(11 + i * 3, 16 + i * 4, 4 - i, 1, C(200, 100, 20)); }
    else { for (int k = 0; k < 5; ++k) { int x = 7 + k * 4; c.line(x, 28, x + (k - 2), 8, C(206, 176, 72), 2); for (int g = 0; g < 5; ++g) { c.disc(x + (k - 2) + (g % 2 ? 2 : -2), 8 + g * 2, 1.7f, C(240, 208, 96)); } } c.rect(6, 22, 20, 3, C(176, 120, 70)); c.rect(6, 22, 20, 1, C(210, 150, 96)); }
    c.outline(OUT);
}
void iconFish(Cv& c, int kind) {   // 0 minnow, 1 trout, 2 golden carp
    Color body = kind == 0 ? C(176, 196, 214) : (kind == 1 ? C(124, 156, 110) : C(244, 190, 40)), belly = kind == 0 ? C(230, 240, 250) : (kind == 1 ? C(226, 190, 170) : C(255, 226, 120));
    float rx = kind == 0 ? 9 : 12, ry = kind == 0 ? 4.5f : 6.5f;
    c.tri(24, 16, 30, 9, 30, 23, shade(body, -20)); c.ell(15, 16, rx, ry, body); c.ell(15, 18.5f, rx - 1.5f, ry * 0.5f, belly);
    c.disc(8, 14, 1.6f, C(20, 20, 30)); c.px(7, 13, C(255, 255, 255));
    if (kind == 1) for (int i = 0; i < 5; ++i) c.px(12 + i * 2, 13 + (i % 2), C(200, 80, 90));
    if (kind == 2) { for (int i = 0; i < 4; ++i) c.px(11 + i * 3, 12 + (i % 2) * 3, C(255, 250, 190)); c.tri(12, 10, 18, 10, 15, 5, C(230, 150, 30)); }
    c.outline(OUT);
}
void iconCan(Cv& c) {
    c.rect(7, 12, 16, 14, C(110, 140, 170)); c.rect(7, 12, 16, 2, C(160, 190, 220)); c.rect(7, 24, 16, 2, C(70, 96, 124)); c.ell(15, 12, 8, 2.4f, C(90, 116, 144));
    c.line(22, 16, 29, 9, C(110, 140, 170), 3); c.rect(27, 6, 5, 3, C(160, 190, 220));
    c.line(8, 14, 5, 18, C(90, 70, 50), 2); c.line(5, 18, 8, 23, C(90, 70, 50), 2);
    for (int i = 0; i < 3; ++i) c.px(30 - i, 11 + i * 3, C(140, 200, 250));
    c.outline(OUT);
}
void iconRod(Cv& c) {
    c.line(5, 28, 25, 5, C(150, 100, 56), 2); c.line(5, 28, 25, 5, C(196, 140, 84), 1);
    c.line(25, 5, 28, 12, C(230, 230, 230), 1); c.line(28, 12, 27, 22, C(230, 230, 230), 1);
    c.disc(27, 24, 2.2f, C(210, 50, 50)); c.px(26, 23, C(255, 150, 150)); c.rect(9, 22, 4, 4, C(90, 90, 96));
    c.outline(OUT);
}
void iconBowl(Cv& c, Color soup, Color extra) {
    c.ell(16, 20, 12, 8, C(150, 100, 60)); c.ell(16, 18, 12, 7, C(196, 140, 84)); c.ell(16, 17, 10, 5, soup);
    for (int i = 0; i < 6; ++i) c.disc(10 + (i % 3) * 5 + (i / 3) * 2, 16 + (i / 3), 1.6f, extra);
    c.px(12, 14, C(255, 255, 255, 180)); c.px(18, 6, C(220, 220, 220, 160)); c.px(19, 4, C(220, 220, 220, 120));
    c.outline(OUT);
}
void iconPie(Cv& c) {
    c.ell(16, 20, 13, 7, C(170, 110, 50)); c.ell(16, 17, 13, 7, C(224, 168, 88)); c.ell(16, 16, 10, 4.6f, C(200, 40, 70));
    for (int i = 0; i < 4; ++i) c.line(8 + i * 5, 12, 12 + i * 5, 20, C(240, 190, 110), 1);
    for (int i = 0; i < 5; ++i) c.disc(10 + i * 3, 16 + (i % 2), 1.2f, C(255, 120, 150));
    c.outline(OUT);
}
void iconSkewer(Cv& c) {
    c.line(4, 26, 28, 6, C(176, 130, 76), 2);
    for (int i = 0; i < 3; ++i) { int x = 9 + i * 6, y = 22 - i * 5; c.ell(x, y, 4, 2.6f, C(200, 130, 70)); c.ell(x, y - 1, 3, 1.4f, C(240, 180, 110)); c.tri(x + 3, y, x + 6, y - 2, x + 6, y + 2, C(176, 108, 60)); }
    c.outline(OUT);
}
void iconGrilled(Cv& c) {
    c.ell(16, 21, 14, 7, C(230, 230, 236)); c.ell(16, 20, 12, 5.5f, C(250, 250, 252));
    c.ell(15, 18, 10, 5, C(196, 126, 66)); c.tri(24, 18, 29, 13, 29, 23, C(176, 106, 56)); c.disc(8, 17, 1.4f, C(30, 20, 20));
    for (int i = 0; i < 4; ++i) c.rect(11 + i * 3, 15, 1, 6, C(110, 66, 36));
    c.disc(10, 22, 2, C(120, 190, 90)); c.outline(OUT);
}
void iconFeast(Cv& c) {
    c.ell(16, 22, 15, 6, C(190, 160, 70)); c.ell(16, 20, 14, 5.5f, C(240, 214, 120)); c.ell(16, 19, 12, 4.4f, C(250, 236, 170));
    c.ell(14, 15, 8, 4.6f, C(244, 190, 40)); c.tri(21, 15, 27, 10, 27, 20, C(230, 160, 30)); c.disc(9, 14, 1.4f, C(30, 20, 20));
    c.disc(23, 22, 2.4f, C(240, 130, 30)); c.disc(8, 22, 2.4f, C(214, 184, 78)); c.disc(16, 23, 2, C(200, 40, 70));
    c.outline(OUT);
}

Texture2D iconTex(int id) {
    Cv c(32, 32);
    switch (id) {
        case I_OAK: iconLog(c, C(126, 90, 56), C(220, 180, 126)); break;
        case I_PINE: iconLog(c, C(104, 72, 46), C(232, 204, 142)); break;
        case I_MAHOGANY: iconLog(c, C(116, 48, 36), C(190, 90, 64)); break;
        case I_GRANITE: iconRock(c, false); break;
        case I_LIMESTONE: iconRock(c, true); break;
        case I_BERRIES: iconBerries(c); break;
        case I_CHAMOMILE: iconDaisy(c); break;
        case I_LAVENDER: iconLavender(c); break;
        case I_JELLY: iconJelly(c); break;
        case I_PELT: iconPelt(c); break;
        case I_GRANITE_AXE: iconTool(c, 0, C(130, 92, 56), C(150, 150, 160)); break;
        case I_GRANITE_PICK: iconTool(c, 1, C(150, 108, 66), C(150, 150, 160)); break;
        case I_MAHOGANY_AXE: iconTool(c, 0, C(140, 62, 44), C(240, 232, 200)); break;
        case I_LIME_PICK: iconTool(c, 1, C(140, 62, 44), C(240, 232, 200)); break;
        case I_OAK_CLUB: iconTool(c, 2, C(166, 120, 74), C(0, 0, 0)); break;
        case I_GRANITE_SPEAR: iconTool(c, 3, C(160, 118, 72), C(150, 150, 160)); break;
        case I_MAHOGANY_BLADE: iconTool(c, 4, C(140, 62, 44), C(236, 236, 244)); break;
        case I_OAK_BUCKLER: iconBuckler(c); break;
        case I_PELT_VEST: iconVest(c, C(136, 138, 150), C(92, 94, 106)); break;
        case I_MAHOGANY_CUIRASS: iconPlate(c); break;
        case I_BERRY_JAM: iconJar(c, C(188, 34, 66), true); break;
        case I_CHAM_TEA: iconCup(c); break;
        case I_LAV_SALVE: iconSalve(c); break;
        case I_TONIC: iconBottle(c); break;
        case I_BREAD: iconBread(c); break;
        case I_BANDAGE: iconBandage(c); break;
        case I_WATERING_CAN: iconCan(c); break;
        case I_FISHING_ROD: iconRod(c); break;
        case I_VEG_STEW: iconBowl(c, C(196, 120, 50), C(120, 190, 80)); break;
        case I_BERRY_PIE: iconPie(c); break;
        case I_GRILLED_FISH: iconGrilled(c); break;
        case I_FISH_SKEWER: iconSkewer(c); break;
        case I_TURNIP_SEED: iconSeed(c, 1); break;
        case I_CARROT_SEED: iconSeed(c, 2); break;
        case I_WHEAT_SEED: iconSeed(c, 3); break;
        case I_ANGLER_FEAST: iconFeast(c); break;
        case I_TURNIP: iconCrop(c, 1); break;
        case I_CARROT: iconCrop(c, 2); break;
        case I_WHEAT: iconCrop(c, 3); break;
        case I_MINNOW: iconFish(c, 0); break;
        case I_TROUT: iconFish(c, 1); break;
        case I_GOLDEN_CARP: iconFish(c, 2); break;
        default: break;
    }
    return c.tex();
}

Texture2D mkHeart() {
    Cv c(16, 16); Color r = C(220, 50, 70);
    c.disc(5, 5, 3.6f, r); c.disc(11, 5, 3.6f, r); c.tri(1, 6, 15, 6, 8, 14, r); c.px(4, 3, C(255, 170, 180)); c.px(5, 3, C(255, 170, 180));
    c.outline(OUT); return c.tex();
}
Texture2D mkBolt() {
    Cv c(16, 16); Color y = C(120, 210, 90);
    c.tri(9, 1, 3, 9, 8, 9, y); c.tri(8, 7, 13, 7, 6, 15, y); c.px(8, 3, C(200, 250, 170));
    c.outline(OUT); return c.tex();
}
Texture2D mkCoin() {
    Cv c(16, 16); c.disc(8, 8, 6, C(214, 160, 40)); c.disc(8, 8, 4.6f, C(250, 206, 80)); c.rect(7, 5, 2, 6, C(190, 130, 30)); c.px(5, 5, C(255, 240, 170));
    c.outline(OUT); return c.tex();
}
Texture2D mkShadow() { Cv c(32, 16); c.ell(16, 8, 14, 6, C(20, 24, 20, 90)); return c.tex(); }

}  // namespace

void build(Sprites& s) {
    g_seed = 1337;
    for (int i = 0; i < 4; ++i) s.grass[i] = mkGrass(i);
    for (int i = 0; i < 3; ++i) { s.path[i] = mkPath(i); s.water[i] = mkWater(i); }
    for (int i = 0; i < 2; ++i) { s.sand[i] = mkSand(i); s.cobble[i] = mkCobble(i); s.stoneGround[i] = mkStoneGround(i); s.jungle[i] = mkJungle(i); s.wall[i] = mkWall(i); s.roof[i] = mkRoof(i); }
    s.floorT = mkFloor(); s.door = mkDoor();
    for (int i = 0; i < 16; ++i) for (int j = 0; j < 2; ++j) s.obj[i][j] = Texture2D{0, 0, 0, 0, 0};
    s.obj[(int)Obj::Oak][0] = mkOak(false);           s.obj[(int)Obj::Oak][1] = mkOak(true);
    s.obj[(int)Obj::Pine][0] = mkPine(false);         s.obj[(int)Obj::Pine][1] = mkPine(true);
    s.obj[(int)Obj::Mahogany][0] = mkMahogany(false); s.obj[(int)Obj::Mahogany][1] = mkMahogany(true);
    s.obj[(int)Obj::Granite][0] = mkGranite(false);   s.obj[(int)Obj::Granite][1] = mkGranite(true);
    s.obj[(int)Obj::Limestone][0] = mkLimestone(false); s.obj[(int)Obj::Limestone][1] = mkLimestone(true);
    s.obj[(int)Obj::Berry][0] = mkBerry(false);       s.obj[(int)Obj::Berry][1] = mkBerry(true);
    s.obj[(int)Obj::Chamomile][0] = mkChamomile(false); s.obj[(int)Obj::Chamomile][1] = mkChamomile(true);
    s.obj[(int)Obj::Lavender][0] = mkLavender(false); s.obj[(int)Obj::Lavender][1] = mkLavender(true);
    s.obj[(int)Obj::Workbench][0] = mkWorkbench();
    s.obj[(int)Obj::Stall][0] = mkStall();
    s.obj[(int)Obj::Well][0] = mkWell();
    s.obj[(int)Obj::Chest][0] = mkChest(false);       s.obj[(int)Obj::Chest][1] = mkChest(true);
    s.obj[(int)Obj::Inn][0] = mkInn();
    s.obj[(int)Obj::Stove][0] = mkStove();
    s.obj[(int)Obj::Plot][0] = mkPlot(false); s.obj[(int)Obj::Plot][1] = mkPlot(true);
    for (int t = 0; t < 3; ++t) for (int st = 0; st < 4; ++st) s.crop[t][st] = mkCrop(t + 1, st);
    for (int d = 0; d < 3; ++d) for (int f = 0; f < 3; ++f) {
        s.player[d][f] = mkHuman(d, f, C(58, 98, 170), C(98, 62, 38), C(240, 196, 156), false);
        s.merchant[d][f] = mkHuman(d, f, C(176, 70, 52), C(60, 44, 36), C(226, 178, 140), true);
        s.elder[d][f] = mkHuman(d, f, C(100, 70, 150), C(226, 226, 232), C(232, 190, 154), false);
    }
    s.slime[0] = mkSlime(0); s.slime[1] = mkSlime(1);
    s.wolf[0] = mkWolf(0); s.wolf[1] = mkWolf(1);
    for (int i = 0; i < 96; ++i) s.icon[i] = Texture2D{0, 0, 0, 0, 0};
    static const int ids[] = {I_OAK, I_PINE, I_MAHOGANY, I_GRANITE, I_LIMESTONE, I_BERRIES, I_CHAMOMILE, I_LAVENDER, I_JELLY, I_PELT,
        I_GRANITE_AXE, I_GRANITE_PICK, I_MAHOGANY_AXE, I_LIME_PICK, I_OAK_CLUB, I_GRANITE_SPEAR, I_MAHOGANY_BLADE, I_OAK_BUCKLER, I_PELT_VEST,
        I_MAHOGANY_CUIRASS, I_BERRY_JAM, I_CHAM_TEA, I_LAV_SALVE, I_TONIC, I_BREAD, I_BANDAGE,
        I_WATERING_CAN, I_FISHING_ROD, I_VEG_STEW, I_BERRY_PIE, I_GRILLED_FISH, I_FISH_SKEWER, I_TURNIP_SEED, I_CARROT_SEED, I_WHEAT_SEED, I_ANGLER_FEAST,
        I_TURNIP, I_CARROT, I_WHEAT, I_MINNOW, I_TROUT, I_GOLDEN_CARP};
    for (int id : ids) s.icon[id] = iconTex(id);
    s.shadow = mkShadow(); s.heart = mkHeart(); s.bolt = mkBolt(); s.coin = mkCoin();
    s.ready = true;
}

void unload(Sprites& s) {
    if (!s.ready) return;
    auto U = [](Texture2D& t) { if (t.id) UnloadTexture(t); t.id = 0; };
    for (auto& t : s.grass) U(t); for (auto& t : s.path) U(t); for (auto& t : s.water) U(t); for (auto& t : s.sand) U(t);
    for (auto& t : s.cobble) U(t); for (auto& t : s.stoneGround) U(t); for (auto& t : s.jungle) U(t);
    for (auto& t : s.wall) U(t); for (auto& t : s.roof) U(t); U(s.floorT); U(s.door);
    for (auto& r : s.obj) for (auto& t : r) U(t);
    for (auto& r : s.crop) for (auto& t : r) U(t);
    for (auto& r : s.player) for (auto& t : r) U(t);
    for (auto& r : s.merchant) for (auto& t : r) U(t);
    for (auto& r : s.elder) for (auto& t : r) U(t);
    for (auto& t : s.slime) U(t); for (auto& t : s.wolf) U(t); for (auto& t : s.icon) U(t);
    U(s.shadow); U(s.heart); U(s.bolt); U(s.coin);
    s.ready = false;
}

const Texture2D& itemIcon(const Sprites& s, int item) { static Texture2D none = {0, 0, 0, 0, 0}; return (item > 0 && item < 96) ? s.icon[item] : none; }

Texture2D buildMinimap(const World& w) {
    Image img = GenImageColor(kWorldW, kWorldH, BLACK);
    for (int y = 0; y < kWorldH; ++y) for (int x = 0; x < kWorldW; ++x) {
        Color c;
        switch (w.tile(x, y)) {
            case Tile::Water: c = C(58, 118, 188); break;
            case Tile::Sand: c = C(220, 200, 142); break;
            case Tile::Path: c = C(164, 128, 86); break;
            case Tile::Cobble: c = C(150, 146, 148); break;
            case Tile::StoneGround: c = C(122, 126, 114); break;
            case Tile::Jungle: c = C(54, 108, 62); break;
            case Tile::Wall: c = C(150, 130, 110); break;
            case Tile::Roof: c = C(176, 72, 58); break;
            case Tile::Door: c = C(120, 78, 46); break;
            default: c = C(94, 156, 70); break;
        }
        Obj o = w.obj(x, y).type;
        if (o == Obj::Oak) c = C(54, 118, 48); else if (o == Obj::Pine) c = C(30, 88, 64); else if (o == Obj::Mahogany) c = C(120, 56, 42);
        else if (o == Obj::Granite) c = C(110, 110, 120); else if (o == Obj::Limestone) c = C(230, 220, 184);
        else if (o == Obj::Berry) c = C(200, 40, 60); else if (o == Obj::Chamomile) c = C(250, 250, 240); else if (o == Obj::Lavender) c = C(150, 100, 200);
        ImageDrawPixel(&img, x, y, c);
    }
    Texture2D t = LoadTextureFromImage(img); UnloadImage(img); SetTextureFilter(t, TEXTURE_FILTER_POINT);
    return t;
}

}
