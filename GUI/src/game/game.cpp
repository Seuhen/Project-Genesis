#include "game.hpp"
#include "../ds/algo.hpp"
#include <algorithm>
#include <cstdio>

namespace gen {

static const EnemyDef kEnemies[2] = {
    {"Slime", 14, 4, 10, 2, 5, I_JELLY, 60, 1.5f, 5.0f},
    {"Wolf", 26, 8, 22, 4, 9, I_PELT, 70, 3.4f, 7.0f},
};
const EnemyDef& enemyDef(int t) { return kEnemies[t]; }

struct SpawnZone { int lm; int type; int count; };
static const SpawnZone kSpawn[] = {{LM_OAK, 0, 3}, {LM_MEADOW, 0, 3}, {LM_BERRY, 0, 2}, {LM_PINE, 1, 3}, {LM_MAHOGANY, 1, 3}, {LM_RUINS, 1, 2}};
static const int kSpawnCount = (int)(sizeof(kSpawn) / sizeof(kSpawn[0]));

// Merchant stock, sorted by item id so it can be searched with binary search.
static const ShopEntry kShop[] = {{I_BERRY_JAM, 14}, {I_CHAM_TEA, 26}, {I_LAV_SALVE, 30}, {I_BREAD, 12}, {I_BANDAGE, 18}, {I_TURNIP_SEED, 6}, {I_CARROT_SEED, 8}, {I_WHEAT_SEED, 6}};
static const int kShopCount = (int)(sizeof(kShop) / sizeof(kShop[0]));

Game::Game() : inv(&catalog), backtrack(16), rng_(1) {
    for (int i = 0; i < LM_COUNT; ++i) visited_[i] = false;
    buildQuestList();
}

void Game::buildQuestList() {
    questList_.clear();
    auto add = [&](const char* title, const char* hint, QKind k, int target, int need, int coins, int skill, int xpv) {
        Quest q; q.id = questList_.size() + 1; q.title = title; q.hint = hint; q.kind = k; q.target = target; q.need = need; q.coins = coins; q.skill = skill; q.xp = xpv;
        questList_.push_back(q);
    };
    add("Gather Pine", "Pine trees grow in the Pine Forest to the west. Click a tree to chop it. Bare hands work, just slowly.", QKind::Collect, I_PINE, 3, 10, SK_WOODCUTTING, 10);
    add("Break Some Stone", "Grey granite boulders sit in the Granite Quarry to the east. Click one to mine it.", QKind::Collect, I_GRANITE, 2, 10, SK_MINING, 10);
    add("Make a Hatchet", "Open the Workbench in the village square, craft a Granite Hatchet, then equip it in the Gear tab.", QKind::Craft, I_GRANITE_AXE, 1, 20, SK_CRAFTING, 15);
    add("Oak for the Village", "Oak Wood lies north of the village. Your hatchet chops much faster than bare hands.", QKind::Collect, I_OAK, 4, 15, SK_WOODCUTTING, 15);
    add("First Sale", "Sell three items to Bram at the market stall. Click him or press E nearby.", QKind::Sell, 0, 3, 20, SK_CRAFTING, 10);
    add("Berry Picking", "The Berry Glade is just west of the village. Berries restore stamina and make jam.", QKind::Collect, I_BERRIES, 4, 15, SK_HERBALISM, 15);
    add("Wild Herbs", "Chamomile and lavender grow in the Herb Meadow to the south. Try mixing herbs and berries in the Experiment tab.", QKind::Collect, I_CHAMOMILE, 3, 20, SK_HERBALISM, 20);
    add("Pest Control", "Slimes wander the oak wood and meadow. Click one, or press Space, to strike it.", QKind::Kill, 0, 3, 30, SK_COMBAT, 20);
    add("Into the Deep Woods", "The Mahogany Grove lies far to the south-east. Open the Map tab and click it to travel there.", QKind::Visit, LM_MAHOGANY, 1, 30, SK_EXPLORATION, 30);
    add("Hardwood", "Fell mahogany with your hatchet. It is tough: ordinary wood tools cannot cut it by hand.", QKind::Collect, I_MAHOGANY, 3, 40, SK_WOODCUTTING, 30);
    add("Secrets of the Ruins", "The Old Ruins stand far to the north-east. Open the chest inside.", QKind::Chest, 0, 1, 60, SK_EXPLORATION, 40);
    add("Green Thumb", "Craft a Watering Can at the Workbench (2 oak, 1 granite). Rain also waters crops.", QKind::Craft, I_WATERING_CAN, 1, 30, SK_CRAFTING, 15);
    add("Plant a Garden", "Buy seeds from Bram, plant them in the garden plots south of the plaza, water them and harvest 3 turnips.", QKind::Collect, I_TURNIP, 3, 50, SK_FARMING, 30);
    add("Home Cooking", "Grow wheat, then bake bread at the Cooking Stove next to the market stall.", QKind::Craft, I_BREAD, 1, 50, SK_CRAFTING, 30);
    add("Cast a Line", "Craft a Fishing Rod, stand near the lake and click the water. Click again the moment a fish bites.", QKind::Fish, 0, 3, 60, SK_FISHING, 40);
    questTotal_ = questList_.size();
}

void Game::startQuest() {
    Quest* q = quests_.front();
    if (!q) return;
    if (q->kind == QKind::Collect) { int have = inv.count(q->target); q->progress = have < q->need ? have : q->need; }
    if (q->progress >= q->need) questEvent(q->kind, q->target, 0);
}

void Game::questEvent(QKind k, int target, int amount) {
    Quest* q = quests_.front();
    if (!q || q->kind != k) return;
    if (k != QKind::Sell && k != QKind::Chest && q->target != target) return;
    q->progress += amount;
    if (q->progress < q->need) return;
    Quest done; quests_.dequeue(done);
    ++questIndex_;
    p.coins += done.coins;
    addXp(done.skill, done.xp);
    notify("Quest complete: " + done.title + "  (+" + std::to_string(done.coins) + " coins)", 1);
    emit(EvType::Discover, p.x, p.y, 1);
    if (!quests_.empty()) startQuest();
}

// ---------------- skills ----------------
int Game::level(int s) const { int L = 1; while (L < 10 && xp[s] >= 20 * (L + 1) * L) ++L; return L; }
void Game::xpProgress(int s, int* cur, int* need) const {
    int L = level(s);
    *cur = xp[s] - 20 * L * (L - 1); *need = 40 * L;
    if (L >= 10) *cur = *need;
}
void Game::addXp(int s, int amount) {
    int before = level(s);
    xp[s] += amount;
    int after = level(s);
    if (after > before) {
        notify(std::string(skillName(s)) + " reached level " + std::to_string(after) + "!", 1);
        emit(EvType::LevelUp, p.x, p.y, s);
        checkUnlocks();
    }
}

// ---------------- equipment stats ----------------
int Game::axePower() const { const ItemDef* d = catalog.item(equipped[0]); return d ? d->power : 1; }
int Game::pickPower() const { const ItemDef* d = catalog.item(equipped[1]); return d ? d->power : 1; }
int Game::weaponPower() const { const ItemDef* d = catalog.item(equipped[2]); return d ? d->power : 2; }
int Game::armorDef() const { const ItemDef* d = catalog.item(equipped[3]); return (d ? d->power : 0) + (hasBuff(BUFF_HARDY) ? 3 : 0); }

// ---------------- time ----------------
float Game::hour() const { float h = 6.0f + 24.0f * dayTime_ / kDayLength; return h >= 24 ? h - 24 : h; }
float Game::light() const {
    float h = hour();
    if (h >= 7 && h < 18) return 1.0f;
    if (h >= 18 && h < 20.5f) return 1.0f - 0.85f * (h - 18) / 2.5f;
    if (h >= 5 && h < 7) return 0.15f + 0.85f * (h - 5) / 2.0f;
    return 0.15f;
}

// ---------------- new game ----------------
void Game::newGame(uint32_t seed, const std::string& name) {
    playerName = name.empty() ? std::string("Traveller") : name;
    playSeconds = 0; lastSavedAt = 0;
    for (int i = 0; i < 6; ++i) hotbar[i] = 0;
    world.generate(seed);
    rng_ = Rng(seed * 7919U + 13U);
    p = Player();
    p.hp = 100; p.stamina = 100;
    inv.clear();
    for (int i = 0; i < 4; ++i) equipped[i] = 0;
    for (int i = 0; i < SK_COUNT; ++i) xp[i] = 0;
    discovered.clear(); seenItems.clear(); backtrack.clear();
    for (int c = 0; c < 3; ++c) regen[c].clear();
    respawns.clear(); notices.clear(); events.clear(); floats.clear(); enemies_.clear(); quests_.clear();
    raining = false; weatherT_ = 150.0f;
    chestOpened = false; kills = 0; questIndex_ = 0; target_.kind = 0; walkPath_.clear(); walkIdx_ = 0; route_.clear(); bfsOrder_.clear();
    gameTime_ = 0; dayTime_ = kDayLength * 2.0f / 24.0f;        // start at 08:00
    pending_ = Pending::None;
    for (int i = 0; i < LM_COUNT; ++i) visited_[i] = false;
    visited_[LM_SQUARE] = true; curLm_ = LM_SQUARE;
    npcs_.clear();
    Npc m; m.kind = 0; m.x = 56.5f; m.y = 40.5f; m.name = "Bram the Merchant"; npcs_.push_back(m);
    Npc e; e.kind = 1; e.x = 47.5f; e.y = 43.5f; e.name = "Elder Maren"; npcs_.push_back(e);
    for (int id = 1; id <= 4; ++id) discover(id, false);
    discover(16, false); discover(17, false);
    buffs_.clear(); fish_ = FishPhase::Idle; growQ.clear(); activeSeed = 0; rainT_ = 0; rebuildPlots();
    for (int i = 0; i < kSpawnCount; ++i) for (int k = 0; k < kSpawn[i].count; ++k) spawnEnemy(i);
    for (int i = questIndex_; i < questList_.size(); ++i) quests_.enqueue(questList_[i]);
    startQuest();
    notify("Welcome to Genesis! Click trees, rocks and plants to gather. Press Tab for your menu.", 0);
}

void Game::notify(const std::string& t, int kind) {
    Notice n; n.text = t; n.ttl = 5.0f; n.kind = kind;
    ++notifyCount; lastNotice = t;
    notices.enqueue(n);
    Notice drop;
    while (notices.size() > 6) notices.dequeue(drop);
}
void Game::addFloat(float x, float y, const std::string& t, int kind) {
    FloatText f; f.x = x; f.y = y; f.text = t; f.ttl = 1.3f; f.kind = kind;
    if (floats.size() > 40) floats.removeAt(0);
    floats.push_back(f);
}

// ---------------- recipes / items ----------------
void Game::discover(int id, bool announce) {
    std::string key = "r" + std::to_string(id);
    if (discovered.contains(key)) return;
    discovered.put(key, 1);
    if (announce) {
        const Recipe* r = catalog.recipe(id);
        if (r) notify("New recipe discovered: " + r->name, 1);
        emit(EvType::Discover, p.x, p.y, 0);
    }
}
void Game::checkUnlocks() {
    ds::DynArray<int> toDiscover;
    catalog.recipes.inorder([&](int id, const Recipe& r) {
        if (isDiscovered(id)) return;
        if (r.unlock == Unlock::OnSkill && level(r.arg1) >= r.arg2) toDiscover.push_back(id);
        else if (r.unlock == Unlock::OnItem && seenItems.contains("i" + std::to_string(r.arg1))) toDiscover.push_back(id);
    });
    for (int i = 0; i < toDiscover.size(); ++i) discover(toDiscover[i], true);
}
void Game::noteItem(int item) {
    std::string k = "i" + std::to_string(item);
    if (seenItems.contains(k)) return;
    seenItems.put(k, 1);
    const ItemDef* d = catalog.item(item);
    if (d && isUsable(*d)) {
        bool placed = false; for (int i = 0; i < 6; ++i) if (hotbar[i] == item) placed = true;
        if (!placed) for (int i = 0; i < 6; ++i) if (!hotbar[i]) { hotbar[i] = item; break; }
    }
    checkUnlocks();
}
void Game::giveItem(int item, int qty, bool counts) {
    int left = inv.add(item, qty);
    int got = qty - left;
    if (got > 0) {
        noteItem(item);
        if (counts) questEvent(QKind::Collect, item, got);
    }
    if (left > 0) notify("Bag full: lost " + std::to_string(left) + " " + catalog.item(item)->name, 2);
}

bool Game::canCraft(const Recipe& r, std::string* why) const {
    if (!isDiscovered(r.id)) { if (why) *why = "Recipe not discovered yet."; return false; }
    if (r.needsBench && !nearWorkbench()) { if (why) *why = "Stand next to a Workbench to craft this."; return false; }
    if (r.needsStove && !nearStove()) { if (why) *why = "Stand next to a Cooking Stove to cook this."; return false; }
    for (int i = 0; i < r.nIng; ++i) if (inv.count(r.ing[i].item) < r.ing[i].qty) { if (why) *why = "Missing materials."; return false; }
    return true;
}
bool Game::nearStation(Obj o) const {
    for (int dy = -4; dy <= 4; ++dy) for (int dx = -4; dx <= 4; ++dx) {
        int x = tileX() + dx, y = tileY() + dy;
        if (world.inBounds(x, y) && world.obj(x, y).type == o) return true;
    }
    return false;
}
bool Game::hasBuff(int type) const { for (int i = 0; i < buffs_.size(); ++i) if (buffs_[i].type == type && buffs_[i].t > 0) return true; return false; }
void Game::applyBuff(int type, float sec) {
    for (int i = 0; i < buffs_.size(); ++i) if (buffs_[i].type == type) { if (buffs_[i].t < sec) buffs_[i].t = sec; return; }
    Buff b; b.type = type; b.t = sec; buffs_.push_back(b);
}

CraftResult Game::craft(int recipeId) {
    const Recipe* r = catalog.recipe(recipeId);
    if (!r || !isDiscovered(recipeId)) return CraftResult::Unknown;
    if (r->needsBench && !nearWorkbench()) { notify("You need to be at a Workbench.", 2); return CraftResult::NoBench; }
    if (r->needsStove && !nearStove()) { notify("You need to be at a Cooking Stove.", 2); return CraftResult::NoBench; }
    for (int i = 0; i < r->nIng; ++i) if (inv.count(r->ing[i].item) < r->ing[i].qty) { notify("Missing materials for " + r->name + ".", 2); return CraftResult::Missing; }
    int outQty = r->outQty;
    const ItemDef* od = catalog.item(r->out);
    if (od && od->cat == Cat::Consumable && rng_.f() < 0.04f * (level(SK_CRAFTING) - 1)) outQty += 1;
    // Transaction: remove ingredients, try to add result, roll back if it does not fit.
    for (int i = 0; i < r->nIng; ++i) inv.remove(r->ing[i].item, r->ing[i].qty);
    if (!inv.canAdd(r->out, outQty)) {
        for (int i = 0; i < r->nIng; ++i) inv.add(r->ing[i].item, r->ing[i].qty);
        notify("Your bag is full.", 2);
        return CraftResult::NoRoom;
    }
    inv.add(r->out, outQty);
    noteItem(r->out);
    notify("Crafted " + std::to_string(outQty) + "x " + r->name + ".", 1);
    emit(EvType::Craft, p.x, p.y, r->out);
    addXp(SK_CRAFTING, 10 + 3 * r->nIng);
    questEvent(QKind::Craft, r->out, outQty);
    return CraftResult::Ok;
}

ExperimentResult Game::experiment(int a, int b, int c, std::string* msg) {
    int v[3] = {a, b, c};
    int n = 0;
    for (int i = 0; i < 3; ++i) if (v[i]) ++n;
    std::string text;
    ExperimentResult res = ExperimentResult::Nothing;
    if (n < 2) { text = "Choose at least two different ingredients."; res = ExperimentResult::Invalid; }
    else if ((a && a == b) || (a && a == c) || (b && b == c)) { text = "Each slot needs a different ingredient."; res = ExperimentResult::Invalid; }
    else {
        bool owned = true;
        for (int i = 0; i < 3; ++i) if (v[i] && inv.count(v[i]) < 1) owned = false;
        if (!owned) { text = "You do not have all of those ingredients."; res = ExperimentResult::Missing; }
        else {
            int rid = catalog.matchCombo(a, b, c);
            if (rid) {
                const Recipe* r = catalog.recipe(rid);
                if (isDiscovered(rid)) { text = "You already know how to make " + r->name + "."; res = ExperimentResult::AlreadyKnown; }
                else { discover(rid, true); addXp(SK_CRAFTING, 15); text = "Success! You discovered " + r->name + "."; res = ExperimentResult::Discovered; }
            } else {
                bool close = false;
                catalog.recipes.inorder([&](int id, const Recipe& r) {
                    if (r.unlock != Unlock::Experiment || isDiscovered(id)) return;
                    int overlap = 0;
                    for (int i = 0; i < r.nIng; ++i) for (int j = 0; j < 3; ++j) if (v[j] && v[j] == r.ing[i].item) ++overlap;
                    if (overlap >= 2) close = true;
                });
                if (close) { text = "Something stirs... you are close. Try a different third ingredient."; res = ExperimentResult::Close; }
                else { text = "Nothing happens. Check the journal clues for ideas."; res = ExperimentResult::Nothing; }
            }
        }
    }
    if (msg) *msg = text;
    return res;
}

int Game::buyPrice(int item) const {
    int i = ds::binarySearch(kShop, kShopCount, item, [](const ShopEntry& e, int key) { return e.item < key ? -1 : (e.item > key ? 1 : 0); });
    return i < 0 ? 0 : kShop[i].price;
}
int Game::sellPrice(int item) const { const ItemDef* d = catalog.item(item); return d ? d->value : 0; }

bool Game::buy(int item, int qty) {
    int price = buyPrice(item);
    if (!price || qty <= 0) return false;
    if (p.coins < price * qty) { notify("Not enough coins.", 2); return false; }
    if (!inv.canAdd(item, qty)) { notify("Your bag is full.", 2); return false; }
    p.coins -= price * qty; inv.add(item, qty); noteItem(item);
    emit(EvType::Sell, p.x, p.y, 0);
    return true;
}
bool Game::sell(int item, int qty) {
    int price = sellPrice(item);
    if (qty <= 0 || price <= 0 || inv.count(item) < qty) return false;
    inv.remove(item, qty);
    p.coins += price * qty;
    addFloat(p.x, p.y - 0.8f, "+" + std::to_string(price * qty) + " coins", 1);
    emit(EvType::Sell, p.x, p.y, 1);
    questEvent(QKind::Sell, 0, qty);
    return true;
}

void Game::useItem(int item) {
    const ItemDef* d = catalog.item(item);
    if (!d || inv.count(item) < 1) return;
    if (d->tag == Tag::Seed) { activeSeed = item; notify("Selected " + d->name + " for planting. Click an empty garden plot.", 1); return; }
    if (isUsable(*d)) {
        bool needHp = d->heal > 0 && p.hp < maxHp(), needSt = d->stamina > 0 && p.stamina < maxStamina();
        if (!needHp && !needSt && !d->buff) { notify("You do not need that right now.", 0); return; }
        inv.remove(item, 1);
        p.hp = std::min((float)maxHp(), p.hp + d->heal);
        p.stamina = std::min((float)maxStamina(), p.stamina + d->stamina);
        if (d->buff) { applyBuff(d->buff, (float)d->buffSec); notify(std::string("Well fed: ") + (d->buff == BUFF_HARDY ? "Hardy (+3 defence)" : (d->buff == BUFF_ENERGETIC ? "Energetic (fast stamina)" : "Forager (bonus drops)")), 1); }
        else notify(std::string(d->cat == Cat::Consumable ? "Used " : "Ate ") + d->name + ".", 1);
        emit(EvType::Heal, p.x, p.y, item);
        return;
    }
    if (d->slot != Slot::None) {
        int s = (int)d->slot - 1;
        int old = equipped[s];
        inv.remove(item, 1);
        equipped[s] = item;
        if (old) inv.add(old, 1);
        notify("Equipped " + d->name + ".", 1);
        return;
    }
    notify(d->name + " is a crafting material.", 0);
}
void Game::unequip(int slot) {
    if (slot < 0 || slot > 3 || !equipped[slot]) return;
    if (!inv.canAdd(equipped[slot], 1)) { notify("Your bag is full.", 2); return; }
    inv.add(equipped[slot], 1); equipped[slot] = 0;
}
bool Game::discard(int item, int qty) { return inv.remove(item, qty); }

void Game::assignHotbar(int slot, int item) {
    if (slot < 0 || slot > 5) return;
    if (item && !catalog.item(item)) return;
    if (item) for (int i = 0; i < 6; ++i) if (hotbar[i] == item) hotbar[i] = 0;
    hotbar[slot] = item;
}
void Game::useHotbar(int slot) {
    if (slot < 0 || slot > 5) return;
    int item = hotbar[slot];
    if (!item) { notify("Empty hotbar slot. Open your Bag, pick an item and click a hotbar slot to assign it.", 0); return; }
    const ItemDef* d = catalog.item(item);
    if (inv.count(item) < 1) {
        bool worn = false; for (int i = 0; i < 4; ++i) if (equipped[i] == item) worn = true;
        notify(worn ? d->name + " is already equipped." : "You have no " + d->name + " left.", 0);
        return;
    }
    useItem(item);
}
void Game::autoFillHotbar() {
    for (auto* q = inv.list().head(); q; q = q->next) {
        const ItemDef* d = catalog.item(q->value.item);
        if (!d || !isUsable(*d)) continue;
        bool placed = false; for (int i = 0; i < 6; ++i) if (hotbar[i] == d->id) placed = true;
        if (placed) continue;
        for (int i = 0; i < 6; ++i) if (!hotbar[i]) { hotbar[i] = d->id; break; }
    }
}
std::string Game::locationName() const {
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < world.landmarks.size(); ++i) {
        const Landmark& L = world.landmarks[i];
        float dx = L.x - p.x, dy = L.y - p.y, d = std::sqrt(dx * dx + dy * dy);
        if (d <= L.radius + 3 && d < bd) { bd = d; best = i; }
    }
    if (best >= 0) return world.landmarks[best].name;
    return "Near " + world.landmarks[world.nearestLandmark(p.x, p.y)].name;
}

void Game::restAtInn() {
    p.hp = (float)maxHp(); p.stamina = (float)maxStamina();
    dayTime_ = 0;       // 06:00
    notify("You rest at the inn and wake at dawn. Game saved.", 1);
    emit(EvType::Rest, p.x, p.y, 0);
}

// ---------------- movement ----------------
bool Game::moveEntity(float& x, float& y, float dx, float dy, float half) const {
    bool moved = false;
    if (world.boxFree(x + dx, y, half)) { x += dx; moved = true; }
    if (world.boxFree(x, y + dy, half)) { y += dy; moved = true; }
    return moved;
}
void Game::walkTo(int tx, int ty) {
    target_.kind = 0;
    if (world.solid(tx, ty)) { notify("You cannot walk there.", 2); return; }
    ds::DynArray<int> path;
    if (!world.findPath(tileX(), tileY(), tx, ty, path, false)) { notify("No path found.", 2); return; }
    walkPath_ = path; walkIdx_ = 0;
}
void Game::followWalk(float dt, float speed) {
    if (walkIdx_ >= walkPath_.size()) { walkPath_.clear(); walkIdx_ = 0; return; }
    int t = walkPath_[walkIdx_];
    float wx = (t % kWorldW) + 0.5f, wy = (t / kWorldW) + 0.5f;
    float dx = wx - p.x, dy = wy - p.y, d = std::sqrt(dx * dx + dy * dy), step = speed * dt;
    if (d <= step) { p.x = wx; p.y = wy; ++walkIdx_; if (walkIdx_ >= walkPath_.size()) { walkPath_.clear(); walkIdx_ = 0; } }
    else { moveEntity(p.x, p.y, dx / d * step, dy / d * step, 0.3f); }
    if (std::fabs(dx) > std::fabs(dy)) p.facing = dx > 0 ? 3 : 2; else p.facing = dy > 0 ? 0 : 1;
    p.moving = true;
}

bool Game::inRange(int tx, int ty) const {
    float dx = tx + 0.5f - p.x, dy = ty + 0.5f - p.y;
    return dx * dx + dy * dy <= kInteractRange * kInteractRange;
}

std::string Game::describeTile(int tx, int ty, bool* usable) const {
    if (usable) *usable = false;
    if (!world.inBounds(tx, ty)) return "";
    const ObjCell& c = world.obj(tx, ty);
    if (c.type == Obj::None && world.tile(tx, ty) == Tile::Water) {
        bool rod = inv.count(I_FISHING_ROD) > 0;
        float dx = tx + 0.5f - p.x, dy = ty + 0.5f - p.y;
        if (usable) *usable = rod && dx * dx + dy * dy <= 5.5f * 5.5f;
        return rod ? "Fish here" : "Water (craft a Fishing Rod to fish)";
    }
    if (c.type == Obj::None) return "";
    if (c.type == Obj::Plot) {
        bool ok = inRange(tx, ty); if (usable) *usable = ok;
        if (!c.variant) return "Plant seeds in this plot";
        if (plotStage(c) >= 3) return "Harvest crop";
        return plotWet(c) ? "Crop growing (" + std::to_string(plotStage(c)) + "/3)" : "Water this crop";
    }
    const NodeInfo* n = nodeInfo(c.type);
    bool ok = inRange(tx, ty);
    if (c.depleted) return std::string(n->name) + (c.type == Obj::Chest ? " (empty)" : " (regrowing)");
    if (usable) *usable = ok;
    std::string s = std::string(n->verb) + " " + n->name;
    if (n->skill >= 0 && n->hardness > 1) {
        int power = n->skill == SK_WOODCUTTING ? axePower() : (n->skill == SK_MINING ? pickPower() : 1);
        if (power < n->hardness) s += "  (needs a better tool)";
    }
    return s;
}

// ---------------- interaction ----------------
void Game::interactTile(int tx, int ty) {
    if (!world.inBounds(tx, ty)) return;
    const ObjCell& c = world.obj(tx, ty);
    if (c.type == Obj::None || c.depleted) return;
    if (target_.kind == 1 && target_.x == tx && target_.y == ty) return;
    target_.kind = 1; target_.x = tx; target_.y = ty;
    cancelWalk();
}
void Game::interactNpc(int idx) {
    if (idx < 0 || idx >= npcs_.size()) return;
    target_.kind = 2; target_.x = idx; target_.y = 0;
    cancelWalk();
}
bool Game::interactNearest() {
    float best = kInteractRange * kInteractRange; int bx = -1, by = -1, bn = -1;
    for (int dy = -3; dy <= 3; ++dy) for (int dx = -3; dx <= 3; ++dx) {
        int x = tileX() + dx, y = tileY() + dy;
        if (!world.inBounds(x, y)) continue;
        const ObjCell& c = world.obj(x, y);
        if (c.type == Obj::None || c.depleted) continue;
        float ddx = x + 0.5f - p.x, ddy = y + 0.5f - p.y, d = ddx * ddx + ddy * ddy;
        if (d < best) { best = d; bx = x; by = y; bn = -1; }
    }
    for (int i = 0; i < npcs_.size(); ++i) {
        float ddx = npcs_[i].x - p.x, ddy = npcs_[i].y - p.y, d = ddx * ddx + ddy * ddy;
        if (d < best) { best = d; bn = i; bx = -1; }
    }
    if (bn >= 0) { interactNpc(bn); return true; }
    if (bx >= 0) { interactTile(bx, by); return true; }
    return false;
}

HitResult Game::actOnTile(int x, int y) {
    ObjCell& c = world.obj(x, y);
    switch (c.type) {
        case Obj::Workbench: case Obj::Stove: pending_ = Pending::Craft; return HitResult::Ok;
        case Obj::Plot: return tendPlot(x, y);
        case Obj::Stall: pending_ = Pending::Trade; return HitResult::Ok;
        case Obj::Inn: pending_ = Pending::Rest; return HitResult::Ok;
        case Obj::Well: notify("A deep, clear well. The village has never run dry.", 0); return HitResult::Ok;
        case Obj::Chest: {
            if (c.depleted) return HitResult::NoTarget;
            c.depleted = true; chestOpened = true;
            p.coins += 75;
            giveItem(I_TONIC, 2, false);
            giveItem(I_LAVENDER, 3, false);
            addXp(SK_EXPLORATION, 40);
            notify("You opened the chest: 75 coins, 2 Hearty Tonics and lavender!", 1);
            emit(EvType::Chest, x + 0.5f, y + 0.5f);
            questEvent(QKind::Chest, 0, 1);
            return HitResult::Ok;
        }
        default: return hitNode(x, y);
    }
}

HitResult Game::hitNode(int x, int y) {
    ObjCell& c = world.obj(x, y);
    const NodeInfo* n = nodeInfo(c.type);
    if (c.depleted || n->skill < 0) return HitResult::NoTarget;
    if (p.useCd > 0) return HitResult::Cooldown;
    int power = n->skill == SK_WOODCUTTING ? axePower() : (n->skill == SK_MINING ? pickPower() : 1);
    if (power < n->hardness) {
        notify(std::string(n->name) + " is too tough. Craft a better " + (n->skill == SK_WOODCUTTING ? "hatchet." : "pickaxe."), 2);
        return HitResult::NeedTool;
    }
    if (p.stamina < n->staminaCost) { notify("Too tired. Eat something or wait to recover.", 2); return HitResult::Tired; }
    if (!inv.canAdd(n->item, 1)) { notify("Your bag is full!", 2); return HitResult::Full; }
    p.stamina -= n->staminaCost; p.actionIdle = 0;
    p.useCd = n->skill == SK_HERBALISM ? 0.3f : 0.42f;
    int lvl = level(n->skill);
    int bonus = n->skill == SK_HERBALISM ? 0 : lvl / 3;
    c.hp = (int8_t)(c.hp - (power + bonus));
    addXp(n->skill, n->skill == SK_HERBALISM ? 3 : 2);
    emit(EvType::Hit, x + 0.5f, y + 0.5f, (int)c.type);
    if (c.hp > 0) return HitResult::Ok;

    int yield = n->baseYield + (n->yieldVar ? rng_.range(0, n->yieldVar) : 0);
    if (n->skill != SK_HERBALISM && power >= 3) yield += 1;
    if (rng_.f() < 0.06f * (lvl - 1) + (hasBuff(BUFF_FORAGER) ? 0.15f : 0.0f)) yield += 1;
    if (!inv.canAdd(n->item, yield)) { c.hp = 1; notify("Your bag is too full to collect this.", 2); return HitResult::Full; }
    c.depleted = true; c.hp = 0;
    RegenEvent ev; ev.x = x; ev.y = y; ev.due = gameTime_ + n->regenSec;
    regen[n->regenClass].enqueue(ev);
    giveItem(n->item, yield, true);
    addXp(n->skill, 6 + 3 * n->hardness);
    addFloat(x + 0.5f, y - 0.2f, "+" + std::to_string(yield) + " " + catalog.item(n->item)->name, 1);
    emit(EvType::Break, x + 0.5f, y + 0.5f, (int)c.type);
    return HitResult::Ok;
}

// ---------------- farming ----------------
void Game::rebuildPlots() {
    plotCells_.clear();
    for (int y = 0; y < kWorldH; ++y) for (int x = 0; x < kWorldW; ++x) if (world.obj(x, y).type == Obj::Plot) plotCells_.push_back(packTile(x, y));
}
static const float kGrowSec = 40.0f;
void Game::waterCell(int x, int y) {
    ObjCell& c = world.obj(x, y);
    c.hp = (int8_t)(c.hp | 4);
    GrowEvent e; e.x = x; e.y = y; e.due = gameTime_ + kGrowSec;
    growQ.enqueue(e);
}
HitResult Game::tendPlot(int x, int y) {
    ObjCell& c = world.obj(x, y);
    int stage = plotStage(c);
    if (c.variant == 0) {
        int seed = activeSeed;
        if (!seed || inv.count(seed) < 1) {
            seed = 0;
            static const int seeds[3] = {I_TURNIP_SEED, I_CARROT_SEED, I_WHEAT_SEED};
            for (int i = 0; i < 3; ++i) if (inv.count(seeds[i]) > 0) { seed = seeds[i]; break; }
        }
        if (!seed) { notify("You need seeds. Bram sells them at the market stall.", 2); return HitResult::NoTarget; }
        inv.remove(seed, 1);
        c.variant = (uint8_t)(seed == I_TURNIP_SEED ? 1 : (seed == I_CARROT_SEED ? 2 : 3)); c.hp = 0;
        notify("Planted " + catalog.item(seed)->name + ". Water it to make it grow.", 1);
        addXp(SK_FARMING, 3); emit(EvType::Hit, x + 0.5f, y + 0.5f, (int)Obj::None);
        if (raining) waterCell(x, y);
        return HitResult::Ok;
    }
    if (stage >= 3) {
        int crop = c.variant == 1 ? I_TURNIP : (c.variant == 2 ? I_CARROT : I_WHEAT);
        int seed = c.variant == 1 ? I_TURNIP_SEED : (c.variant == 2 ? I_CARROT_SEED : I_WHEAT_SEED);
        int lvl = level(SK_FARMING);
        int yield = 2 + rng_.range(0, 1);
        if (rng_.f() < 0.08f * (lvl - 1) + (hasBuff(BUFF_FORAGER) ? 0.15f : 0.0f)) yield += 1;
        if (!inv.canAdd(crop, yield)) { notify("Your bag is full!", 2); return HitResult::Full; }
        giveItem(crop, yield, true);
        if (rng_.f() < 0.6f && inv.canAdd(seed, 1)) giveItem(seed, 1, false);
        addFloat(x + 0.5f, y - 0.2f, "+" + std::to_string(yield) + " " + catalog.item(crop)->name, 1);
        addXp(SK_FARMING, 10);
        emit(EvType::Break, x + 0.5f, y + 0.5f, (int)Obj::Chamomile);
        c.variant = 0; c.hp = 0;
        return HitResult::Ok;
    }
    if (!plotWet(c)) {
        if (inv.count(I_WATERING_CAN) < 1) { notify("This crop needs water. Craft a Watering Can at the Workbench, or wait for rain.", 2); return HitResult::NoTarget; }
        waterCell(x, y); addXp(SK_FARMING, 1);
        emit(EvType::Heal, x + 0.5f, y + 0.3f, 0);
        notify("Watered. It will grow a stage soon.", 0);
        return HitResult::Ok;
    }
    notify("Growing: stage " + std::to_string(stage) + " of 3. Come back later.", 0);
    return HitResult::Ok;
}

// ---------------- fishing ----------------
void Game::interactWater(int tx, int ty) {
    if (!world.inBounds(tx, ty) || world.tile(tx, ty) != Tile::Water) return;
    target_.kind = 3; target_.x = tx; target_.y = ty; cancelWalk();
}
bool Game::castLine(int tx, int ty) {
    if (inv.count(I_FISHING_ROD) < 1) { notify("You need a Fishing Rod. Craft one at the Workbench.", 2); return false; }
    float dx = tx + 0.5f - p.x, dy = ty + 0.5f - p.y;
    if (dx * dx + dy * dy > 5.5f * 5.5f) { notify("Too far from the water.", 2); return false; }
    if (p.stamina < 2) { notify("Too tired to fish.", 2); return false; }
    p.stamina -= 2; p.actionIdle = 0;
    cancelWalk();
    fish_ = FishPhase::Waiting; fishTx_ = tx; fishTy_ = ty;
    fishT_ = (2.0f + rng_.f() * 3.5f) * (1.0f - 0.05f * (level(SK_FISHING) - 1));
    if (std::fabs(dx) > std::fabs(dy)) p.facing = dx > 0 ? 3 : 2; else p.facing = dy > 0 ? 0 : 1;
    notify("You cast your line... wait for a bite.", 0);
    emit(EvType::Hit, tx + 0.5f, ty + 0.5f, 0);
    return true;
}
void Game::cancelFishing() { fish_ = FishPhase::Idle; }
void Game::catchFish() {
    int lvl = level(SK_FISHING);
    float rare = 0.03f + (isNight() ? 0.06f : 0.0f) + (raining ? 0.05f : 0.0f) + 0.01f * (lvl - 1);
    float trout = 0.30f + 0.02f * (lvl - 1);
    float r = rng_.f();
    int fish = r < rare ? I_GOLDEN_CARP : (r < rare + trout ? I_TROUT : I_MINNOW);
    fish_ = FishPhase::Idle;
    if (!inv.canAdd(fish, 1)) { notify("Your bag is full: the fish slipped away.", 2); return; }
    giveItem(fish, 1, true);
    questEvent(QKind::Fish, 0, 1);
    addXp(SK_FISHING, fish == I_GOLDEN_CARP ? 40 : (fish == I_TROUT ? 12 : 6));
    notify("You caught a " + catalog.item(fish)->name + "!", 1);
    addFloat(fishTx_ + 0.5f, fishTy_ - 0.3f, "+1 " + catalog.item(fish)->name, 1);
    emit(fish == I_GOLDEN_CARP ? EvType::Chest : EvType::Break, fishTx_ + 0.5f, fishTy_ + 0.5f, 0);
}
void Game::reelIn() {
    if (fish_ == FishPhase::Waiting) { fish_ = FishPhase::Idle; notify("Too early! You scared the fish away.", 2); }
    else if (fish_ == FishPhase::Bite) catchFish();
}

// ---------------- travel via landmark graph ----------------
bool Game::travelTo(int lm) {
    if (lm < 0 || lm >= LM_COUNT) return false;
    int from = world.nearestLandmark(p.x, p.y);
    if (!world.graph.bfs(from, lm, route_, &bfsOrder_)) { notify("No known route.", 2); return false; }
    ds::DynArray<int> full;
    int cx = tileX(), cy = tileY();
    for (int i = 1; i < route_.size(); ++i) {
        const Landmark& L = world.landmarks[route_[i]];
        ds::DynArray<int> seg;
        if (!world.findPath(cx, cy, L.x, L.y, seg, false)) { notify("The way is blocked.", 2); return false; }
        for (int k = (full.size() ? 1 : 0); k < seg.size(); ++k) full.push_back(seg[k]);
        cx = L.x; cy = L.y;
    }
    if (route_.size() == 1) {
        const Landmark& L = world.landmarks[lm];
        if (!world.findPath(cx, cy, L.x, L.y, full, false)) return false;
    }
    target_.kind = 0; walkPath_ = full; walkIdx_ = 0;
    return true;
}
bool Game::goBack() {
    int lm = 0;
    if (!backtrack.pop(lm)) { notify("Nowhere to go back to.", 0); return false; }
    int keep = curLm_;
    bool ok = travelTo(lm);
    // travelling sets curLm_ later; avoid immediately re-pushing the place we are leaving twice
    (void)keep;
    return ok;
}
void Game::updateLandmarks() {
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < world.landmarks.size(); ++i) {
        const Landmark& L = world.landmarks[i];
        float dx = L.x - p.x, dy = L.y - p.y, d = std::sqrt(dx * dx + dy * dy);
        if (d <= L.radius && d < bd) { bd = d; best = i; }
    }
    if (best < 0) return;
    if (!visited_[best]) {
        visited_[best] = true;
        notify("Discovered: " + world.landmarks[best].name, 1);
        addXp(SK_EXPLORATION, best < 4 ? 5 : 25);
        emit(EvType::Discover, p.x, p.y, 2);
        questEvent(QKind::Visit, best, 1);
    }
    if (best != curLm_) { backtrack.push(curLm_); curLm_ = best; }
}

// ---------------- enemies ----------------
void Game::spawnEnemy(int zone) {
    const SpawnZone& z = kSpawn[zone];
    const Landmark& L = world.landmarks[z.lm];
    for (int tries = 0; tries < 40; ++tries) {
        float ang = rng_.f() * 6.2831f, rad = std::sqrt(rng_.f()) * L.radius * 0.85f;
        int x = (int)std::floor(L.x + std::cos(ang) * rad), y = (int)std::floor(L.y + std::sin(ang) * rad);
        if (!world.inBounds(x, y) || world.solid(x, y)) continue;
        if (std::abs(x - L.x) <= 3 && std::abs(y - L.y) <= 3) continue;
        float dx = x + 0.5f - p.x, dy = y + 0.5f - p.y;
        if (dx * dx + dy * dy < 36.0f) continue;
        Enemy e; e.type = z.type; e.x = e.hx = e.wx = x + 0.5f; e.y = e.hy = e.wy = y + 0.5f; e.hp = kEnemies[z.type].hp; e.zone = zone;
        e.wanderT = rng_.f() * 2.0f;
        enemies_.push_back(e);
        return;
    }
}
void Game::updateEnemies(float dt) {
    float aggroMul = isNight() ? 1.35f : 1.0f;
    for (int i = 0; i < enemies_.size(); ++i) {
        Enemy& e = enemies_[i];
        const EnemyDef& d = kEnemies[e.type];
        e.atkCd -= dt; e.hurt -= dt;
        float dx = p.x - e.x, dy = p.y - e.y, dist = std::sqrt(dx * dx + dy * dy);
        float hdx = e.x - e.hx, hdy = e.y - e.hy, home = std::sqrt(hdx * hdx + hdy * hdy);
        float tx, ty, speed;
        if (dist < d.aggro * aggroMul && home < 16.0f) { tx = p.x; ty = p.y; speed = d.speed; }
        else {
            e.wanderT -= dt;
            if (e.wanderT <= 0) {
                e.wanderT = 1.5f + rng_.f() * 3.0f;
                e.wx = e.hx + (rng_.f() - 0.5f) * 8.0f; e.wy = e.hy + (rng_.f() - 0.5f) * 8.0f;
            }
            tx = e.wx; ty = e.wy; speed = d.speed * 0.4f;
            if (home > 10.0f) { tx = e.hx; ty = e.hy; speed = d.speed * 0.8f; }
        }
        float vx = tx - e.x, vy = ty - e.y, vd = std::sqrt(vx * vx + vy * vy);
        if (vd > 0.35f && !(speed == d.speed && dist < 0.75f)) {
            float step = speed * dt;
            if (!moveEntity(e.x, e.y, vx / vd * step, vy / vd * step, 0.3f)) { e.wanderT = 0; }
            if (std::fabs(vx) > std::fabs(vy)) e.facing = vx > 0 ? 3 : 2; else e.facing = vy > 0 ? 0 : 1;
        }
        if (dist < 0.9f && e.atkCd <= 0 && p.invuln <= 0) { e.atkCd = 1.2f; damagePlayer(d.dmg); }
    }
}
void Game::damagePlayer(int dmg) {
    int real = dmg - armorDef(); if (real < 1) real = 1;
    p.hp -= real; p.invuln = 0.6f;
    addFloat(p.x, p.y - 0.8f, "-" + std::to_string(real), 2);
    emit(EvType::Hurt, p.x, p.y, real);
    if (p.hp <= 0) die();
}
void Game::die() {
    int lost = p.coins / 10;
    p.coins -= lost;
    p.hp = (float)maxHp(); p.stamina = (float)maxStamina();
    p.x = 50.5f; p.y = 43.5f; target_.kind = 0; cancelWalk();
    notify("You were knocked out and woke up in the village" + (lost ? " (lost " + std::to_string(lost) + " coins)." : "."), 2);
}
bool Game::attackNearest() {
    int best = -1; float bd = 1.8f * 1.8f;
    for (int i = 0; i < enemies_.size(); ++i) {
        float dx = enemies_[i].x - p.x, dy = enemies_[i].y - p.y, d = dx * dx + dy * dy;
        if (d < bd) { bd = d; best = i; }
    }
    if (best < 0) return false;
    if (p.attackCd > 0) return true;
    Enemy& e = enemies_[best];
    int dmg = weaponPower() + (level(SK_COMBAT) - 1) / 2;
    p.attackCd = 0.5f; p.actionIdle = 0;
    float dx = e.x - p.x, dy = e.y - p.y;
    if (std::fabs(dx) > std::fabs(dy)) p.facing = dx > 0 ? 3 : 2; else p.facing = dy > 0 ? 0 : 1;
    e.hp -= dmg; e.hurt = 0.2f;
    float d = std::sqrt(dx * dx + dy * dy); if (d < 0.01f) d = 1;
    moveEntity(e.x, e.y, dx / d * 0.35f, dy / d * 0.35f, 0.3f);
    addFloat(e.x, e.y - 0.6f, std::to_string(dmg), 0);
    emit(EvType::EnemyHit, e.x, e.y, dmg);
    addXp(SK_COMBAT, 2);
    if (e.hp <= 0) killEnemy(best);
    return true;
}
bool Game::attackAt(float wx, float wy) {
    int best = -1; float bd = 0.8f * 0.8f;
    for (int i = 0; i < enemies_.size(); ++i) {
        float dx = enemies_[i].x - wx, dy = enemies_[i].y - wy, d = dx * dx + dy * dy;
        if (d < bd) { bd = d; best = i; }
    }
    if (best < 0) return false;
    float dx = enemies_[best].x - p.x, dy = enemies_[best].y - p.y;
    if (dx * dx + dy * dy > 1.8f * 1.8f) { notify("Too far away. Move closer to attack.", 0); return true; }
    attackNearest();
    return true;
}
void Game::killEnemy(int idx) {
    Enemy e = enemies_[idx];
    const EnemyDef& d = kEnemies[e.type];
    enemies_.swapRemove(idx);
    ++kills;
    int coins = rng_.range(d.coinsMin, d.coinsMax);
    p.coins += coins;
    addXp(SK_COMBAT, d.xp);
    addFloat(e.x, e.y - 0.4f, "+" + std::to_string(coins) + " coins", 1);
    if (rng_.range(1, 100) <= d.dropPct) { giveItem(d.dropItem, 1, true); addFloat(e.x, e.y - 1.0f, "+1 " + catalog.item(d.dropItem)->name, 1); }
    emit(EvType::EnemyDie, e.x, e.y, e.type);
    questEvent(QKind::Kill, e.type, 1);
    SpawnEvent s; s.zone = e.zone; s.due = gameTime_ + 45.0f;
    respawns.enqueue(s);
}

void Game::updateWorldQueues() {
    for (int c = 0; c < 3; ++c) {
        while (true) {
            RegenEvent* f = regen[c].front();
            if (!f || f->due > gameTime_) break;
            RegenEvent ev; regen[c].dequeue(ev);
            ObjCell& o = world.obj(ev.x, ev.y);
            if (o.type != Obj::None) { o.depleted = false; o.hp = (int8_t)nodeInfo(o.type)->maxHp; }
        }
    }
    while (true) {
        SpawnEvent* f = respawns.front();
        if (!f || f->due > gameTime_) break;
        SpawnEvent ev; respawns.dequeue(ev);
        spawnEnemy(ev.zone);
    }
}

std::string Game::elderText() const {
    const Quest* q = currentQuest();
    std::string s = "Welcome, traveller. This land gives freely to those who work it. ";
    if (q) s += "\n\nYour next task: " + q->title + ".\n" + q->hint;
    else s += "\n\nYou have done everything I can ask of you. Explore, craft, and grow stronger.";
    s += "\n\nTip: whatever you do often, you grow better at. Chop to become a woodcutter, fight to become a warrior.";
    return s;
}

// ---------------- main update ----------------
void Game::update(float dt) {
    if (dt > 0.1f) dt = 0.1f;
    playSeconds += dt;
    gameTime_ += dt;
    dayTime_ += dt; if (dayTime_ >= kDayLength) dayTime_ -= kDayLength;
    if (p.invuln > 0) p.invuln -= dt;
    if (p.useCd > 0) p.useCd -= dt;
    if (p.attackCd > 0) p.attackCd -= dt;
    p.actionIdle += dt;

    for (int i = 0; i < notices.size(); ++i) notices.at(i).ttl -= dt;
    while (notices.front() && notices.front()->ttl <= 0) { Notice n; notices.dequeue(n); }
    for (int i = floats.size() - 1; i >= 0; --i) { floats[i].ttl -= dt; floats[i].y -= 0.7f * dt; if (floats[i].ttl <= 0) floats.removeAt(i); }

    float speed = 4.6f * (1.0f + 0.02f * (level(SK_EXPLORATION) - 1));
    p.moving = false;
    if (moveX_ != 0 || moveY_ != 0) {
        cancelWalk(); target_.kind = 0; if (fish_ != FishPhase::Idle) cancelFishing();
        float len = std::sqrt(moveX_ * moveX_ + moveY_ * moveY_);
        float dx = moveX_ / len * speed * dt, dy = moveY_ / len * speed * dt;
        if (moveEntity(p.x, p.y, dx, dy, 0.3f)) p.moving = true;
        if (std::fabs(moveX_) > std::fabs(moveY_)) p.facing = moveX_ > 0 ? 3 : 2; else p.facing = moveY_ > 0 ? 0 : 1;
    } else if (walkPath_.size() > 0) {
        followWalk(dt, speed);
    } else if (target_.kind == 1) {
        ObjCell& c = world.obj(target_.x, target_.y);
        if (c.type == Obj::None || c.depleted) target_.kind = 0;
        else {
            float cx = target_.x + 0.5f, cy = target_.y + 0.5f;
            float dx = cx - p.x, dy = cy - p.y;
            if (dx * dx + dy * dy <= kInteractRange * kInteractRange) {
                if (std::fabs(dx) > std::fabs(dy)) p.facing = dx > 0 ? 3 : 2; else p.facing = dy > 0 ? 0 : 1;
                if (p.useCd <= 0) {
                    HitResult r = actOnTile(target_.x, target_.y);
                    bool continuous = nodeInfo(c.type)->skill >= 0;
                    if (r != HitResult::Ok && r != HitResult::Cooldown) target_.kind = 0;
                    else if (!continuous) target_.kind = 0;
                    else if (c.depleted) target_.kind = 0;
                }
            } else {
                ds::DynArray<int> path;
                if (world.findPath(tileX(), tileY(), target_.x, target_.y, path, true)) { walkPath_ = path; walkIdx_ = 0; }
                else { notify("You cannot reach that.", 2); target_.kind = 0; }
            }
        }
    } else if (target_.kind == 3) {
        float dx = target_.x + 0.5f - p.x, dy = target_.y + 0.5f - p.y;
        if (dx * dx + dy * dy <= 4.5f * 4.5f) { castLine(target_.x, target_.y); target_.kind = 0; }
        else {
            ds::DynArray<int> path;
            if (world.findPath(tileX(), tileY(), target_.x, target_.y, path, true)) { walkPath_ = path; walkIdx_ = 0; }
            else { notify("You cannot reach the water there.", 2); target_.kind = 0; }
        }
    } else if (target_.kind == 2) {
        if (target_.x >= 0 && target_.x < npcs_.size()) {
            const Npc& n = npcs_[target_.x];
            float dx = n.x - p.x, dy = n.y - p.y;
            if (dx * dx + dy * dy <= 2.0f * 2.0f) { pending_ = n.kind == 0 ? Pending::Trade : Pending::Dialog; target_.kind = 0; }
            else {
                ds::DynArray<int> path;
                if (world.findPath(tileX(), tileY(), (int)n.x, (int)n.y, path, true)) { walkPath_ = path; walkIdx_ = 0; }
                else target_.kind = 0;
            }
        } else target_.kind = 0;
    }

    if (p.actionIdle > 0.9f) {
        float rate = (p.moving ? 2.5f : 6.0f) * (hasBuff(BUFF_ENERGETIC) ? 2.5f : 1.0f);
        if (p.stamina < maxStamina()) p.stamina = std::min((float)maxStamina(), p.stamina + rate * dt);
    }
    if (p.hp < maxHp() && p.invuln <= 0) p.hp = std::min((float)maxHp(), p.hp + 0.3f * dt);

    if (fish_ == FishPhase::Waiting) {
        fishT_ -= dt;
        if (fishT_ <= 0) { fish_ = FishPhase::Bite; fishT_ = 1.1f + 0.08f * level(SK_FISHING); notify("A fish is biting! Click now!", 1); emit(EvType::Discover, fishTx_ + 0.5f, fishTy_ + 0.5f, 3); }
    } else if (fish_ == FishPhase::Bite) {
        fishT_ -= dt;
        if (fishT_ <= 0) { fish_ = FishPhase::Idle; notify("It got away...", 2); }
    }
    for (int i = buffs_.size() - 1; i >= 0; --i) { buffs_[i].t -= dt; if (buffs_[i].t <= 0) { notify("A food effect wore off.", 0); buffs_.removeAt(i); } }
    while (true) {
        GrowEvent* ge = growQ.front();
        if (!ge || ge->due > gameTime_) break;
        GrowEvent ev; growQ.dequeue(ev);
        ObjCell& pc = world.obj(ev.x, ev.y);
        if (pc.type == Obj::Plot && pc.variant) { int st = plotStage(pc); if (st < 3) ++st; pc.hp = (int8_t)st; }
    }
    rainT_ += dt;
    if (raining && rainT_ > 1.5f) {
        rainT_ = 0;
        for (int i = 0; i < plotCells_.size(); ++i) {
            int px = plotCells_[i] % kWorldW, py = plotCells_[i] / kWorldW;
            ObjCell& pc = world.obj(px, py);
            if (pc.variant && !plotWet(pc) && plotStage(pc) < 3) waterCell(px, py);
        }
    }
    weatherT_ -= dt;
    if (weatherT_ <= 0) {
        raining = !raining;
        weatherT_ = raining ? 50.0f + rng_.f() * 60.0f : 120.0f + rng_.f() * 180.0f;
        notify(raining ? "Clouds roll in... it starts to rain." : "The rain clears.", 0);
    }
    updateEnemies(dt);
    updateWorldQueues();
    updateLandmarks();
}

}
