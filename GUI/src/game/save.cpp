// Save / load. Plain text, versioned, validated before being applied (a bad file never corrupts the running game).
#include "game.hpp"
#include <fstream>
#include <sstream>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>

namespace gen {

struct SaveData {
    uint32_t seed = 0;
    float px = 50.5f, py = 42.5f, hp = 100, st = 100, gameTime = 0, dayTime = 0;
    int coins = 0, facing = 0, questIndex = 0, questProgress = 0, kills = 0, chest = 0;
    int xp[SK_COUNT] = {0, 0, 0, 0, 0, 0};
    int equipped[4] = {0, 0, 0, 0};
    bool visited[LM_COUNT] = {false};
    ds::DynArray<ItemStack> inv;
    ds::DynArray<int> disc, seen;
    std::string name = "Traveller";
    double playSeconds = -1;
    long long savedAt = 0;
    int hotbar[6] = {0, 0, 0, 0, 0, 0};
    bool hasHotbar = false;
    int version = 1;
    struct Rg { int x, y; float rem; };
    ds::DynArray<Rg> regen, grow;
    struct Pl { int x, y, crop, hp; };
    ds::DynArray<Pl> plots;
    struct Bf { int type; float t; };
    ds::DynArray<Bf> buffs;
    int activeSeed = 0;
};

bool Game::save(const std::string& path, std::string* err) const {
    std::string tmp = path + ".tmp";
    {   // keep one backup of the previous save so a bad write never costs progress
        std::error_code ec;
        if (std::filesystem::exists(path, ec)) std::filesystem::copy_file(path, path + ".bak", std::filesystem::copy_options::overwrite_existing, ec);
    }
    {
        std::ofstream f(tmp.c_str(), std::ios::trunc);
        if (!f) { if (err) *err = "Cannot write save file."; return false; }
        f << "GENESIS_SAVE 2\n";
        f << "name " << playerName << "\n";
        f << "meta " << (long long)playSeconds << " " << (long long)std::time(nullptr) << " " << questIndex_ << " " << questTotal_ << "\n";
        f << "loc " << locationName() << "\n";
        f << "hotbar"; for (int i = 0; i < 6; ++i) f << " " << hotbar[i]; f << "\n";
        f << "seed " << world.seed() << "\n";
        f << "pos " << p.x << " " << p.y << " " << p.facing << "\n";
        f << "vitals " << p.hp << " " << p.stamina << " " << p.coins << "\n";
        f << "time " << gameTime_ << " " << dayTime_ << "\n";
        f << "xp"; for (int i = 0; i < SK_COUNT; ++i) f << " " << xp[i]; f << "\n";
        f << "equip " << equipped[0] << " " << equipped[1] << " " << equipped[2] << " " << equipped[3] << "\n";
        f << "stats " << kills << " " << (chestOpened ? 1 : 0) << " " << questIndex_ << " " << (quests_.front() ? quests_.front()->progress : 0) << "\n";
        f << "visited"; for (int i = 0; i < LM_COUNT; ++i) f << " " << (visited_[i] ? 1 : 0); f << "\n";
        for (auto* n = inv.list().head(); n; n = n->next) f << "item " << n->value.item << " " << n->value.qty << "\n";
        discovered.forEach([&](const std::string& k, const int&) { f << "recipe " << k.substr(1) << "\n"; });
        seenItems.forEach([&](const std::string& k, const int&) { f << "seen " << k.substr(1) << "\n"; });
        for (int c = 0; c < 3; ++c)
            for (int i = 0; i < regen[c].size(); ++i) {
                const RegenEvent& e = regen[c].at(i);
                f << "regen " << e.x << " " << e.y << " " << (e.due - gameTime_) << "\n";
            }
        f << "activeseed " << activeSeed << "\n";
        for (int i = 0; i < plotCells_.size(); ++i) {
            int px = plotCells_[i] % kWorldW, py = plotCells_[i] / kWorldW; const ObjCell& c = world.obj(px, py);
            if (c.variant) f << "plot " << px << " " << py << " " << (int)c.variant << " " << (int)c.hp << "\n";
        }
        for (int i = 0; i < growQ.size(); ++i) f << "grow " << growQ.at(i).x << " " << growQ.at(i).y << " " << (growQ.at(i).due - gameTime_) << "\n";
        for (int i = 0; i < buffs_.size(); ++i) f << "buff " << buffs_[i].type << " " << buffs_[i].t << "\n";
        f << "end\n";
        if (!f) { if (err) *err = "Write failed."; return false; }
    }
    std::remove(path.c_str());
    if (std::rename(tmp.c_str(), path.c_str()) != 0) { if (err) *err = "Could not finalize save file."; return false; }
    return true;
}

bool Game::load(const std::string& path, std::string* err) {
    lastLoadStatus = LoadStatus::Corrupt;
    std::ifstream f(path.c_str());
    if (!f) { lastLoadStatus = LoadStatus::Missing; if (err) *err = "No save file found."; return false; }
    std::string line;
    SaveData s;
    {
        std::getline(f, line);
        std::istringstream hs(line); std::string tag; int ver = 0;
        hs >> tag >> ver;
        if (tag != "GENESIS_SAVE" || hs.fail()) { if (err) *err = "Save file is not valid."; return false; }
        if (ver < 1 || ver > 2) { lastLoadStatus = LoadStatus::Incompatible; if (err) *err = "Save was made by a newer version of Genesis (format " + std::to_string(ver) + ")."; return false; }
        s.version = ver;
    }
    bool sawEnd = false, sawSeed = false;
    while (std::getline(f, line)) {
        std::istringstream in(line);
        std::string key; in >> key;
        if (key == "seed") { in >> s.seed; sawSeed = !in.fail(); }
        else if (key == "name") { std::string rest; std::getline(in, rest); size_t b = rest.find_first_not_of(' '); s.name = b == std::string::npos ? std::string("Traveller") : rest.substr(b, 20); }
        else if (key == "meta") { in >> s.playSeconds >> s.savedAt; }
        else if (key == "hotbar") { for (int i = 0; i < 6; ++i) in >> s.hotbar[i]; s.hasHotbar = !in.fail(); }
        else if (key == "pos") in >> s.px >> s.py >> s.facing;
        else if (key == "vitals") in >> s.hp >> s.st >> s.coins;
        else if (key == "time") in >> s.gameTime >> s.dayTime;
        else if (key == "xp") { int v = 0, n = 0; while (n < SK_COUNT && (in >> v)) s.xp[n++] = v; in.clear(); if (n == 0) in.setstate(std::ios::failbit); }
        else if (key == "activeseed") in >> s.activeSeed;
        else if (key == "plot") { SaveData::Pl q; in >> q.x >> q.y >> q.crop >> q.hp; if (!in.fail()) s.plots.push_back(q); }
        else if (key == "grow") { SaveData::Rg r; in >> r.x >> r.y >> r.rem; if (!in.fail()) s.grow.push_back(r); }
        else if (key == "buff") { SaveData::Bf b; in >> b.type >> b.t; if (!in.fail()) s.buffs.push_back(b); }
        else if (key == "equip") in >> s.equipped[0] >> s.equipped[1] >> s.equipped[2] >> s.equipped[3];
        else if (key == "stats") in >> s.kills >> s.chest >> s.questIndex >> s.questProgress;
        else if (key == "visited") { for (int i = 0; i < LM_COUNT; ++i) { int v = 0; in >> v; s.visited[i] = v != 0; } }
        else if (key == "item") { ItemStack st; in >> st.item >> st.qty; if (!in.fail()) s.inv.push_back(st); }
        else if (key == "recipe") { int v = 0; in >> v; if (!in.fail()) s.disc.push_back(v); }
        else if (key == "seen") { int v = 0; in >> v; if (!in.fail()) s.seen.push_back(v); }
        else if (key == "regen") { SaveData::Rg r; in >> r.x >> r.y >> r.rem; if (!in.fail()) s.regen.push_back(r); }
        else if (key == "end") { sawEnd = true; break; }
        if (in.fail() && key != "end") { if (err) *err = "Save file is corrupted (bad line: " + key + ")."; return false; }
    }
    if (!sawEnd || !sawSeed) { if (err) *err = "Save file is incomplete."; return false; }
    // validation
    for (int i = 0; i < s.inv.size(); ++i)
        if (!catalog.item(s.inv[i].item) || s.inv[i].qty <= 0 || s.inv[i].qty > kStackLimit) { if (err) *err = "Save file contains an invalid item."; return false; }
    if (s.inv.size() > kInventorySlots) { if (err) *err = "Save inventory too large."; return false; }
    for (int i = 0; i < 4; ++i) if (s.equipped[i] && !catalog.item(s.equipped[i])) { if (err) *err = "Save file contains invalid equipment."; return false; }
    if (!(s.px > 1 && s.py > 1 && s.px < kWorldW - 1 && s.py < kWorldH - 1)) { if (err) *err = "Save position is invalid."; return false; }
    if (s.questIndex < 0 || s.questIndex > questTotal_) { if (err) *err = "Save quest data is invalid."; return false; }

    // commit
    newGame(s.seed, s.name);
    p.x = s.px; p.y = s.py; p.facing = s.facing < 0 || s.facing > 3 ? 0 : s.facing;
    p.hp = s.hp; p.stamina = s.st; p.coins = s.coins < 0 ? 0 : s.coins;
    gameTime_ = s.gameTime; dayTime_ = s.dayTime;
    for (int i = 0; i < SK_COUNT; ++i) xp[i] = s.xp[i] < 0 ? 0 : s.xp[i];
    for (int i = 0; i < 4; ++i) equipped[i] = s.equipped[i];
    p.hp = std::min(p.hp, (float)maxHp()); p.stamina = std::min(p.stamina, (float)maxStamina());
    if (p.hp <= 0) p.hp = (float)maxHp();
    kills = s.kills; chestOpened = s.chest != 0;
    for (int i = 0; i < LM_COUNT; ++i) visited_[i] = s.visited[i];
    inv.clear();
    for (int i = 0; i < s.inv.size(); ++i) inv.listMut().pushBack(s.inv[i]);
    discovered.clear();
    for (int i = 0; i < s.disc.size(); ++i) if (catalog.recipe(s.disc[i])) discovered.put("r" + std::to_string(s.disc[i]), 1);
    seenItems.clear();
    for (int i = 0; i < s.seen.size(); ++i) if (catalog.item(s.seen[i])) seenItems.put("i" + std::to_string(s.seen[i]), 1);
    for (int c = 0; c < 3; ++c) regen[c].clear();
    for (int i = 0; i < s.regen.size(); ++i) {
        const SaveData::Rg& r = s.regen[i];
        if (!world.inBounds(r.x, r.y)) continue;
        ObjCell& o = world.obj(r.x, r.y);
        if (o.type == Obj::None || nodeInfo(o.type)->skill < 0) continue;
        o.depleted = true; o.hp = 0;
        RegenEvent ev; ev.x = r.x; ev.y = r.y; ev.due = gameTime_ + (r.rem < 0 ? 0 : r.rem);
        regen[nodeInfo(o.type)->regenClass].enqueue(ev);
    }
    if (chestOpened) { for (int y = 0; y < kWorldH; ++y) for (int x = 0; x < kWorldW; ++x) if (world.obj(x, y).type == Obj::Chest) world.obj(x, y).depleted = true; }
    growQ.clear(); buffs_.clear(); activeSeed = 0;
    for (int i = 0; i < s.plots.size(); ++i) {
        const SaveData::Pl& q = s.plots[i];
        if (!world.inBounds(q.x, q.y) || world.obj(q.x, q.y).type != Obj::Plot || q.crop < 1 || q.crop > 3) continue;
        world.obj(q.x, q.y).variant = (uint8_t)q.crop; world.obj(q.x, q.y).hp = (int8_t)(q.hp & 7);
    }
    for (int i = 0; i < s.grow.size(); ++i) {
        const SaveData::Rg& r = s.grow[i];
        if (!world.inBounds(r.x, r.y) || world.obj(r.x, r.y).type != Obj::Plot) continue;
        GrowEvent ev; ev.x = r.x; ev.y = r.y; ev.due = gameTime_ + (r.rem < 0 ? 0 : r.rem); growQ.enqueue(ev);
    }
    for (int i = 0; i < s.buffs.size(); ++i) if (s.buffs[i].type >= 1 && s.buffs[i].type <= 3 && s.buffs[i].t > 0) applyBuff(s.buffs[i].type, s.buffs[i].t);
    if (catalog.item(s.activeSeed) && catalog.item(s.activeSeed)->tag == Tag::Seed) activeSeed = s.activeSeed;
    quests_.clear();
    questIndex_ = s.questIndex;
    for (int i = questIndex_; i < questList_.size(); ++i) quests_.enqueue(questList_[i]);
    if (quests_.front()) quests_.front()->progress = s.questProgress;
    playSeconds = s.playSeconds >= 0 ? s.playSeconds : s.gameTime;
    lastSavedAt = s.savedAt;
    if (s.version == 1) {   // legacy save: use the file timestamp
        std::error_code ec; auto ft = std::filesystem::last_write_time(path, ec);
        if (!ec) { auto now = std::filesystem::file_time_type::clock::now(); auto diff = std::chrono::duration_cast<std::chrono::seconds>(now - ft).count(); lastSavedAt = (long long)std::time(nullptr) - diff; }
    }
    for (int i = 0; i < 6; ++i) hotbar[i] = 0;
    if (s.hasHotbar) { for (int i = 0; i < 6; ++i) if (s.hotbar[i] && catalog.item(s.hotbar[i])) hotbar[i] = s.hotbar[i]; }
    else autoFillHotbar();
    notices.clear();
    notify("Game loaded.", 1);
    lastLoadStatus = LoadStatus::Ok;
    curLm_ = world.nearestLandmark(p.x, p.y);
    return true;
}

}
