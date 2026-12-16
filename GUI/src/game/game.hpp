// Game state and rules. No graphics dependency: everything here is testable headlessly.
#pragma once
#include <string>
#include "world.hpp"
#include "items.hpp"
#include "../ds/stack.hpp"
#include "../ds/queue.hpp"
#include "../ds/hashtable.hpp"
#include "../ds/dynarray.hpp"

namespace gen {

enum class EvType { Hit, Break, Pickup, Craft, Hurt, EnemyHit, EnemyDie, LevelUp, Sell, Discover, Rest, Chest, Heal };
struct GameEvent { EvType t = EvType::Hit; float x = 0, y = 0; int a = 0; };
struct Notice { std::string text; float ttl = 0; int kind = 0; };           // kind: 0 info, 1 good, 2 bad
struct FloatText { float x = 0, y = 0; std::string text; float ttl = 0; int kind = 0; };
struct Enemy { int type = 0; float x = 0, y = 0, hx = 0, hy = 0; int hp = 0; float atkCd = 0, hurt = 0, wanderT = 0, wx = 0, wy = 0; int facing = 0; int zone = 0; bool alive = true; };
struct EnemyDef { const char* name; int hp, dmg, xp, coinsMin, coinsMax, dropItem, dropPct; float speed, aggro; };
struct Npc { int kind = 0; float x = 0, y = 0; std::string name; };          // kind 0 merchant, 1 elder
struct RegenEvent { int x = 0, y = 0; float due = 0; };
struct SpawnEvent { int zone = 0; float due = 0; };
struct GrowEvent { int x = 0, y = 0; float due = 0; };
struct Buff { int type = 0; float t = 0; };
enum class FishPhase { Idle, Waiting, Bite };
enum class QKind { Collect, Craft, Kill, Visit, Sell, Chest, Fish };
struct Quest { int id = 0; std::string title, hint; QKind kind = QKind::Collect; int target = 0, need = 1, progress = 0, coins = 0, skill = 0, xp = 0; };
enum class Pending { None, Craft, Trade, Dialog, Rest };
enum class HitResult { Ok, NoTarget, TooFar, NeedTool, Tired, Full, Cooldown };
enum class ExperimentResult { Invalid, Missing, AlreadyKnown, Discovered, Close, Nothing };
enum class CraftResult { Ok, Unknown, NoBench, Missing, NoRoom };
struct ShopEntry { int item; int price; };
enum class LoadStatus { Ok, Missing, Corrupt, Incompatible };

constexpr float kInteractRange = 2.3f;
constexpr float kDayLength = 300.0f;      // seconds per in-game day

struct Player {
    float x = 50.5f, y = 42.5f;
    int facing = 0;                       // 0 down, 1 up, 2 left, 3 right
    float hp = 100, stamina = 100;
    int coins = 0;
    bool moving = false;
    float actionIdle = 0, invuln = 0, attackCd = 0, useCd = 0;
};

class Game {
public:
    Game();
    // --- lifecycle
    void newGame(uint32_t seed, const std::string& name = "Traveller");
    bool save(const std::string& path, std::string* err = nullptr) const;
    bool load(const std::string& path, std::string* err = nullptr);
    void update(float dt);

    // --- input intents
    void setMove(float dx, float dy) { moveX_ = dx; moveY_ = dy; }
    void walkTo(int tx, int ty);
    void cancelWalk() { walkPath_.clear(); walkIdx_ = 0; }
    void interactTile(int tx, int ty);      // approach (if needed) and use the object on the tile
    void interactNpc(int idx);
    bool interactNearest();                 // E key: nearest object/NPC in range
    bool attackNearest();
    bool attackAt(float wx, float wy);
    bool travelTo(int landmark);            // BFS over the landmark graph, then BFS over tiles
    bool goBack();                          // pop the backtrack stack and travel there
    void clearTarget() { target_.kind = 0; }

    // --- queries
    bool inRange(int tx, int ty) const;
    std::string describeTile(int tx, int ty, bool* usable = nullptr) const;
    int tileX() const { return (int)std::floor(p.x); }
    int tileY() const { return (int)std::floor(p.y); }
    bool nearWorkbench() const { return nearStation(Obj::Workbench); }
    bool nearStove() const { return nearStation(Obj::Stove); }
    bool nearStation(Obj o) const;
    bool hasBuff(int type) const;
    void applyBuff(int type, float sec);
    const ds::DynArray<Buff>& buffList() const { return buffs_; }
    FishPhase fishPhase() const { return fish_; }
    int fishX() const { return fishTx_; }
    int fishY() const { return fishTy_; }
    float fishTimer() const { return fishT_; }
    void interactWater(int tx, int ty);
    bool castLine(int tx, int ty);
    void reelIn();
    void cancelFishing();
    int currentLandmark() const { return curLm_; }
    float hour() const;
    float light() const;
    bool isNight() const { return light() < 0.5f; }
    void debugSetHour(float h) { dayTime_ = (h - 6.0f) / 24.0f * kDayLength; while (dayTime_ < 0) dayTime_ += kDayLength; }
    void debugForceBite() { fish_ = FishPhase::Bite; fishT_ = 5.0f; }
    void debugSetRain(bool r) { raining = r; weatherT_ = 9999.0f; }
    int level(int skill) const;
    void xpProgress(int skill, int* cur, int* need) const;
    int maxHp() const { return 100 + 5 * (level(SK_COMBAT) - 1); }
    int maxStamina() const { return 100 + 5 * (level(SK_EXPLORATION) - 1); }
    int axePower() const;
    int pickPower() const;
    int weaponPower() const;
    int armorDef() const;
    const Quest* currentQuest() const { return quests_.front(); }
    int questsDone() const { return questIndex_; }
    int questsTotal() const { return questTotal_; }
    std::string locationName() const;
    static bool isUsable(const ItemDef& d) { return d.heal > 0 || d.stamina > 0; }
    bool isDiscovered(int recipeId) const { return discovered.contains("r" + std::to_string(recipeId)); }
    bool canCraft(const Recipe& r, std::string* why = nullptr) const;
    int buyPrice(int item) const;           // 0 if the merchant does not sell it (binary search)
    int sellPrice(int item) const;
    std::string elderText() const;
    const ds::DynArray<Enemy>& enemyList() const { return enemies_; }
    const ds::DynArray<Npc>& npcs() const { return npcs_; }
    const ds::DynArray<int>& route() const { return route_; }
    const ds::DynArray<int>& bfsOrder() const { return bfsOrder_; }
    const ds::DynArray<int>& walkPath() const { return walkPath_; }
    int walkIndex() const { return walkIdx_; }
    bool hasTarget() const { return target_.kind != 0; }
    int targetX() const { return target_.x; }
    int targetY() const { return target_.y; }
    bool visited(int lm) const { return visited_[lm]; }
    float gameTime() const { return gameTime_; }
    Pending takePending() { Pending r = pending_; pending_ = Pending::None; return r; }
    bool popEvent(GameEvent& e) { return events.dequeue(e); }

    // --- actions
    void useItem(int item);                 // consume or equip
    void assignHotbar(int slot, int item);  // item 0 clears the slot; an item lives in one slot at most
    void useHotbar(int slot);
    void autoFillHotbar();
    void unequip(int slot);                 // slot index 0..3 (Slot - 1)
    bool discard(int item, int qty);
    CraftResult craft(int recipeId);
    ExperimentResult experiment(int a, int b, int c, std::string* msg);
    bool buy(int item, int qty);
    bool sell(int item, int qty);
    void restAtInn();
    void notify(const std::string& t, int kind = 0);
    void giveItemForTest(int item) { giveItem(item, 1, true); }   // used by tests to trigger first-obtain unlocks

    // --- public state (UI reads it directly)
    Catalog catalog;
    World world;
    Player p;
    Inventory inv;
    int equipped[4] = {0, 0, 0, 0};         // Axe, Pickaxe, Weapon, Armor
    int xp[SK_COUNT] = {0, 0, 0, 0, 0, 0};
    ds::HashTable<int> discovered;          // "r<recipeId>" -> 1
    ds::HashTable<int> seenItems;           // "i<itemId>" -> 1
    ds::Stack<int> backtrack;               // landmark history (LIFO)
    ds::Queue<RegenEvent> regen[3];         // pending resource regeneration, one FIFO per delay class
    ds::Queue<GrowEvent> growQ;             // crops advance one stage when their event is due (FIFO)
    int activeSeed = 0;                     // seed type used when planting
    ds::Queue<SpawnEvent> respawns;         // pending enemy respawns
    ds::Queue<Quest> quests_;               // quest chain: front is the active quest
    ds::Queue<Notice> notices;
    ds::Queue<GameEvent> events;
    ds::DynArray<FloatText> floats;
    bool chestOpened = false;
    int kills = 0;
    std::string playerName = "Traveller";
    double playSeconds = 0;
    long long lastSavedAt = 0;               // unix time from the loaded save
    int hotbar[6] = {0, 0, 0, 0, 0, 0};      // explicit hotbar assignments (item ids)
    LoadStatus lastLoadStatus = LoadStatus::Ok;
    bool raining = false;                    // weather (not saved; each session starts dry)
    long notifyCount = 0;                    // increments on every notification (used by dev logging)
    std::string lastNotice;

private:
    struct Target { int kind = 0; int x = 0, y = 0; };      // 1 tile, 2 npc
    HitResult tendPlot(int x, int y);
    void waterCell(int x, int y);
    void rebuildPlots();
    void catchFish();
    void spawnEnemy(int zone);
    void updateEnemies(float dt);
    void killEnemy(int idx);
    void damagePlayer(int dmg);
    void die();
    HitResult actOnTile(int x, int y);
    HitResult hitNode(int x, int y);
    void giveItem(int item, int qty, bool countsForQuests);
    void addXp(int skill, int amount);
    void discover(int recipeId, bool announce);
    void noteItem(int item);
    void checkUnlocks();
    void questEvent(QKind k, int target, int amount);
    void startQuest();
    void buildQuestList();
    void addFloat(float x, float y, const std::string& t, int kind);
    void emit(EvType t, float x, float y, int a = 0) { GameEvent e; e.t = t; e.x = x; e.y = y; e.a = a; events.enqueue(e); }
    bool moveEntity(float& x, float& y, float dx, float dy, float half) const;
    void followWalk(float dt, float speed);
    void updateWorldQueues();
    void updateLandmarks();
    void applyEquipStats();

    float weatherT_ = 150.0f, rainT_ = 0, fishT_ = 0;
    FishPhase fish_ = FishPhase::Idle; int fishTx_ = 0, fishTy_ = 0;
    ds::DynArray<Buff> buffs_;
    ds::DynArray<int> plotCells_;
    float moveX_ = 0, moveY_ = 0;
    float gameTime_ = 0, dayTime_ = 0;
    Target target_;
    ds::DynArray<int> walkPath_; int walkIdx_ = 0;
    ds::DynArray<int> route_, bfsOrder_;
    ds::DynArray<Enemy> enemies_;
    ds::DynArray<Npc> npcs_;
    ds::DynArray<Quest> questList_;
    int questIndex_ = 0, questTotal_ = 0;
    bool visited_[LM_COUNT];
    int curLm_ = LM_SQUARE;
    Pending pending_ = Pending::None;
    Rng rng_;
    friend struct GameTestAccess;
    friend class SaveIO;
};

const EnemyDef& enemyDef(int type);

}
