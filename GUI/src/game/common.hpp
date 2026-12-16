// Shared small types and deterministic noise helpers (no graphics dependency).
#pragma once
#include <cstdint>
#include <cmath>
namespace gen {

enum Skill { SK_WOODCUTTING = 0, SK_MINING, SK_HERBALISM, SK_CRAFTING, SK_COMBAT, SK_EXPLORATION, SK_FARMING, SK_FISHING, SK_COUNT };
inline const char* skillName(int s) {
    static const char* n[] = {"Woodcutting", "Mining", "Herbalism", "Crafting", "Combat", "Exploration", "Farming", "Fishing"};
    return n[s];
}

inline uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
inline uint32_t hash2(int x, int y, uint32_t seed) { return hash32((uint32_t)x * 374761393U ^ (uint32_t)y * 668265263U ^ (seed * 2246822519U + 7U)); }
inline float rand01(uint32_t h) { return (h & 0xFFFFFF) / 16777216.0f; }

struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed = 1) : s(seed ? seed : 1) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (next() & 0xFFFFFF) / 16777216.0f; }
    int range(int a, int b) { return a + (int)(next() % (uint32_t)(b - a + 1)); }
};

inline float vnoise(float x, float y, uint32_t seed) {
    int xi = (int)std::floor(x), yi = (int)std::floor(y);
    float tx = x - xi, ty = y - yi;
    tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty);
    float a = rand01(hash2(xi, yi, seed)), b = rand01(hash2(xi + 1, yi, seed));
    float c = rand01(hash2(xi, yi + 1, seed)), d = rand01(hash2(xi + 1, yi + 1, seed));
    float top = a + (b - a) * tx, bot = c + (d - c) * tx;
    return top + (bot - top) * ty;
}
inline float fbm(float x, float y, uint32_t seed) {
    float amp = 0.5f, sum = 0, f = 1;
    for (int i = 0; i < 3; ++i) { sum += amp * vnoise(x * f, y * f, seed + i * 131U); f *= 2; amp *= 0.5f; }
    return sum / 0.875f;
}
}
