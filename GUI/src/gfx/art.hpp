// Procedural pixel-art generator: every texture is drawn in code (no external assets, no licences to track).
#pragma once
#include "raylib.h"
#include "../game/world.hpp"
#include "../game/items.hpp"

namespace art {

struct Sprites {
    Texture2D grass[4], path[3], water[3], sand[2], cobble[2], stoneGround[2], jungle[2], floorT, wall[2], roof[2], door;
    Texture2D obj[16][2];            // [gen::Obj][0 = normal, 1 = depleted/opened]
    Texture2D player[3][3];          // [dir: down/up/side][frame]
    Texture2D merchant[3][3], elder[3][3];
    Texture2D slime[2], wolf[2];
    Texture2D icon[96];              // by item id (0 = unused)
    Texture2D crop[3][4];            // [turnip, carrot, wheat][growth stage 0..3]
    Texture2D shadow;
    Texture2D heart, bolt, coin;
    bool ready = false;
};

void build(Sprites& s);
void unload(Sprites& s);
Texture2D buildMinimap(const gen::World& w);       // 1 pixel per tile
const Texture2D& itemIcon(const Sprites& s, int item);

}
