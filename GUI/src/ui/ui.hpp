// Tiny immediate-mode UI toolkit (medieval parchment style) built on raylib draw calls.
#pragma once
#include "raylib.h"
#include <string>
#include <cstdio>

namespace ui {
inline Vector2 mouse = {0, 0};
inline bool pressed = false, rpressed = false, down = false;
inline bool over = false, overPrev = false;
inline std::string tipT, tipB;
inline bool tipOn = false;

const Color PARCH = {226, 206, 164, 255}, PARCH_D = {196, 172, 128, 255}, UBROWN = {92, 60, 36, 255}, INK = {58, 40, 28, 255};
const Color UGOLD = {240, 200, 100, 255}, DARK = {38, 28, 22, 226}, URED = {170, 50, 46, 255}, UGREEN = {70, 140, 60, 255}, GREY = {130, 120, 108, 255};

inline void frameBegin(Vector2 m, bool p, bool rp, bool d) { mouse = m; pressed = p; rpressed = rp; down = d; overPrev = over; over = false; tipOn = false; }
inline bool hit(Rectangle r) { return mouse.x >= r.x && mouse.y >= r.y && mouse.x < r.x + r.width && mouse.y < r.y + r.height; }
inline void block(Rectangle r) { if (hit(r)) over = true; }
inline void tip(const std::string& t, const std::string& b = "") { tipOn = true; tipT = t; tipB = b; }

// Fonts: VT323 (body) and Press Start 2P (titles), both SIL OFL 1.1. Falls back to raylib's default font if the files are missing.
inline Font fBody = {0}, fTitle = {0};
inline bool fontsOk = false;
inline bool loadFonts() {
    const char* dirs[] = {"assets/fonts/", "../assets/fonts/", "../../assets/fonts/"};
    std::string app = GetApplicationDirectory();
    for (int pass = 0; pass < 4 && !fontsOk; ++pass) {
        std::string base = pass == 0 ? app + "assets/fonts/" : dirs[pass - 1];
        std::string b = base + "VT323-Regular.ttf", t = base + "PressStart2P-Regular.ttf";
        if (!FileExists(b.c_str()) || !FileExists(t.c_str())) continue;
        fBody = LoadFontEx(b.c_str(), 64, nullptr, 0); fTitle = LoadFontEx(t.c_str(), 48, nullptr, 0);
        SetTextureFilter(fBody.texture, TEXTURE_FILTER_BILINEAR); SetTextureFilter(fTitle.texture, TEXTURE_FILTER_BILINEAR);
        fontsOk = fBody.texture.id != 0 && fTitle.texture.id != 0;
    }
    return fontsOk;
}
inline Vector2 measure(const std::string& s, float sz) {
    if (fontsOk) { float fs = sz * 1.3f; return MeasureTextEx(fBody, s.c_str(), fs, fs * 0.03f); }
    return MeasureTextEx(GetFontDefault(), s.c_str(), sz, sz / 10.0f);
}
inline void drawStr(const std::string& s, float x, float y, float sz, Color c) {
    if (fontsOk) { float fs = sz * 1.3f; DrawTextEx(fBody, s.c_str(), {x, y - fs * 0.12f}, fs, fs * 0.03f, c); }
    else DrawTextEx(GetFontDefault(), s.c_str(), {x, y}, sz, sz / 10.0f, c);
}
inline void text(const std::string& s, float x, float y, float sz, Color c, bool shadow = false) {
    if (shadow) drawStr(s, x + 1, y + 1, sz, Color{20, 12, 8, 200});
    drawStr(s, x, y, sz, c);
}
inline void titleC(const std::string& s, float cx, float y, float sz, Color c) {
    Font f = fontsOk ? fTitle : GetFontDefault(); float sp = sz * 0.08f;
    Vector2 m = MeasureTextEx(f, s.c_str(), sz, sp);
    DrawTextEx(f, s.c_str(), {cx - m.x / 2 + sz * 0.07f, y + sz * 0.07f}, sz, sp, Color{30, 16, 8, 255});
    DrawTextEx(f, s.c_str(), {cx - m.x / 2, y}, sz, sp, c);
}
inline void textC(const std::string& s, float cx, float y, float sz, Color c, bool shadow = false) { text(s, cx - measure(s, sz).x / 2, y, sz, c, shadow); }
inline void textR(const std::string& s, float rx, float y, float sz, Color c) { text(s, rx - measure(s, sz).x, y, sz, c); }

// Word-wrapped text. Returns the y after the last line.
inline float wrap(const std::string& s, float x, float y, float w, float sz, Color c) {
    std::string line, word;
    float lh = sz + 4;
    auto flush = [&]() { if (!line.empty()) { text(line, x, y, sz, c); y += lh; line.clear(); } };
    for (size_t i = 0; i <= s.size(); ++i) {
        char ch = i < s.size() ? s[i] : ' ';
        if (ch == ' ' || ch == '\n') {
            if (!word.empty()) {
                std::string t = line.empty() ? word : line + " " + word;
                if (measure(t, sz).x > w && !line.empty()) { flush(); line = word; } else line = t;
                word.clear();
            }
            if (ch == '\n') { flush(); y += 4; }
        } else word += ch;
    }
    flush();
    return y;
}

inline void panel(Rectangle r, bool dark = false) {
    block(r);
    if (dark) {
        DrawRectangleRec(r, DARK);
        DrawRectangleLinesEx(r, 2, Color{214, 170, 84, 255});
        DrawRectangleLinesEx(Rectangle{r.x + 3, r.y + 3, r.width - 6, r.height - 6}, 1, Color{120, 88, 44, 255});
        return;
    }
    DrawRectangle((int)r.x + 4, (int)r.y + 5, (int)r.width, (int)r.height, Color{0, 0, 0, 70});
    DrawRectangleRec(r, UBROWN);
    DrawRectangleRec(Rectangle{r.x + 3, r.y + 3, r.width - 6, r.height - 6}, PARCH);
    DrawRectangleLinesEx(Rectangle{r.x + 8, r.y + 8, r.width - 16, r.height - 16}, 1, Color{150, 120, 84, 255});
    Color rv = UGOLD;
    DrawCircle((int)r.x + 6, (int)r.y + 6, 3, rv); DrawCircle((int)(r.x + r.width - 6), (int)r.y + 6, 3, rv);
    DrawCircle((int)r.x + 6, (int)(r.y + r.height - 6), 3, rv); DrawCircle((int)(r.x + r.width - 6), (int)(r.y + r.height - 6), 3, rv);
}
inline void inset(Rectangle r, Color c = Color{70, 50, 36, 255}) { DrawRectangleRec(r, c); DrawRectangleLinesEx(r, 2, Color{40, 28, 20, 255}); }

inline bool button(Rectangle r, const std::string& label, bool enabled = true, int style = 0, float sz = 20) {
    block(r);
    bool h = hit(r) && enabled;
    Color base = style == 1 ? Color{150, 54, 48, 255} : (style == 2 ? Color{70, 110, 60, 255} : Color{122, 84, 52, 255});
    if (!enabled) base = Color{110, 100, 90, 255};
    else if (h) base = Color{(unsigned char)std::min(255, base.r + 28), (unsigned char)std::min(255, base.g + 24), (unsigned char)std::min(255, base.b + 20), 255};
    if (h && down) r.y += 1;
    DrawRectangleRec(r, Color{36, 24, 16, 255});
    DrawRectangleRec(Rectangle{r.x + 2, r.y + 2, r.width - 4, r.height - 4}, base);
    DrawRectangle((int)r.x + 2, (int)r.y + 2, (int)r.width - 4, 3, Color{255, 255, 255, 50});
    DrawRectangle((int)r.x + 2, (int)(r.y + r.height - 5), (int)r.width - 4, 3, Color{0, 0, 0, 50});
    Color tc = enabled ? Color{250, 238, 210, 255} : Color{190, 180, 168, 255};
    textC(label, r.x + r.width / 2, r.y + (r.height - sz) / 2, sz, tc, true);
    return h && pressed;
}
inline void bar(Rectangle r, float f, Color fill, const std::string& label = "") {
    if (f < 0) f = 0; if (f > 1) f = 1;
    DrawRectangleRec(r, Color{20, 14, 10, 255});
    DrawRectangleRec(Rectangle{r.x + 2, r.y + 2, r.width - 4, r.height - 4}, Color{66, 48, 36, 255});
    DrawRectangleRec(Rectangle{r.x + 2, r.y + 2, (r.width - 4) * f, r.height - 4}, fill);
    DrawRectangle((int)r.x + 2, (int)r.y + 2, (int)((r.width - 4) * f), 3, Color{255, 255, 255, 60});
    if (!label.empty()) textC(label, r.x + r.width / 2, r.y + (r.height - 14) / 2, 14, Color{255, 250, 235, 255}, true);
}
inline void tipDraw(float lw, float lh) {
    if (!tipOn) return;
    float w = std::max(measure(tipT, 20).x, 160.0f), bh = 0;
    float maxW = 300;
    if (!tipB.empty()) { w = maxW; }
    // estimate height by wrapping into a dry run
    float lines = 0;
    if (!tipB.empty()) { float cw = 0; lines = 1; std::string word; for (size_t i = 0; i <= tipB.size(); ++i) { char ch = i < tipB.size() ? tipB[i] : ' '; if (ch == ' ' || ch == '\n') { float ww = measure(word + " ", 16).x; if (cw + ww > maxW - 16) { lines++; cw = 0; } cw += ww; word.clear(); if (ch == '\n') { lines++; cw = 0; } } else word += ch; } }
    bh = 36 + lines * 20;
    float x = mouse.x + 16, y = mouse.y + 16;
    if (x + w + 16 > lw) x = mouse.x - w - 16;
    if (y + bh > lh) y = lh - bh - 4;
    Rectangle r = {x, y, w + 16, bh};
    DrawRectangleRec(r, Color{30, 22, 16, 240}); DrawRectangleLinesEx(r, 2, UGOLD);
    text(tipT, x + 8, y + 6, 20, UGOLD);
    if (!tipB.empty()) wrap(tipB, x + 8, y + 32, maxW - 16, 16, Color{240, 230, 210, 255});
}
}
