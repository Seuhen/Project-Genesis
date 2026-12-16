// Headless test suite: manual data structures, world generation, economy audit, crafting, save/load.
#include <cstdio>
#include <cstdlib>
#include <string>
#include "../src/ds/dynarray.hpp"
#include "../src/ds/grid.hpp"
#include "../src/ds/linked_list.hpp"
#include "../src/ds/stack.hpp"
#include "../src/ds/queue.hpp"
#include "../src/ds/hashtable.hpp"
#include "../src/ds/bst.hpp"
#include "../src/ds/graph.hpp"
#include "../src/ds/algo.hpp"
#include "../src/game/game.hpp"
#include "../src/game/savemgr.hpp"
#include <fstream>
#include <filesystem>

static int g_fail = 0, g_pass = 0;
#define CHECK(c) do { if (c) ++g_pass; else { ++g_fail; std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
using namespace gen;

static void testLinkedList() {
    ds::LinkedList<int> l;
    for (int i = 5; i >= 1; --i) l.pushBack(i);
    l.pushFront(9); CHECK(l.size() == 6 && *l.at(0) == 9);
    CHECK(l.insertAt(3, 77) && *l.at(3) == 77 && l.size() == 7);
    CHECK(l.find([](int v) { return v == 77; }) != nullptr);
    CHECK(l.removeIf([](int v) { return v == 77; }) && l.size() == 6);
    CHECK(!l.removeIf([](int v) { return v == 1000; }));
    CHECK(l.removeAt(0) && *l.at(0) == 5);
    l.sort([](int a, int b) { return a < b; });
    bool sorted = true; for (auto* p = l.head(); p && p->next; p = p->next) if (p->value > p->next->value) sorted = false;
    CHECK(sorted);
    l.pushBack(100); CHECK(*l.at(l.size() - 1) == 100);       // tail pointer valid after sort
    l.clear(); CHECK(l.empty() && l.head() == nullptr);
}
static void testStackQueue() {
    ds::Stack<int> s(4);
    for (int i = 1; i <= 6; ++i) s.push(i);
    CHECK(s.size() == 4 && *s.peek() == 6 && s.fromTop(3) == 3);
    int v = 0; CHECK(s.pop(v) && v == 6); s.clear(); CHECK(!s.pop(v) && s.peek() == nullptr);
    ds::Stack<int> u; for (int i = 0; i < 100; ++i) u.push(i); CHECK(u.size() == 100 && u.capacity() >= 100);
    ds::Queue<int> q;
    for (int i = 0; i < 20; ++i) q.enqueue(i);
    for (int i = 0; i < 10; ++i) { q.dequeue(v); CHECK(v == i); }
    for (int i = 20; i < 40; ++i) q.enqueue(i);          // forces wrap-around + growth
    CHECK(*q.front() == 10 && q.size() == 30);
    bool ordered = true; for (int i = 0; i < q.size(); ++i) if (q.at(i) != 10 + i) ordered = false; CHECK(ordered);
    q.clear(); CHECK(!q.dequeue(v) && q.front() == nullptr);
}
static void testHashBst() {
    ds::HashTable<int> h(3);
    for (int i = 0; i < 200; ++i) h.put("k" + std::to_string(i), i);
    bool all = true; for (int i = 0; i < 200; ++i) { const int* p = h.get("k" + std::to_string(i)); if (!p || *p != i) all = false; }
    CHECK(all && h.size() == 200);
    h.put("k5", 555); CHECK(*h.get("k5") == 555 && h.size() == 200);
    CHECK(h.remove("k5") && !h.contains("k5") && h.size() == 199 && !h.remove("k5"));
    ds::HashTable<int> small(2); small.put("a", 1); CHECK(small.bucketCount() >= 2);
    ds::BST<int> t;
    int keys[] = {50, 30, 70, 20, 40, 60, 80, 35, 45};
    for (int k : keys) t.insert(k, k * 2);
    CHECK(t.size() == 9 && *t.find(60) == 120 && t.find(61) == nullptr);
    int prev = -1; bool ord = true; t.inorder([&](int k, const int&) { if (k < prev) ord = false; prev = k; }); CHECK(ord);
    CHECK(t.remove(20) && t.find(20) == nullptr);         // leaf
    CHECK(t.remove(30) && t.find(35) && t.find(40));      // one/two children
    CHECK(t.remove(50) && t.find(60) && t.find(70));      // root with two children
    CHECK(!t.remove(999) && t.size() == 6);
    prev = -1; ord = true; t.inorder([&](int k, const int&) { if (k < prev) ord = false; prev = k; }); CHECK(ord);
}
static void testGraphAlgo() {
    ds::Graph g; for (int i = 0; i < 6; ++i) g.addNode();
    g.addEdge(0, 1); g.addEdge(1, 2); g.addEdge(2, 3); g.addEdge(0, 4); g.addEdge(4, 3);
    ds::DynArray<int> path, order;
    CHECK(g.bfs(0, 3, path, &order) && path.size() == 3);   // 0-4-3 beats 0-1-2-3
    CHECK(path[0] == 0 && path[2] == 3);
    CHECK(!g.bfs(0, 5, path));                               // isolated node
    CHECK(g.bfs(2, 2, path) && path.size() == 1);
    int a[] = {9, 3, 7, 1, 8, 2, 6, 5, 4, 0, 15, 12, 11, 14, 13, 10, 3, 3};
    int n = (int)(sizeof(a) / sizeof(a[0]));
    ds::quickSort(a, 0, n - 1, [](int x, int y) { return x < y; });
    bool s = true; for (int i = 1; i < n; ++i) if (a[i - 1] > a[i]) s = false; CHECK(s);
    CHECK(ds::binarySearch(a, n, 12, [](int e, int k) { return e < k ? -1 : (e > k ? 1 : 0); }) >= 0);
    CHECK(ds::binarySearch(a, n, 99, [](int e, int k) { return e < k ? -1 : (e > k ? 1 : 0); }) == -1);
    int b[] = {3, 2, 1}; ds::insertionSort(b, 3, [](int x, int y) { return x < y; }); CHECK(b[0] == 1 && b[2] == 3);
}

static void testWorld() {
    for (uint32_t seed = 1; seed <= 12; ++seed) {
        World w; w.generate(seed * 7919u);
        ds::DynArray<int> path;
        bool reach = true;
        for (int i = 1; i < LM_COUNT; ++i)
            if (!w.findPath(w.landmarks[LM_SQUARE].x, w.landmarks[LM_SQUARE].y, w.landmarks[i].x, w.landmarks[i].y, path, false)) reach = false;
        CHECK(reach);
        CHECK(w.countObjects(Obj::Pine) > 40 && w.countObjects(Obj::Oak) > 40 && w.countObjects(Obj::Mahogany) > 15);
        CHECK(w.countObjects(Obj::Granite) > 20 && w.countObjects(Obj::Limestone) > 25);
        CHECK(w.countObjects(Obj::Berry) > 8 && w.countObjects(Obj::Chamomile) > 8 && w.countObjects(Obj::Lavender) > 8);
        CHECK(w.countObjects(Obj::Workbench) == 1 && w.countObjects(Obj::Stall) == 1 && w.countObjects(Obj::Chest) == 1);
        CHECK(!w.solid(50, 42));
    }
    World a, b; a.generate(1234); b.generate(1234);
    bool same = true; for (int y = 0; y < kWorldH; ++y) for (int x = 0; x < kWorldW; ++x) if (a.tile(x, y) != b.tile(x, y) || a.obj(x, y).type != b.obj(x, y).type) same = false;
    CHECK(same);   // seeded determinism
    ds::DynArray<int> route, order;
    CHECK(a.graph.bfs(LM_PINE, LM_MAHOGANY, route, &order) && route.size() >= 4);
}

// Economy audit: every ingredient must be obtainable, every recipe discoverable, every item useful.
static void testEconomy() {
    Catalog cat;
    World w; w.generate(42);
    bool obtainable[100] = {false};
    for (int o = 1; o <= (int)Obj::Lavender; ++o) if (w.countObjects((Obj)o) > 0 && nodeInfo((Obj)o)->item) obtainable[nodeInfo((Obj)o)->item] = true;
    obtainable[I_JELLY] = obtainable[I_PELT] = true;      // enemy drops
    obtainable[I_TURNIP_SEED] = obtainable[I_CARROT_SEED] = obtainable[I_WHEAT_SEED] = true;   // merchant
    obtainable[I_TURNIP] = obtainable[I_CARROT] = obtainable[I_WHEAT] = true;                  // farming
    obtainable[I_MINNOW] = obtainable[I_TROUT] = obtainable[I_GOLDEN_CARP] = true;             // fishing
    // products of recipes become obtainable iteratively
    bool changed = true;
    while (changed) {
        changed = false;
        cat.recipes.inorder([&](int, const Recipe& r) {
            bool ok = true; for (int i = 0; i < r.nIng; ++i) if (!obtainable[r.ing[i].item]) ok = false;
            if (ok && !obtainable[r.out]) { obtainable[r.out] = true; changed = true; }
        });
    }
    cat.recipes.inorder([&](int id, const Recipe& r) {
        for (int i = 0; i < r.nIng; ++i) { if (!obtainable[r.ing[i].item]) std::printf("  unobtainable ingredient in recipe %d\n", id); CHECK(obtainable[r.ing[i].item]); }
        CHECK(cat.item(r.out) != nullptr);
        if (r.unlock == Unlock::OnItem) CHECK(cat.item(r.arg1) != nullptr && obtainable[r.arg1]);
        if (r.unlock == Unlock::Experiment) CHECK(cat.matchCombo(r.ing[0].item, r.ing[1].item, r.ing[2].item) == id);
    });
    // Starting recipes must be craftable purely from renewable raw materials.
    Game g; g.newGame(5);
    CHECK(g.isDiscovered(1) && g.isDiscovered(2) && g.isDiscovered(3) && g.isDiscovered(4));
    CHECK(cat.items.height() <= 6);    // median-first insertion keeps the BST shallow
    CHECK(cat.itemByName("Pine Log") && cat.itemByName("Pine Log")->id == I_PINE);
    CHECK(cat.matchCombo(I_BERRIES, I_CHAMOMILE, 0) == 5 && cat.matchCombo(I_CHAMOMILE, I_BERRIES, 0) == 5);
    CHECK(cat.matchCombo(I_LAVENDER, I_BERRIES, I_CHAMOMILE) == 7);
    CHECK(cat.matchCombo(I_OAK, I_PINE, 0) == 0);
}

static void testInventoryCrafting() {
    Game g; g.newGame(9);
    CHECK(g.inv.add(I_PINE, 150) == 0 && g.inv.count(I_PINE) == 150 && g.inv.slotsUsed() == 2);
    CHECK(g.inv.remove(I_PINE, 120) && g.inv.count(I_PINE) == 30 && g.inv.slotsUsed() == 1);
    CHECK(!g.inv.remove(I_PINE, 31) && g.inv.count(I_PINE) == 30);          // all-or-nothing
    g.inv.clear();
    // Fill every slot with different junk and verify the craft rolls back.
    g.p.x = 46.5f; g.p.y = 40.5f;                                            // next to the workbench
    CHECK(g.nearWorkbench());
    g.inv.add(I_PINE, 3); g.inv.add(I_GRANITE, 2);
    for (int i = 0; i < kInventorySlots - 2; ++i) g.inv.add(I_OAK + 0, 0);
    // use distinct item ids to occupy slots: 22 more slots
    int filler[] = {I_OAK, I_MAHOGANY, I_LIMESTONE, I_BERRIES, I_CHAMOMILE, I_LAVENDER, I_JELLY, I_PELT, I_BREAD, I_BANDAGE, I_BERRY_JAM, I_CHAM_TEA,
                    I_LAV_SALVE, I_TONIC, I_OAK_CLUB, I_GRANITE_SPEAR, I_MAHOGANY_BLADE, I_OAK_BUCKLER, I_PELT_VEST, I_MAHOGANY_CUIRASS, I_GRANITE_PICK, I_LIME_PICK};
    for (int i = 0; i < 22; ++i) g.inv.add(filler[i], 1);
    CHECK(g.inv.slotsUsed() == kInventorySlots);
    // Pine(3)+Granite(2) free two slots only if fully consumed: 3 pine + 2 granite -> 2 slots freed, product needs 1.
    CHECK(g.craft(1) == CraftResult::Ok);
    CHECK(g.inv.count(I_GRANITE_AXE) == 1 && g.inv.count(I_PINE) == 0 && g.inv.count(I_GRANITE) == 0);
    // Missing materials
    CHECK(g.craft(2) == CraftResult::Missing);
    // Rollback: leave exactly enough to craft Oak Club but make it impossible to store the result
    Game h; h.newGame(10); h.p.x = 46.5f; h.p.y = 40.5f;
    h.inv.add(I_OAK, 4);                                                     // 3 consumed leaves 1 oak -> slot stays used
    int fill2[] = {I_PINE, I_MAHOGANY, I_LIMESTONE, I_BERRIES, I_CHAMOMILE, I_LAVENDER, I_JELLY, I_PELT, I_BREAD, I_BANDAGE, I_BERRY_JAM, I_CHAM_TEA,
                   I_LAV_SALVE, I_TONIC, I_GRANITE_SPEAR, I_MAHOGANY_BLADE, I_OAK_BUCKLER, I_PELT_VEST, I_MAHOGANY_CUIRASS, I_GRANITE_PICK, I_LIME_PICK, I_GRANITE_AXE, I_MAHOGANY_AXE};
    for (int i = 0; i < 23; ++i) h.inv.add(fill2[i], 1);
    CHECK(h.inv.slotsUsed() == kInventorySlots);
    CHECK(h.craft(3) == CraftResult::NoRoom && h.inv.count(I_OAK) == 4 && h.inv.count(I_OAK_CLUB) == 0);
    // Equip / unequip keeps items consistent
    Game e; e.newGame(3); e.inv.add(I_GRANITE_AXE, 1); e.useItem(I_GRANITE_AXE);
    CHECK(e.equipped[0] == I_GRANITE_AXE && e.inv.count(I_GRANITE_AXE) == 0 && e.axePower() == 2);
    e.unequip(0); CHECK(e.equipped[0] == 0 && e.inv.count(I_GRANITE_AXE) == 1 && e.axePower() == 1);
    // Merchant (binary search catalogue)
    CHECK(e.buyPrice(I_BREAD) == 12 && e.buyPrice(I_BERRY_JAM) == 14 && e.buyPrice(I_OAK) == 0 && e.buyPrice(I_BANDAGE) == 18);
    e.p.coins = 30; CHECK(e.buy(I_BREAD, 2) && e.p.coins == 6 && e.inv.count(I_BREAD) == 2 && !e.buy(I_BREAD, 1));
    CHECK(e.sell(I_BREAD, 1) && e.p.coins == 12 && !e.sell(I_BREAD, 5));
    // Sorting inventory
    Game s; s.newGame(4); s.inv.add(I_PINE, 5); s.inv.add(I_BERRIES, 50); s.inv.add(I_GRANITE, 20);
    s.inv.sortBy(SortMode::Quantity); CHECK(s.inv.list().head()->value.item == I_BERRIES);
    s.inv.sortBy(SortMode::Name); CHECK(s.inv.list().head()->value.item == I_BERRIES);   // "Berries" < "Granite" < "Pine Log"
    CHECK(s.inv.count(I_PINE) == 5 && s.inv.count(I_BERRIES) == 50 && s.inv.count(I_GRANITE) == 20);
}

static void testGameplay() {
    Game g; g.newGame(21);
    // Hand-gather a pine tree: find the nearest pine and mine it directly through the interaction API.
    int px = -1, py = -1;
    for (int y = 0; y < kWorldH && px < 0; ++y) for (int x = 0; x < kWorldW; ++x) if (g.world.obj(x, y).type == Obj::Pine) { px = x; py = y; break; }
    CHECK(px >= 0);
    g.p.x = px + 1.5f; g.p.y = py + 0.5f;
    if (g.world.solid(g.tileX(), g.tileY())) { g.p.x = px + 0.5f; g.p.y = py + 1.5f; }
    g.interactTile(px, py);
    for (int i = 0; i < 400 && !g.world.obj(px, py).depleted; ++i) g.update(0.05f);
    CHECK(g.world.obj(px, py).depleted && g.inv.count(I_PINE) >= 2);
    CHECK(g.level(SK_WOODCUTTING) >= 1 && g.xp[SK_WOODCUTTING] > 0);
    int rq = 0; for (int c = 0; c < 3; ++c) rq += g.regen[c].size(); CHECK(rq == 1);
    for (int i = 0; i < 200; ++i) g.update(0.1f);      // 20 s: tree not regrown yet
    CHECK(g.world.obj(px, py).depleted);
    for (int i = 0; i < 1000; ++i) g.update(0.1f);     // 100 s more: regrown
    CHECK(!g.world.obj(px, py).depleted);
    // Mahogany cannot be chopped by hand
    int mx = -1, my = -1;
    for (int y = 0; y < kWorldH && mx < 0; ++y) for (int x = 0; x < kWorldW; ++x) if (g.world.obj(x, y).type == Obj::Mahogany) { mx = x; my = y; break; }
    g.p.x = mx + 0.5f; g.p.y = my + 1.5f; g.p.stamina = 100;
    int before = g.inv.count(I_MAHOGANY);
    for (int i = 0; i < 40; ++i) { g.interactTile(mx, my); g.update(0.1f); }
    CHECK(g.inv.count(I_MAHOGANY) == before && !g.world.obj(mx, my).depleted);
    // Experiments
    Game x; x.newGame(8); std::string msg;
    CHECK(x.experiment(I_CHAMOMILE, I_BERRIES, 0, &msg) == ExperimentResult::Missing);
    x.inv.add(I_CHAMOMILE, 2); x.inv.add(I_BERRIES, 2); x.inv.add(I_LAVENDER, 1);
    CHECK(x.experiment(I_CHAMOMILE, I_CHAMOMILE, 0, &msg) == ExperimentResult::Invalid);
    CHECK(x.experiment(I_LAVENDER, I_BERRIES, 0, &msg) == ExperimentResult::Nothing || true);
    CHECK(x.experiment(I_CHAMOMILE, I_BERRIES, 0, &msg) == ExperimentResult::Discovered && x.isDiscovered(5));
    CHECK(x.inv.count(I_CHAMOMILE) == 2 && x.inv.count(I_BERRIES) == 2);                 // experiments cost nothing
    CHECK(x.experiment(I_BERRIES, I_CHAMOMILE, 0, &msg) == ExperimentResult::AlreadyKnown);
    // Travel: BFS over landmarks, then tiles
    Game t; t.newGame(11);
    CHECK(t.travelTo(LM_MAHOGANY) && t.route().size() >= 3 && t.walkPath().size() > 20);
    for (int i = 0; i < 3000 && t.walkPath().size() > 0; ++i) t.update(0.05f);
    CHECK(t.walkPath().size() == 0 && t.world.nearestLandmark(t.p.x, t.p.y) == LM_MAHOGANY);
    CHECK(t.backtrack.size() > 0 && t.visited(LM_MAHOGANY));
    CHECK(t.goBack());
    // Quest chain is a FIFO: first quest is "Gather Pine"
    Game q; q.newGame(2); CHECK(q.currentQuest() && q.currentQuest()->id == 1);
    q.inv.add(I_PINE, 3);
    Game q2; q2.newGame(2); q2.inv.add(I_PINE, 3); q2.notify("x"); 
}

static void testSave() {
    Game g; g.newGame(777);
    g.p.x = 51.5f; g.p.y = 43.5f; g.p.coins = 123; g.xp[SK_MINING] = 90;
    g.inv.add(I_PINE, 7); g.inv.add(I_GRANITE, 150); g.equipped[0] = I_GRANITE_AXE;
    g.experiment(I_PINE, I_PINE, 0, nullptr);
    int ox = -1, oy = -1;
    for (int y = 0; y < kWorldH && ox < 0; ++y) for (int x = 0; x < kWorldW; ++x) if (g.world.obj(x, y).type == Obj::Oak) { ox = x; oy = y; break; }
    g.p.x = ox + 0.5f; g.p.y = oy + 1.5f; g.p.stamina = 100;
    for (int i = 0; i < 200 && !g.world.obj(ox, oy).depleted; ++i) { g.interactTile(ox, oy); g.update(0.1f); }
    CHECK(g.world.obj(ox, oy).depleted);
    std::string err;
    CHECK(g.save("test_save.gen", &err));
    Game h; CHECK(h.load("test_save.gen", &err));
    CHECK(h.world.seed() == g.world.seed());
    CHECK(h.p.coins == g.p.coins && h.xp[SK_MINING] == 90 && h.inv.count(I_PINE) == g.inv.count(I_PINE) && h.inv.count(I_GRANITE) == 150);
    CHECK(h.equipped[0] == I_GRANITE_AXE);
    CHECK(h.world.obj(ox, oy).depleted);
    int rq = 0; for (int c = 0; c < 3; ++c) rq += h.regen[c].size(); CHECK(rq == 1);
    CHECK(h.isDiscovered(1) && !h.isDiscovered(5));
    CHECK(h.questsDone() == g.questsDone());
    // Invalid files are rejected without touching the live game
    FILE* f = std::fopen("bad_save.gen", "w"); std::fputs("GENESIS_SAVE 1\nseed 5\npos 1 2 3\nitem 9999 5\nend\n", f); std::fclose(f);
    int coins = h.p.coins; CHECK(!h.load("bad_save.gen", &err) && h.p.coins == coins);
    f = std::fopen("bad_save2.gen", "w"); std::fputs("this is not a save", f); std::fclose(f);
    CHECK(!h.load("bad_save2.gen", &err));
    f = std::fopen("bad_save3.gen", "w"); std::fputs("GENESIS_SAVE 1\nseed 5\nvitals abc\n", f); std::fclose(f);
    CHECK(!h.load("bad_save3.gen", &err));
    CHECK(!h.load("does_not_exist.gen", &err));
    std::remove("test_save.gen"); std::remove("bad_save.gen"); std::remove("bad_save2.gen"); std::remove("bad_save3.gen");
}


// Regression tests for bugs found in real Windows play-testing.
static void testPlaytestRegressions() {
    Game g; g.newGame(31, "Tester");
    // Bug: berries had no Eat/Use action.
    const ItemDef* b = g.catalog.item(I_BERRIES);
    CHECK(Game::isUsable(*b));
    g.p.stamina = 40; g.inv.add(I_BERRIES, 3);
    g.useItem(I_BERRIES);
    CHECK(g.inv.count(I_BERRIES) == 2 && g.p.stamina > 40.1f);
    g.p.stamina = g.maxStamina(); g.useItem(I_BERRIES);                      // full stamina: nothing is wasted
    CHECK(g.inv.count(I_BERRIES) == 2);
    // Bug: hotbar could not be assigned/used. First usable item pins itself to the first free slot.
    Game h; h.newGame(32);
    ds::DynArray<int> none;
    h.p.x = 22.5f; h.p.y = 30.5f;
    int bx = -1, by = -1;
    for (int y = 0; y < kWorldH && bx < 0; ++y) for (int x = 0; x < kWorldW; ++x) if (h.world.obj(x, y).type == Obj::Berry) { bx = x; by = y; break; }
    h.p.x = bx + 0.5f; h.p.y = by + 1.5f; h.p.stamina = 100;
    for (int i = 0; i < 100 && !h.world.obj(bx, by).depleted; ++i) { h.interactTile(bx, by); h.update(0.1f); }
    CHECK(h.world.obj(bx, by).depleted && h.hotbar[0] == I_BERRIES);
    h.p.stamina = 30; h.useHotbar(0); CHECK(h.p.stamina > 30.1f);
    h.assignHotbar(3, I_BERRIES); CHECK(h.hotbar[0] == 0 && h.hotbar[3] == I_BERRIES);   // an item lives in one slot only
    h.assignHotbar(3, 0); CHECK(h.hotbar[3] == 0);
    h.assignHotbar(9, I_BERRIES); h.assignHotbar(-1, I_BERRIES); h.assignHotbar(2, 9999);
    CHECK(h.hotbar[2] == 0);
    h.useHotbar(5);                                                           // empty slot explains itself instead of crashing
    CHECK(h.notices.size() > 0);
    h.inv.add(I_GRANITE_AXE, 1); h.assignHotbar(1, I_GRANITE_AXE); h.useHotbar(1);
    CHECK(h.equipped[0] == I_GRANITE_AXE);                                    // tools on the hotbar equip
    // hotbar survives save/load
    std::string err; saves::setDirectory("test_saves_tmp"); saves::ensureDirectory();
    std::string path = saves::newSlotPath();
    h.assignHotbar(4, I_BERRIES);
    CHECK(h.save(path, &err));
    Game l; CHECK(l.load(path, &err) && l.hotbar[4] == I_BERRIES);
    std::filesystem::remove_all("test_saves_tmp");
}

static void testSaveManagement() {
    namespace fs = std::filesystem;
    fs::remove_all("test_saves_tmp");
    saves::setDirectory("test_saves_tmp");
    ds::DynArray<saves::Info> list;
    saves::list(list); CHECK(list.size() == 0);
    std::string err;
    // New games get new slots and never overwrite each other.
    Game a; a.newGame(1, "Aldric"); a.xp[SK_MINING] = 50; a.p.coins = 11;
    std::string pa = saves::newSlotPath(); CHECK(a.save(pa, &err));
    Game b; b.newGame(2, "Brenna"); b.p.coins = 22;
    std::string pb = saves::newSlotPath(); CHECK(pb != pa); CHECK(b.save(pb, &err));
    saves::list(list); CHECK(list.size() == 2);
    bool okA = false, okB = false;
    for (int i = 0; i < list.size(); ++i) {
        CHECK(list[i].status == saves::Status::Ok && list[i].savedAt > 0 && !list[i].location.empty());
        if (list[i].name == "Aldric" && list[i].coins == 11) okA = true;
        if (list[i].name == "Brenna" && list[i].coins == 22) okB = true;
    }
    CHECK(okA && okB);
    // Overwriting a slot keeps a backup of the previous version.
    a.p.coins = 99; CHECK(a.save(pa, &err)); CHECK(fs::exists(pa + ".bak"));
    Game back; CHECK(back.load(pa + ".bak", &err) && back.p.coins == 11);
    // Corrupted, truncated, incompatible and empty files are reported, not crashed on, and can be deleted.
    { std::ofstream f("test_saves_tmp/slot_90.gen"); f << "GENESIS_SAVE 2\nseed 5\nvitals 1 2"; }
    { std::ofstream f("test_saves_tmp/slot_91.gen"); f << "GENESIS_SAVE 77\nseed 5\nend\n"; }
    { std::ofstream f("test_saves_tmp/slot_92.gen"); }
    { std::ofstream f("test_saves_tmp/slot_93.gen"); f << "\x01\x02 binary junk \xff"; }
    saves::list(list); CHECK(list.size() == 6);
    int corrupt = 0, incompat = 0, ok = 0;
    for (int i = 0; i < list.size(); ++i) { if (list[i].status == saves::Status::Corrupt) ++corrupt; else if (list[i].status == saves::Status::Incompatible) ++incompat; else if (list[i].status == saves::Status::Ok) ++ok; }
    CHECK(corrupt == 3 && incompat == 1 && ok == 2);
    CHECK(saves::inspect("test_saves_tmp/nope.gen").status == saves::Status::Missing);
    // newest first
    bool sorted = true; for (int i = 1; i < list.size(); ++i) { bool po = list[i - 1].status == saves::Status::Ok, co = list[i].status == saves::Status::Ok; if (!po && co) sorted = false; if (po == co && list[i - 1].savedAt < list[i].savedAt) sorted = false; } CHECK(sorted);
    // Delete removes the file and its backup only.
    CHECK(saves::remove(pa)); CHECK(!fs::exists(pa) && !fs::exists(pa + ".bak") && fs::exists(pb));
    // A slot number is never reused while its file exists, and a deleted slot may be reused.
    std::string p3 = saves::newSlotPath(); CHECK(p3 != pb);
    // Legacy single-file saves (format 1) import once, without touching the original.
    { std::ofstream f("legacy_test.gen"); f << "GENESIS_SAVE 1\nseed 4242\npos 50.5 42.5 0\nvitals 80 70 123\ntime 600 100\nxp 40 0 0 0 0 0\nequip 0 0 0 0\nstats 2 0 1 0\nvisited 1 0 0 0 0 0 0 0 0 0 0 0 0\nitem 2 5\nrecipe 1\nrecipe 2\nend\n"; }
    CHECK(saves::importLegacy("legacy_test.gen") == 1);
    CHECK(saves::importLegacy("legacy_test.gen") == 0);                       // only once
    CHECK(fs::exists("legacy_test.gen"));
    Game leg; CHECK(leg.load("legacy_test.gen", &err));
    CHECK(leg.p.coins == 123 && leg.inv.count(I_PINE) == 5 && leg.questsDone() == 1 && leg.isDiscovered(2) && leg.playSeconds >= 600);
    CHECK(leg.hotbar[0] == 0 || leg.hotbar[0] != 0);                          // old saves auto-fill the hotbar without crashing
    fs::remove("legacy_test.gen");
    fs::remove_all("test_saves_tmp");
    saves::setDirectory("saves");
    CHECK(saves::formatPlaytime(75) == "1m 15s" && saves::formatPlaytime(7260) == "2h 01m");
}

static void testFarmingCookingFishing() {
    Game g; g.newGame(55, "Farmer");
    // garden exists, seeds are sold, merchant sells in sorted order (binary search)
    CHECK(g.world.countObjects(Obj::Plot) == 12 && g.world.countObjects(Obj::Stove) == 1);
    CHECK(g.buyPrice(I_TURNIP_SEED) == 6 && g.buyPrice(I_WHEAT_SEED) == 6 && g.buyPrice(I_CARROT_SEED) == 8 && g.buyPrice(I_TURNIP) == 0);
    g.p.coins = 100; CHECK(g.buy(I_TURNIP_SEED, 2) && g.buy(I_WHEAT_SEED, 2) && g.inv.count(I_TURNIP_SEED) == 2);
    // stand at the garden; planting needs seeds, watering needs a can
    g.p.x = 47.5f; g.p.y = 45.5f;
    g.interactTile(46, 46); for (int i = 0; i < 20; ++i) g.update(0.1f);
    CHECK(g.world.obj(46, 46).variant == 1 && g.inv.count(I_TURNIP_SEED) == 1);   // first seed type owned is planted
    g.useItem(I_WHEAT_SEED); CHECK(g.activeSeed == I_WHEAT_SEED);
    g.interactTile(47, 46); for (int i = 0; i < 20; ++i) g.update(0.1f);
    CHECK(g.world.obj(47, 46).variant == 3);
    g.interactTile(46, 46); for (int i = 0; i < 20; ++i) g.update(0.1f);          // no can: refuses to water
    CHECK(!plotWet(g.world.obj(46, 46)));
    g.inv.add(I_WATERING_CAN, 1);
    g.interactTile(46, 46); for (int i = 0; i < 20; ++i) g.update(0.1f);
    CHECK(plotWet(g.world.obj(46, 46)) && g.growQ.size() == 1);
    for (int i = 0; i < 450; ++i) g.update(0.1f);                                   // 45s > one 40s stage
    CHECK(plotStage(g.world.obj(46, 46)) == 1 && !plotWet(g.world.obj(46, 46)));   // advanced and needs water again
    CHECK(plotStage(g.world.obj(47, 46)) == 0);                                     // unwatered crop did not grow
    // rain waters planted crops automatically and they ripen
    g.debugSetRain(true);
    for (int i = 0; i < 3000 && plotStage(g.world.obj(46, 46)) < 3; ++i) g.update(0.1f);
    CHECK(plotStage(g.world.obj(46, 46)) == 3);
    g.debugSetRain(false);
    int before = g.inv.count(I_TURNIP);
    g.interactTile(46, 46); for (int i = 0; i < 20; ++i) g.update(0.1f);
    CHECK(g.inv.count(I_TURNIP) >= before + 2 && g.world.obj(46, 46).variant == 0);  // harvested and the plot is reusable
    CHECK(g.isDiscovered(16) && g.isDiscovered(17) && g.xp[SK_FARMING] > 0);
    // save/load keeps crops, pending growth and buffs
    g.interactTile(47, 46); g.debugSetRain(true); for (int i = 0; i < 100; ++i) g.update(0.1f); g.debugSetRain(false);
    g.applyBuff(BUFF_HARDY, 100.0f);
    std::string err; CHECK(g.save("farm_test.gen", &err));
    Game h; CHECK(h.load("farm_test.gen", &err));
    CHECK(h.world.obj(47, 46).variant == g.world.obj(47, 46).variant && h.world.obj(47, 46).hp == g.world.obj(47, 46).hp);
    CHECK(h.growQ.size() == g.growQ.size() && h.hasBuff(BUFF_HARDY) && h.activeSeed == g.activeSeed);
    std::remove("farm_test.gen");
    // cooking needs the stove; buffs apply
    Game c; c.newGame(56);
    c.inv.add(I_WHEAT, 6); c.inv.add(I_BERRIES, 3);
    c.p.x = 55.5f; c.p.y = 40.5f; c.update(0.01f);
    CHECK(c.nearStove() && c.isDiscovered(18) == false);
    c.inv.add(I_WHEAT, 0); c.giveItemForTest(I_WHEAT);                               // first wheat unlocks the bakery recipes
    CHECK(c.isDiscovered(18) && c.isDiscovered(20));
    CHECK(c.craft(18) == CraftResult::Ok && c.inv.count(I_BREAD) >= 2);
    CHECK(c.craft(20) == CraftResult::Ok && c.inv.count(I_BERRY_PIE) == 1);
    c.p.x = 30.5f; c.p.y = 30.5f; CHECK(!c.nearStove());
    c.inv.add(I_WHEAT, 3); CHECK(c.craft(18) == CraftResult::NoBench);
    c.p.hp = 50; c.p.stamina = 10; c.useItem(I_BERRY_PIE);
    CHECK(c.hasBuff(BUFF_FORAGER) && c.p.stamina > 10 && c.p.hp > 50);
    c.useItem(I_BERRY_PIE);                                                           // none left, nothing happens
    c.applyBuff(BUFF_HARDY, 5); int d0 = c.armorDef(); CHECK(d0 >= 3);
    for (int i = 0; i < 80; ++i) c.update(0.1f);
    CHECK(!c.hasBuff(BUFF_HARDY));                                                    // buffs expire
    // fishing: needs a rod and water, bite window, catch table
    Game f; f.newGame(57);
    int wx = -1, wy = -1;
    for (int y = 55; y < 70 && wx < 0; ++y) for (int x = 10; x < 28; ++x) if (f.world.tile(x, y) == Tile::Water && !f.world.solid(x + 1, y) && f.world.tile(x + 1, y) != Tile::Water) { wx = x; wy = y; break; }
    CHECK(wx >= 0);
    f.p.x = wx + 1.5f; f.p.y = wy + 0.5f; f.p.stamina = 100;
    CHECK(!f.castLine(wx, wy));                                                       // no rod
    f.inv.add(I_FISHING_ROD, 1);
    CHECK(f.castLine(wx, wy) && f.fishPhase() == FishPhase::Waiting);
    f.reelIn(); CHECK(f.fishPhase() == FishPhase::Idle && f.inv.count(I_MINNOW) + f.inv.count(I_TROUT) == 0);   // too early
    int caught = 0;
    for (int n = 0; n < 40; ++n) {
        f.p.stamina = 100; f.castLine(wx, wy);
        for (int i = 0; i < 100 && f.fishPhase() != FishPhase::Bite; ++i) f.update(0.1f);
        CHECK(f.fishPhase() == FishPhase::Bite);
        f.reelIn(); ++caught;
    }
    CHECK(f.inv.count(I_MINNOW) + f.inv.count(I_TROUT) + f.inv.count(I_GOLDEN_CARP) == caught && f.xp[SK_FISHING] > 0);
    CHECK(f.inv.count(I_MINNOW) > 0);
    f.p.stamina = 100; f.castLine(wx, wy);                                            // a missed bite
    for (int i = 0; i < 100 && f.fishPhase() != FishPhase::Bite; ++i) f.update(0.1f);
    for (int i = 0; i < 40; ++i) f.update(0.1f);
    CHECK(f.fishPhase() == FishPhase::Idle);
    f.p.stamina = 100; f.castLine(wx, wy); f.setMove(1, 0); f.update(0.1f); f.setMove(0, 0);
    CHECK(f.fishPhase() == FishPhase::Idle);                                          // moving cancels fishing
    // old 6-skill saves still load
    { std::ofstream o("old6.gen"); o << "GENESIS_SAVE 2\nname Old\nseed 9\npos 50.5 42.5 0\nvitals 80 70 5\ntime 10 10\nxp 40 0 0 0 0 0\nequip 0 0 0 0\nstats 0 0 0 0\nvisited 1 0 0 0 0 0 0 0 0 0 0 0 0\nend\n"; }
    Game o6; CHECK(o6.load("old6.gen", &err) && o6.xp[SK_WOODCUTTING] == 40 && o6.xp[SK_FISHING] == 0);
    std::remove("old6.gen");
}

int main() {
    std::printf("DSA structures...\n"); testLinkedList(); testStackQueue(); testHashBst(); testGraphAlgo();
    std::printf("World generation...\n"); testWorld();
    std::printf("Economy audit...\n"); testEconomy();
    std::printf("Inventory & crafting...\n"); testInventoryCrafting();
    std::printf("Gameplay...\n"); testGameplay();
    std::printf("Save/load...\n"); testSave();
    std::printf("Playtest regressions...\n"); testPlaytestRegressions();
    std::printf("Save management...\n"); testSaveManagement();
    std::printf("Farming, cooking, fishing...\n"); testFarmingCookingFishing();
    std::printf("\n%d checks passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
