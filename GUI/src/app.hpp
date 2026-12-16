// Application state shared between main.cpp (loop, world rendering, HUD) and screens.cpp (menus, inspector).
#pragma once
#include "raylib.h"
#include "game/game.hpp"
#include "gfx/art.hpp"
#include "game/savemgr.hpp"
#include <string>
#include "ds/stack.hpp"
#include "ds/dynarray.hpp"

enum class Scr { Pause, Settings, Menu, Trade, Dialog, Controls, LoadGame, NewGame, ConfirmDelete };
enum class Tab { Bag = 0, Gear, Craft, Skills, Journal, Map };

struct Settings { int uiScalePct = 100; bool fullscreen = false; bool minimap = true; bool hints = true; };
struct Particle { float x, y, vx, vy, life, maxLife, size; Color c; };

struct App {
    gen::Game game;
    art::Sprites spr;
    Texture2D minimap = {0, 0, 0, 0, 0};
    Settings set;
    bool inGame = false, quit = false, hasSave = false;
    ds::Stack<Scr> screens;                       // UI navigation history (Escape pops)
    Tab tab = Tab::Bag;
    float lw = 1280, lh = 720, uiS = 1;           // logical UI size and scale
    float camX = 50, camY = 42, time = 0, titleT = 0;
    int zoom = 2;
    ds::DynArray<Particle> parts;
    // menu state
    int selItem = 0, selRecipe = 1, recipeScroll = 0, craftSub = 0, exp[3] = {0, 0, 0};
    std::string expMsg, saveMsg;
    int mapSel = -1;
    ds::DynArray<int> mapRoute;
    int journalScroll = 0;
    // inspector
    bool inspect = false; int inspTab = 0; int bstWhich = 0; int hashWhich = 0;
    int selftestFrame = -1;
    const char* legacySave = "genesis_save.gen";
    std::string slotPath;                        // save slot of the running game
    ds::DynArray<gen::saves::Info> saveList;
    int saveScroll = 0, deleteIdx = -1;
    std::string nameInput = "Traveller", loadMsg;
    float autosaveT = 0, hintT = 0;
    int tradeBuyScroll = 0, tradeSellScroll = 0;
    int dragItem = 0; float lastClickT = -10; int lastClickItem = 0;
    uint32_t seed = 0;
};

bool menuOpen(const App& a);
void drawScreens(App& a);
void drawInspector(App& a);
void startNew(App& a, const std::string& name = "Traveller");
bool loadSlot(App& a, const std::string& path);
void refreshSaves(App& a);
void saveNow(App& a, bool quiet = false);
void saveSettings(const App& a);
void openMenu(App& a, Tab t);
