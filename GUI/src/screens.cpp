// Menus (bag, gear, crafting, skills, journal, map, trade, pause, settings) and the DSA Inspector.
#include "app.hpp"
#include "ui/ui.hpp"
#include "ds/algo.hpp"
#include <cstdio>
#include <string>

using namespace gen;
using ui::button; using ui::text; using ui::textC; using ui::textR;

static void icon(const App& a, int item, float x, float y, float size) {
    const Texture2D& t = art::itemIcon(a.spr, item);
    if (t.id) DrawTexturePro(t, {0, 0, 32, 32}, {x, y, size, size}, {0, 0}, 0, WHITE);
}
static std::string itemStats(const ItemDef& d) {
    std::string s;
    if (d.cat == Cat::Tool) s = d.slot == Slot::None ? std::string("Used automatically from your bag") : std::string(slotName(d.slot)) + " power " + std::to_string(d.power);
    else if (d.cat == Cat::Weapon) s = "Damage " + std::to_string(d.power);
    else if (d.cat == Cat::Armor) s = "Defence " + std::to_string(d.power);
    else if (d.cat == Cat::Consumable) { if (d.heal) s += "+" + std::to_string(d.heal) + " health  "; if (d.stamina) s += "+" + std::to_string(d.stamina) + " stamina"; }
    else if (d.tag != Tag::None) s = std::string("Category: ") + tagName(d.tag);
    return s;
}
static void ingRows(App& a, const Recipe& r, float x, float y) {
    for (int i = 0; i < r.nIng; ++i) {
        const ItemDef* d = a.game.catalog.item(r.ing[i].item);
        int have = a.game.inv.count(r.ing[i].item);
        icon(a, r.ing[i].item, x, y + i * 38, 32);
        text(d->name, x + 40, y + i * 38 + 8, 18, ui::INK);
        std::string q = std::to_string(have) + " / " + std::to_string(r.ing[i].qty);
        textR(q, x + 300, y + i * 38 + 8, 18, have >= r.ing[i].qty ? ui::UGREEN : ui::URED);
    }
}

// ---------------- tabs ----------------
static void tabBag(App& a, Rectangle c) {
    Game& g = a.game;
    ItemStack arr[kInventorySlots]; int n = 0;
    for (auto* p = g.inv.list().head(); p && n < kInventorySlots; p = p->next) arr[n++] = p->value;
    bool found = false; for (int i = 0; i < n; ++i) if (arr[i].item == a.selItem) found = true;
    if (!found) a.selItem = n ? arr[0].item : 0;
    // ---- left column: header, grid, hotbar
    text("Bag  " + std::to_string(n) + "/" + std::to_string(kInventorySlots), c.x, c.y + 2, 22, ui::INK);
    text("Sort:", c.x + 196, c.y + 5, 16, ui::GREY);
    if (button({c.x + 246, c.y, 58, 28}, "Name", true, 0, 15)) g.inv.sortBy(SortMode::Name);
    if (button({c.x + 308, c.y, 48, 28}, "Qty", true, 0, 15)) g.inv.sortBy(SortMode::Quantity);
    if (button({c.x + 360, c.y, 56, 28}, "Type", true, 0, 15)) g.inv.sortBy(SortMode::Type);
    if (ui::hit({c.x + 246, c.y, 170, 28})) ui::tip("Merge sort", "Sorts the linked-list inventory by relinking nodes (stable merge sort).");
    for (int i = 0; i < kInventorySlots; ++i) {
        Rectangle r = {c.x + (i % 6) * 68.0f, c.y + 40 + (i / 6) * 68.0f, 64, 64};
        bool sel = i < n && arr[i].item == a.selItem;
        ui::inset(r, sel ? Color{120, 90, 46, 255} : Color{74, 54, 40, 255});
        if (sel) DrawRectangleLinesEx(r, 3, ui::UGOLD);
        if (i >= n) continue;
        icon(a, arr[i].item, r.x + 6, r.y + 4, 52);
        textR(std::to_string(arr[i].qty), r.x + 60, r.y + 46, 16, WHITE);
        if (!ui::hit(r)) continue;
        const ItemDef* d = g.catalog.item(arr[i].item);
        ui::tip(d->name, d->desc + "\nClick to select. Double-click or right-click to " + (d->slot != Slot::None ? "equip." : (Game::isUsable(*d) ? "use." : "inspect.")) + " Drag onto a hotbar slot to assign it.");
        if (ui::pressed) {
            a.selItem = arr[i].item; a.dragItem = arr[i].item;
            if (a.lastClickItem == arr[i].item && a.time - a.lastClickT < 0.35f) { g.useItem(arr[i].item); a.dragItem = 0; }
            a.lastClickItem = arr[i].item; a.lastClickT = a.time;
        }
        if (ui::rpressed) g.useItem(arr[i].item);
    }
    text("Hotbar", c.x, c.y + 322, 20, ui::INK);
    text("(keys 1-6)", c.x + 72, c.y + 326, 15, ui::GREY);
    for (int sl = 0; sl < 6; ++sl) {
        Rectangle r = {c.x + sl * 68.0f, c.y + 348, 64, 64};
        bool hov = ui::hit(r);
        ui::inset(r, hov && a.dragItem ? Color{110, 90, 50, 255} : Color{58, 44, 34, 255});
        if (hov && a.dragItem) DrawRectangleLinesEx(r, 3, ui::UGOLD);
        int it = g.hotbar[sl];
        if (it) { int cnt = g.inv.count(it); DrawTexturePro(art::itemIcon(a.spr, it), {0, 0, 32, 32}, {r.x + 8, r.y + 6, 48, 48}, {0, 0}, 0, Color{255, 255, 255, (unsigned char)(cnt > 0 ? 255 : 80)}); if (cnt) textR(std::to_string(cnt), r.x + 60, r.y + 46, 15, WHITE); }
        text(std::to_string(sl + 1), r.x + 5, r.y + 2, 14, Color{230, 210, 170, 255});
        if (!hov) continue;
        if (a.dragItem && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) { g.assignHotbar(sl, a.dragItem); a.dragItem = 0; }
        else if (ui::pressed && !a.dragItem && a.selItem) g.assignHotbar(sl, a.selItem);
        if (ui::rpressed) g.assignHotbar(sl, 0);
        const ItemDef* d = g.catalog.item(it);
        ui::tip(d ? "Slot " + std::to_string(sl + 1) + ": " + d->name : "Hotbar slot " + std::to_string(sl + 1), "Drag an item here, or select an item and click the slot. Right-click clears it.");
    }
    ui::wrap("Tip: food and potions you pick up are pinned to the hotbar automatically.", c.x, c.y + 420, 408, 15, ui::GREY);
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) a.dragItem = 0;
    // ---- right column: item details
    float dx = c.x + 440;
    ui::panel({dx, c.y - 4, 520, 486});
    const ItemDef* d = g.catalog.item(a.selItem);
    if (!d) { ui::wrap("Your bag is empty. Click trees, rocks and plants in the world to gather materials.", dx + 28, c.y + 30, 460, 20, ui::INK); return; }
    ui::inset({dx + 28, c.y + 20, 80, 80});
    icon(a, d->id, dx + 36, c.y + 28, 64);
    text(d->name, dx + 124, c.y + 22, 28, ui::INK);
    text(std::string(catName(d->cat)) + (d->tag != Tag::None ? std::string("  -  ") + tagName(d->tag) : ""), dx + 124, c.y + 56, 17, ui::GREY);
    text("You own: " + std::to_string(g.inv.count(d->id)), dx + 124, c.y + 78, 18, ui::UBROWN);
    float y = ui::wrap(d->desc, dx + 28, c.y + 116, 464, 20, ui::INK);
    std::string st = itemStats(*d);
    if (!st.empty()) { text(st, dx + 28, y + 6, 19, ui::UBROWN); y += 28; }
    text("Sells for " + std::to_string(d->value) + " coins", dx + 28, y + 8, 17, ui::GREY); y += 34;
    std::string used;
    g.catalog.recipes.inorder([&](int id, const Recipe& r) {
        if (!g.isDiscovered(id)) return;
        for (int k = 0; k < r.nIng; ++k) if (r.ing[k].item == d->id) { used += (used.empty() ? "" : ", ") + r.name; break; }
    });
    if (!used.empty()) y = ui::wrap("Used in: " + used, dx + 28, y, 464, 17, ui::UBROWN);
    float by = c.y + 418;
    bool usable = Game::isUsable(*d);
    if (d->slot != Slot::None) { if (button({dx + 28, by, 190, 42}, "Equip", true, 2, 22)) g.useItem(d->id); }
    else if (usable) { if (button({dx + 28, by, 190, 42}, d->cat == Cat::Consumable ? "Use" : "Eat", true, 2, 22)) g.useItem(d->id); }
    else if (d->tag == Tag::Seed) { if (button({dx + 28, by, 190, 42}, "Select to plant", true, 2, 20)) g.useItem(d->id); }
    else text(d->cat == Cat::Tool ? "Tool: keep it in your bag" : "Crafting material", dx + 28, by + 12, 18, ui::GREY);
    if (button({dx + 230, by, 150, 42}, "Pin to hotbar", true, 0, 17)) {
        int slot = -1; for (int sl = 0; sl < 6; ++sl) if (!g.hotbar[sl]) { slot = sl; break; }
        g.assignHotbar(slot < 0 ? 0 : slot, d->id);
    }
    if (button({dx + 392, by, 100, 42}, "Discard 1", true, 1, 16)) g.discard(d->id, 1);
}

static void tabGear(App& a, Rectangle c) {
    Game& g = a.game;
    static const char* nm[4] = {"Axe", "Pickaxe", "Weapon", "Armor"};
    static const char* eff[4] = {"Chops trees faster", "Mines rock faster", "Hits enemies harder", "Takes less damage"};
    for (int s = 0; s < 4; ++s) {
        Rectangle r = {c.x + s * 245.0f, c.y, 230, 170};
        ui::panel(r);
        textC(nm[s], r.x + 115, r.y + 16, 22, ui::INK);
        ui::inset({r.x + 77, r.y + 48, 76, 76});
        const ItemDef* d = g.catalog.item(g.equipped[s]);
        if (d) { icon(a, d->id, r.x + 85, r.y + 54, 64); if (ui::hit({r.x + 77, r.y + 48, 76, 76})) ui::tip(d->name, d->desc + "\n" + itemStats(*d)); }
        textC(d ? d->name : "Empty", r.x + 115, r.y + 130, 16, d ? ui::INK : ui::GREY);
        if (d && button({r.x + 60, r.y + 148, 110, 22}, "Unequip", true, 1, 14)) g.unequip(s);
        (void)eff;
    }
    float y = c.y + 190;
    text("Your stats", c.x, y, 24, ui::INK);
    char b[96];
    std::snprintf(b, sizeof b, "Chop power %d    Mining power %d    Weapon damage %d    Defence %d", g.axePower(), g.pickPower(), g.weaponPower() + (g.level(SK_COMBAT) - 1) / 2, g.armorDef());
    text(b, c.x, y + 34, 20, ui::UBROWN);
    std::snprintf(b, sizeof b, "Max health %d    Max stamina %d", g.maxHp(), g.maxStamina());
    text(b, c.x, y + 64, 20, ui::UBROWN);
    text("Equipment in your bag (click to equip):", c.x, y + 104, 20, ui::INK);
    int k = 0;
    for (auto* p = g.inv.list().head(); p; p = p->next) {
        const ItemDef* d = g.catalog.item(p->value.item);
        if (!d || d->slot == Slot::None) continue;
        Rectangle r = {c.x + (k % 12) * 80.0f, y + 134 + (k / 12) * 80.0f, 72, 72};
        ui::inset(r); icon(a, d->id, r.x + 8, r.y + 8, 56);
        if (ui::hit(r)) { ui::tip(d->name, itemStats(*d) + "\nClick to equip."); if (ui::pressed) { g.useItem(d->id); break; } }
        ++k;
    }
    if (!k) text("None yet. Craft tools, weapons and armor at the Workbench.", c.x, y + 138, 18, ui::GREY);
}

static void tabCraft(App& a, Rectangle c) {
    Game& g = a.game;
    if (button({c.x, c.y - 6, 150, 32}, "Recipes", true, a.craftSub == 0 ? 2 : 0, 18)) a.craftSub = 0;
    if (button({c.x + 156, c.y - 6, 150, 32}, "Experiment", true, a.craftSub == 1 ? 2 : 0, 18)) a.craftSub = 1;
    bool bench = g.nearWorkbench(), stove = g.nearStove();
    text(bench ? "At a Workbench" : (stove ? "At a Cooking Stove" : "Not at a station (Workbench: tools and gear, Stove: cooking)"), c.x + 330, c.y + 2, 18, (bench || stove) ? ui::UGREEN : ui::URED);
    if (a.craftSub == 0) {
        ds::DynArray<int> ids;
        g.catalog.recipes.inorder([&](int id, const Recipe&) { if (g.isDiscovered(id)) ids.push_back(id); });
        if (ids.size()) ds::quickSort(ids.data(), 0, ids.size() - 1, [&](int x, int y) {
            bool cx = g.canCraft(*g.catalog.recipe(x)), cy = g.canCraft(*g.catalog.recipe(y));
            return cx != cy ? cx : x < y; });
        Rectangle list = {c.x, c.y + 40, 400, 440};
        ui::block(list);
        if (ui::hit(list)) { int w = (int)GetMouseWheelMove(); a.recipeScroll -= w; }
        int maxScroll = std::max(0, ids.size() - 8); a.recipeScroll = std::max(0, std::min(maxScroll, a.recipeScroll));
        bool sel = false; for (int i = 0; i < ids.size(); ++i) if (ids[i] == a.selRecipe) sel = true;
        if (!sel && ids.size()) a.selRecipe = ids[0];
        for (int row = 0; row < 8 && a.recipeScroll + row < ids.size(); ++row) {
            int id = ids[a.recipeScroll + row]; const Recipe* r = g.catalog.recipe(id);
            Rectangle rr = {list.x, list.y + row * 55.0f, 400, 51};
            bool can = g.canCraft(*r);
            ui::inset(rr, id == a.selRecipe ? Color{110, 84, 44, 255} : Color{74, 54, 40, 255});
            icon(a, r->out, rr.x + 8, rr.y + 9, 34);
            text(r->name, rr.x + 52, rr.y + 8, 20, can ? Color{250, 238, 210, 255} : Color{170, 160, 148, 255});
            text(can ? "Ready to craft" : (r->needsBench && !bench ? "Needs Workbench" : (r->needsStove && !stove ? "Needs Cooking Stove" : "Missing materials")), rr.x + 52, rr.y + 30, 14, can ? Color{140, 230, 120, 255} : Color{230, 150, 130, 255});
            if (ui::hit(rr) && ui::pressed) a.selRecipe = id;
        }
        if (ids.size() > 8) text("Scroll for more (" + std::to_string(ids.size()) + " recipes)", list.x + 4, list.y + 442, 14, ui::GREY);
        const Recipe* r = g.catalog.recipe(a.selRecipe);
        float dx = c.x + 430;
        ui::panel({dx, c.y + 36, 530, 450});
        if (r) {
            const ItemDef* o = g.catalog.item(r->out);
            ui::inset({dx + 24, c.y + 56, 76, 76}); icon(a, o->id, dx + 32, c.y + 62, 64);
            text(r->name + (r->outQty > 1 ? "  x" + std::to_string(r->outQty) : ""), dx + 116, c.y + 62, 26, ui::INK);
            text(itemStats(*o), dx + 116, c.y + 96, 18, ui::UBROWN);
            float y = ui::wrap(o->desc, dx + 24, c.y + 148, 480, 18, ui::INK);
            text("Materials", dx + 24, y + 6, 20, ui::UBROWN);
            ingRows(a, *r, dx + 24, y + 34);
            std::string why; bool can = g.canCraft(*r, &why);
            float by = c.y + 410;
            if (!can) text(why, dx + 24, by - 28, 16, ui::URED);
            if (button({dx + 24, by, 220, 46}, "Craft", can, 2, 24)) g.craft(r->id);
            if (r->needsBench) text("Requires Workbench", dx + 270, by + 14, 16, ui::GREY);
            else if (r->needsStove) text("Requires Cooking Stove", dx + 270, by + 14, 16, ui::GREY);
        } else text("No recipes known yet.", dx + 24, c.y + 60, 20, ui::INK);
    } else {
        ui::panel({c.x, c.y + 36, 960, 450});
        text("Combine up to three ingredients to discover new recipes. Nothing is consumed while experimenting.", c.x + 24, c.y + 54, 18, ui::INK);
        for (int s = 0; s < 3; ++s) {
            Rectangle r = {c.x + 40 + s * 110.0f, c.y + 100, 90, 90};
            ui::inset(r);
            if (a.exp[s]) { icon(a, a.exp[s], r.x + 11, r.y + 11, 68); if (ui::hit(r)) { ui::tip(g.catalog.item(a.exp[s])->name, "Click to remove."); if (ui::pressed) a.exp[s] = 0; } }
            else textC("+", r.x + 45, r.y + 28, 36, Color{140, 120, 100, 255});
        }
        bool any = a.exp[0] || a.exp[1] || a.exp[2];
        if (button({c.x + 40, c.y + 206, 200, 44}, "Combine", any, 2, 22)) g.experiment(a.exp[0], a.exp[1], a.exp[2], &a.expMsg);
        if (button({c.x + 250, c.y + 206, 80, 44}, "Clear", any, 0, 18)) { a.exp[0] = a.exp[1] = a.exp[2] = 0; }
        if (!a.expMsg.empty()) ui::wrap(a.expMsg, c.x + 40, c.y + 262, 380, 18, ui::UBROWN);
        text("Your ingredients (click to add):", c.x + 440, c.y + 90, 20, ui::INK);
        int k = 0;
        for (auto* p = g.inv.list().head(); p; p = p->next) {
            const ItemDef* d = g.catalog.item(p->value.item);
            if (!d || d->tag == Tag::None) continue;
            Rectangle r = {c.x + 440 + (k % 6) * 78.0f, c.y + 120 + (k / 6) * 78.0f, 72, 72};
            ui::inset(r); icon(a, d->id, r.x + 8, r.y + 6, 56); textR(std::to_string(p->value.qty), r.x + 68, r.y + 54, 14, WHITE);
            if (ui::hit(r)) {
                ui::tip(d->name, std::string("Category: ") + tagName(d->tag));
                if (ui::pressed) { bool in = false; for (int s = 0; s < 3; ++s) if (a.exp[s] == d->id) in = true; if (!in) for (int s = 0; s < 3; ++s) if (!a.exp[s]) { a.exp[s] = d->id; break; } }
            }
            ++k;
        }
        text("Clues", c.x + 40, c.y + 340, 20, ui::UBROWN);
        float y = c.y + 366;
        g.catalog.recipes.inorder([&](int id, const Recipe& r) { if (r.unlock == Unlock::Experiment && !g.isDiscovered(id)) y = ui::wrap("- " + r.clue, c.x + 40, y, 880, 16, ui::INK); });
        if (y == c.y + 366) text("You have found every experimental recipe!", c.x + 40, y, 16, ui::UGREEN);
    }
}

static void tabSkills(App& a, Rectangle c) {
    Game& g = a.game;
    char b[160];
    for (int s = 0; s < SK_COUNT; ++s) {
        Rectangle r = {c.x, c.y + s * 58.0f, 960, 54};
        ui::panel(r);
        int lv = g.level(s), cur, need; g.xpProgress(s, &cur, &need);
        text(skillName(s), r.x + 22, r.y + 7, 24, ui::INK);
        text("Level " + std::to_string(lv), r.x + 22, r.y + 29, 17, ui::UBROWN);
        ui::bar({r.x + 150, r.y + 28, 260, 16}, (float)cur / need, Color{214, 170, 70, 255}, lv >= 10 ? "MAX" : std::to_string(cur) + "/" + std::to_string(need) + " xp");
        switch (s) {
            case SK_WOODCUTTING: case SK_MINING: std::snprintf(b, sizeof b, "+%d damage per hit, %d%% chance of a bonus drop", lv / 3, 6 * (lv - 1)); break;
            case SK_HERBALISM: std::snprintf(b, sizeof b, "%d%% chance of an extra herb or berry", 6 * (lv - 1)); break;
            case SK_CRAFTING: std::snprintf(b, sizeof b, "%d%% chance of a bonus potion or food. Unlocks recipes.", 4 * (lv - 1)); break;
            case SK_COMBAT: std::snprintf(b, sizeof b, "+%d weapon damage, max health %d", (lv - 1) / 2, g.maxHp()); break;
            case SK_FARMING: std::snprintf(b, sizeof b, "%d%% chance of an extra crop per harvest", 8 * (lv - 1)); break;
            case SK_FISHING: std::snprintf(b, sizeof b, "Bites come %d%% sooner, longer reaction window, more rare fish", 5 * (lv - 1)); break;
            default: std::snprintf(b, sizeof b, "Max stamina %d, move speed +%d%%", g.maxStamina(), 2 * (lv - 1)); break;
        }
        text(b, r.x + 440, r.y + 15, 17, ui::INK);
    }
    text("You improve by doing: chop to chop better, fight to fight better. There are no classes.", c.x, c.y + SK_COUNT * 58 + 6, 18, ui::UBROWN);
}

static void tabJournal(App& a, Rectangle c) {
    Game& g = a.game;
    ds::DynArray<int> ids;
    g.catalog.recipes.inorder([&](int id, const Recipe&) { ids.push_back(id); });
    int known = 0; for (int i = 0; i < ids.size(); ++i) if (g.isDiscovered(ids[i])) ++known;
    text("Recipe journal  (" + std::to_string(known) + "/" + std::to_string(ids.size()) + ")", c.x, c.y, 22, ui::INK);
    Rectangle list = {c.x, c.y + 34, 500, 440};
    ui::block(list);
    if (ui::hit(list)) a.journalScroll -= (int)GetMouseWheelMove();
    a.journalScroll = std::max(0, std::min(std::max(0, ids.size() - 8), a.journalScroll));
    for (int row = 0; row < 8 && a.journalScroll + row < ids.size(); ++row) {
        const Recipe* r = g.catalog.recipe(ids[a.journalScroll + row]);
        Rectangle rr = {list.x, list.y + row * 55.0f, 500, 51};
        bool k = g.isDiscovered(r->id);
        ui::inset(rr, k ? Color{74, 54, 40, 255} : Color{58, 48, 42, 255});
        if (k) {
            icon(a, r->out, rr.x + 8, rr.y + 9, 34);
            text(r->name, rr.x + 52, rr.y + 5, 18, Color{250, 238, 210, 255});
            std::string s;
            for (int i = 0; i < r->nIng; ++i) s += (i ? ", " : "") + std::to_string(r->ing[i].qty) + " " + g.catalog.item(r->ing[i].item)->name;
            text(s, rr.x + 52, rr.y + 28, 14, Color{200, 190, 170, 255});
        } else {
            textC("?", rr.x + 25, rr.y + 10, 30, Color{140, 120, 100, 255});
            text("Undiscovered", rr.x + 52, rr.y + 5, 18, Color{180, 168, 150, 255});
            ui::wrap("Clue: " + r->clue, rr.x + 52, rr.y + 26, 440, 13, Color{220, 200, 160, 255});
        }
    }
    float qx = c.x + 530;
    text("Quest log  (" + std::to_string(g.questsDone()) + "/" + std::to_string(g.questsTotal()) + " done)", qx, c.y, 22, ui::INK);
    ui::panel({qx, c.y + 34, 430, 440});
    float y = c.y + 52;
    const Quest* cur = g.currentQuest();
    int shown = 0;
    // completed quests are no longer in the queue; list the ones that remain, then summarise
    text(std::to_string(g.questsDone()) + " quests completed", qx + 24, y, 18, ui::UGREEN); y += 30;
    for (int i = 0; i < g.quests_.size() && shown < 7; ++i, ++shown) {
        const Quest& q = g.quests_.at(i);
        if (i == 0) {
            text("> " + q.title + "  " + std::to_string(q.progress) + "/" + std::to_string(q.need), qx + 24, y, 20, ui::UBROWN); y += 26;
            y = ui::wrap(q.hint, qx + 36, y, 380, 16, ui::INK) + 8;
            text("Reward: " + std::to_string(q.coins) + " coins, " + std::to_string(q.xp) + " " + skillName(q.skill) + " xp", qx + 36, y, 15, ui::GREY); y += 28;
        } else { text("- " + q.title, qx + 24, y, 17, ui::GREY); y += 24; }
    }
    if (!cur) text("Everything done. Explore freely!", qx + 24, y, 18, ui::UGREEN);
}

static void tabMap(App& a, Rectangle c) {
    Game& g = a.game; const World& w = g.world;
    float S = 6.0f; Rectangle m = {c.x, c.y, kWorldW * S, kWorldH * S};
    ui::inset({m.x - 4, m.y - 4, m.width + 8, m.height + 8});
    DrawTexturePro(a.minimap, {0, 0, (float)kWorldW, (float)kWorldH}, m, {0, 0}, 0, WHITE);
    auto pos = [&](int i) { return Vector2{m.x + (w.landmarks[i].x + 0.5f) * S, m.y + (w.landmarks[i].y + 0.5f) * S}; };
    for (int u = 0; u < w.graph.size(); ++u)
        for (const ds::Graph::Edge* e = w.graph.neighbors(u); e; e = e->next) if (u < e->to) DrawLineEx(pos(u), pos(e->to), 2, Color{20, 20, 30, 150});
    for (int i = 0; i + 1 < a.mapRoute.size(); ++i) DrawLineEx(pos(a.mapRoute[i]), pos(a.mapRoute[i + 1]), 4, Color{255, 220, 80, 255});
    int hover = -1;
    for (int i = 0; i < w.graph.size(); ++i) {
        Vector2 p = pos(i); float dx = ui::mouse.x - p.x, dy = ui::mouse.y - p.y;
        bool h = dx * dx + dy * dy < 100; if (h) hover = i;
        DrawCircle((int)p.x, (int)p.y, 8, h ? Color{255, 255, 255, 255} : (i == a.mapSel ? Color{255, 220, 80, 255} : (g.visited(i) ? Color{230, 180, 60, 255} : Color{170, 170, 180, 255})));
        DrawCircleLines((int)p.x, (int)p.y, 8, Color{30, 20, 10, 255});
        if (i == 0 || i >= 4) textC(w.landmarks[i].name, p.x, p.y + 10, 14, WHITE, true);
    }
    Vector2 pp = {m.x + g.p.x * S, m.y + g.p.y * S};
    DrawCircle((int)pp.x, (int)pp.y, 5, Color{255, 50, 50, 255}); DrawCircleLines((int)pp.x, (int)pp.y, 7, WHITE);
    if (hover >= 0) { ui::tip(w.landmarks[hover].name, "Click to plan a route."); if (ui::pressed) { a.mapSel = hover; w.graph.bfs(w.nearestLandmark(g.p.x, g.p.y), hover, a.mapRoute, nullptr); } }
    float rx = c.x + 640;
    ui::panel({rx, c.y - 4, 330, 440});
    text("Travel", rx + 20, c.y + 14, 24, ui::INK);
    text("You are near: " + w.landmarks[w.nearestLandmark(g.p.x, g.p.y)].name, rx + 20, c.y + 46, 16, ui::UBROWN);
    if (a.mapSel >= 0 && a.mapRoute.size()) {
        text("Destination: " + w.landmarks[a.mapSel].name, rx + 20, c.y + 76, 18, ui::INK);
        std::string r;
        for (int i = 0; i < a.mapRoute.size(); ++i) r += (i ? " > " : "") + w.landmarks[a.mapRoute[i]].name;
        text("Shortest route (BFS), " + std::to_string(a.mapRoute.size() - 1) + " hops:", rx + 20, c.y + 108, 16, ui::UBROWN);
        ui::wrap(r, rx + 20, c.y + 130, 290, 16, ui::INK);
        if (button({rx + 20, c.y + 250, 290, 44}, "Travel there", true, 2, 22)) { if (g.travelTo(a.mapSel)) { Scr s; a.screens.pop(s); } }
    } else text("Click a place on the map to plan a route.", rx + 20, c.y + 80, 16, ui::INK);
    const int* top = nullptr; int topv = 0;
    if (g.backtrack.peek()) { topv = *g.backtrack.peek(); top = &topv; }
    if (top) { if (button({rx + 20, c.y + 316, 290, 40}, "Go back: " + w.landmarks[topv].name, true, 0, 16)) { if (g.goBack()) { Scr s; a.screens.pop(s); } } }
    else text("No previous places yet.", rx + 20, c.y + 326, 16, ui::GREY);
    text("Gold dots: visited. Press Backspace to go back anywhere.", rx + 20, c.y + 380, 14, ui::GREY);
}

static void drawMenu(App& a) {
    Rectangle win = {(a.lw - 1040) / 2, (a.lh - 600) / 2, 1040, 600};
    ui::panel(win);
    static const char* names[6] = {"Bag", "Gear", "Craft", "Skills", "Journal", "Map"};
    for (int i = 0; i < 6; ++i) {
        Rectangle r = {win.x + 20 + i * 140.0f, win.y + 16, 134, 38};
        if (button(r, names[i], true, (int)a.tab == i ? 2 : 0, 20)) a.tab = (Tab)i;
    }
    if (button({win.x + win.width - 54, win.y + 16, 34, 38}, "X", true, 1, 20)) { Scr s; a.screens.pop(s); }
    Rectangle c = {win.x + 40, win.y + 80, 960, 500};
    switch (a.tab) {
        case Tab::Bag: tabBag(a, c); break; case Tab::Gear: tabGear(a, c); break; case Tab::Craft: tabCraft(a, c); break;
        case Tab::Skills: tabSkills(a, c); break; case Tab::Journal: tabJournal(a, c); break; default: tabMap(a, c); break;
    }
    if (a.dragItem && ui::down) { const Texture2D& t = art::itemIcon(a.spr, a.dragItem); if (t.id) DrawTexturePro(t, {0, 0, 32, 32}, {ui::mouse.x - 24, ui::mouse.y - 24, 48, 48}, {0, 0}, 0, Color{255, 255, 255, 210}); }
}

static void drawTrade(App& a) {
    Game& g = a.game;
    Rectangle win = {(a.lw - 940) / 2, (a.lh - 560) / 2, 940, 560};
    ui::panel(win);
    text("Bram's Market", win.x + 30, win.y + 22, 30, ui::INK);
    ui::bar({win.x + 640, win.y + 26, 200, 24}, 1, Color{190, 140, 40, 255}, std::to_string(g.p.coins) + " coins");
    if (button({win.x + win.width - 54, win.y + 16, 34, 38}, "X", true, 1, 20)) { Scr s; a.screens.pop(s); }
    text("Buy", win.x + 30, win.y + 74, 22, ui::UBROWN);
    static const int stock[8] = {I_BERRY_JAM, I_CHAM_TEA, I_LAV_SALVE, I_BREAD, I_BANDAGE, I_TURNIP_SEED, I_CARROT_SEED, I_WHEAT_SEED};
    Rectangle buyArea = {win.x + 30, win.y + 106, 420, 410};
    ui::block(buyArea);
    if (ui::hit(buyArea)) a.tradeBuyScroll -= (int)GetMouseWheelMove();
    a.tradeBuyScroll = std::max(0, std::min(8 - 5, a.tradeBuyScroll));
    for (int i = 0; i < 5; ++i) {
        int id = stock[a.tradeBuyScroll + i];
        const ItemDef* d = g.catalog.item(id); int price = g.buyPrice(id);
        Rectangle r = {buyArea.x, buyArea.y + i * 82.0f, 420, 74};
        ui::inset(r); icon(a, d->id, r.x + 10, r.y + 14, 46);
        text(d->name, r.x + 68, r.y + 8, 20, Color{250, 238, 210, 255});
        text(d->tag == Tag::Seed ? "Grows in about 2 minutes if watered" : itemStats(*d), r.x + 68, r.y + 34, 14, Color{200, 190, 170, 255});
        if (button({r.x + 318, r.y + 18, 90, 38}, std::to_string(price) + "c", g.p.coins >= price, 2, 20)) g.buy(d->id, 1);
        if (ui::hit(r)) ui::tip(d->name, d->desc);
    }
    text("Scroll for more", win.x + 30, win.y + 520, 14, ui::GREY);
    text("Sell", win.x + 490, win.y + 74, 22, ui::UBROWN);
    ItemStack sell[kInventorySlots]; int ns = 0;
    for (auto* p = g.inv.list().head(); p && ns < kInventorySlots; p = p->next) { const ItemDef* d = g.catalog.item(p->value.item); if (d && d->value > 0) sell[ns++] = p->value; }
    Rectangle sellArea = {win.x + 490, win.y + 106, 420, 396};
    ui::block(sellArea);
    if (ui::hit(sellArea)) a.tradeSellScroll -= (int)GetMouseWheelMove();
    a.tradeSellScroll = std::max(0, std::min(std::max(0, ns - 6), a.tradeSellScroll));
    for (int row = 0; row < 6 && a.tradeSellScroll + row < ns; ++row) {
        const ItemStack& st = sell[a.tradeSellScroll + row]; const ItemDef* d = g.catalog.item(st.item);
        Rectangle r = {sellArea.x, sellArea.y + row * 66.0f, 420, 60};
        ui::inset(r); icon(a, d->id, r.x + 8, r.y + 10, 40);
        text(d->name + " x" + std::to_string(st.qty), r.x + 56, r.y + 8, 18, Color{250, 238, 210, 255});
        text(std::to_string(d->value) + " coins each", r.x + 56, r.y + 32, 14, Color{200, 190, 170, 255});
        int item = d->id, qty = st.qty;
        if (button({r.x + 270, r.y + 12, 66, 36}, "Sell 1", true, 0, 16)) { g.sell(item, 1); break; }
        if (button({r.x + 342, r.y + 12, 70, 36}, "All", true, 0, 16)) { g.sell(item, qty); break; }
    }
    if (!ns) text("Nothing to sell yet. Gather, farm or fish something!", win.x + 490, win.y + 110, 18, ui::INK);
    else if (ns > 6) text("Scroll for more (" + std::to_string(ns) + " kinds of item)", win.x + 490, win.y + 520, 14, ui::GREY);
    text("Equipped items are not for sale. Resources regrow, so sell freely.", win.x + 30, win.y + 536, 14, ui::GREY);
}

static void drawDialog(App& a) {
    Rectangle win = {(a.lw - 700) / 2, (a.lh - 420) / 2, 700, 420};
    ui::panel(win);
    text("Elder Maren", win.x + 30, win.y + 24, 28, ui::INK);
    ui::wrap(a.game.elderText(), win.x + 30, win.y + 70, 640, 19, ui::INK);
    if (button({win.x + 250, win.y + 350, 200, 44}, "Thank you", true, 0, 22)) { Scr s; a.screens.pop(s); }
}

static void drawPause(App& a) {
    Rectangle win = {(a.lw - 380) / 2, (a.lh - 520) / 2, 380, 520};
    ui::panel(win);
    ui::titleC("PAUSED", win.x + 190, win.y + 30, 24, ui::UBROWN);
    ui::textC("Playing as " + a.game.playerName, win.x + 190, win.y + 68, 18, ui::INK);
    Scr s;
    float x = win.x + 50, w = 280, y = win.y + 100;
    if (button({x, y, w, 46}, "Resume", true, 2, 22)) a.screens.pop(s);
    if (button({x, y + 56, w, 46}, "Save Game", true, 0, 22)) { saveNow(a); refreshSaves(a); a.saveMsg = "Saved to " + a.slotPath; }
    if (button({x, y + 112, w, 46}, "Load Game", true, 0, 22)) { refreshSaves(a); a.saveScroll = 0; a.loadMsg.clear(); a.screens.push(Scr::LoadGame); }
    if (button({x, y + 168, w, 46}, "Settings", true, 0, 22)) a.screens.push(Scr::Settings);
    if (button({x, y + 224, w, 46}, "Controls", true, 0, 22)) a.screens.push(Scr::Controls);
    if (button({x, y + 280, w, 46}, "Quit to Title", true, 1, 22)) { saveNow(a, true); refreshSaves(a); a.inGame = false; a.screens.clear(); a.inspect = false; a.saveMsg.clear(); }
    if (!a.saveMsg.empty()) ui::wrap(a.saveMsg, win.x + 40, win.y + 436, 300, 15, ui::UBROWN);
    ui::textC("Esc to resume", win.x + 190, win.y + 486, 15, ui::GREY);
}

static std::string trimmed(const std::string& s) { size_t b = s.find_first_not_of(' '); if (b == std::string::npos) return ""; size_t e = s.find_last_not_of(' '); return s.substr(b, e - b + 1); }

static void drawNewGame(App& a) {
    Rectangle win = {(a.lw - 600) / 2, (a.lh - 380) / 2, 600, 380};
    ui::panel(win);
    ui::titleC("NEW ADVENTURE", win.x + 300, win.y + 34, 22, ui::UBROWN);
    ui::textC("What is your traveller called?", win.x + 300, win.y + 92, 22, ui::INK);
    int ch = GetCharPressed();
    while (ch > 0) { if (ch >= 32 && ch <= 126 && a.nameInput.size() < 16) a.nameInput += (char)ch; ch = GetCharPressed(); }
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !a.nameInput.empty()) a.nameInput.pop_back();
    Rectangle f = {win.x + 120, win.y + 130, 360, 50};
    ui::inset(f, Color{50, 36, 26, 255}); DrawRectangleLinesEx(f, 2, ui::UGOLD);
    std::string shown = a.nameInput + (((int)(a.time * 2) & 1) ? "_" : " ");
    ui::text(shown, f.x + 14, f.y + 12, 26, Color{250, 240, 215, 255});
    ui::textC("Up to 16 characters", win.x + 300, win.y + 186, 15, ui::GREY);
    int existing = a.saveList.size();
    ui::wrap(existing > 0 ? "Your " + std::to_string(existing) + " existing save" + (existing == 1 ? " is" : "s are") + " safe. This adventure gets a brand-new save slot." : "Your progress is saved automatically in the 'saves' folder.", win.x + 80, win.y + 222, 440, 18, ui::INK);
    bool ok = !trimmed(a.nameInput).empty();
    if (button({win.x + 80, win.y + 290, 260, 50}, "Begin Adventure", ok, 2, 24) || (ok && IsKeyPressed(KEY_ENTER))) startNew(a, trimmed(a.nameInput));
    if (button({win.x + 360, win.y + 290, 160, 50}, "Back", true, 0, 22)) { Scr s; a.screens.pop(s); }
}

static void drawControls(App& a) {
    Rectangle win = {(a.lw - 860) / 2, (a.lh - 600) / 2, 860, 600};
    ui::panel(win);
    ui::titleC("CONTROLS", win.x + 430, win.y + 30, 24, ui::UBROWN);
    struct K { const char* k; const char* d; };
    static const K left[] = {{"W A S D / Arrows", "Move"}, {"Left click", "Gather, use, talk, attack, or walk to a spot"}, {"Hold left click", "Keep working on a tree, rock or plant"}, {"Right click", "Cancel the current action"},
        {"E", "Interact with the nearest object or person"}, {"Space", "Attack the nearest enemy"}, {"1 - 6", "Use or equip the item in a hotbar slot"}, {"Backspace", "Travel back to the previous place"}};
    static const K right[] = {{"Tab / I", "Open the Bag"}, {"C", "Crafting and experiments"}, {"K", "Skills"}, {"J", "Journal and quests"}, {"M", "Map and travel"}, {"F3", "DSA Inspector (for the viva)"}, {"F11", "Fullscreen"}, {"Esc", "Close a window / pause"}};
    text("In the world", win.x + 40, win.y + 80, 24, ui::UBROWN); text("Menus and tools", win.x + 450, win.y + 80, 24, ui::UBROWN);
    for (int i = 0; i < 8; ++i) {
        float y = win.y + 118 + i * 46;
        for (int col = 0; col < 2; ++col) {
            const K& k = col ? right[i] : left[i]; float x = win.x + 40 + col * 410;
            Rectangle chip = {x, y, 150, 34};
            ui::inset(chip, Color{74, 54, 40, 255});
            ui::textC(k.k, chip.x + 75, chip.y + 7, 17, ui::UGOLD);
            ui::wrap(k.d, x + 162, y + 3, 220, 16, ui::INK);
        }
    }
    ui::wrap("Mouse tips: hover anything for a tooltip. In the Bag, drag items onto the hotbar, double-click to use or equip, right-click to use.", win.x + 40, win.y + 500, 780, 17, ui::UBROWN);
    if (button({win.x + 330, win.y + 538, 200, 42}, "Back", true, 0, 22)) { Scr s; a.screens.pop(s); }
}

static void drawLoadGame(App& a) {
    Rectangle win = {(a.lw - 920) / 2, (a.lh - 620) / 2, 920, 620};
    ui::panel(win);
    ui::titleC("LOAD GAME", win.x + 460, win.y + 28, 24, ui::UBROWN);
    Rectangle list = {win.x + 30, win.y + 76, 860, 440};
    ui::block(list);
    int rows = 5, pitch = 88, n = a.saveList.size();
    if (ui::hit(list)) a.saveScroll -= (int)GetMouseWheelMove();
    a.saveScroll = std::max(0, std::min(std::max(0, n - rows), a.saveScroll));
    if (n == 0) ui::textC("No saves yet. Start a New Game from the title screen.", list.x + 430, list.y + 180, 22, ui::INK);
    for (int r = 0; r < rows && a.saveScroll + r < n; ++r) {
        int i = a.saveScroll + r; const saves::Info& in = a.saveList[i];
        Rectangle row = {list.x, list.y + r * (float)pitch, 836, 82};
        bool bad = in.status != saves::Status::Ok;
        ui::inset(row, bad ? Color{92, 46, 40, 255} : (ui::hit(row) ? Color{96, 72, 50, 255} : Color{74, 54, 40, 255}));
        std::string cur = (a.inGame && in.path == a.slotPath) ? "   (current)" : "";
        ui::text(in.name + cur, row.x + 16, row.y + 6, 26, Color{252, 240, 210, 255});
        if (!bad) {
            ui::text(in.location + "   |   Playtime " + saves::formatPlaytime(in.playSeconds) + "   |   Quests " + std::to_string(in.questsDone) + "/" + std::to_string(in.questsTotal), row.x + 16, row.y + 36, 18, Color{222, 210, 186, 255});
            ui::text("Saved " + saves::formatDate(in.savedAt) + "   |   " + std::to_string(in.coins) + " coins", row.x + 16, row.y + 58, 16, Color{180, 168, 148, 255});
            if (button({row.x + 600, row.y + 20, 100, 42}, "Load", true, 2, 20)) { if (loadSlot(a, in.path)) return; }
        } else {
            ui::text(in.status == saves::Status::Incompatible ? "Incompatible save: " + in.error : std::string("Damaged save file: its data could not be read."), row.x + 16, row.y + 38, 17, Color{255, 170, 150, 255});
            ui::text("It cannot be loaded. You can delete it (a .bak backup is deleted too).", row.x + 16, row.y + 58, 15, Color{200, 170, 150, 255});
        }
        if (button({row.x + 712, row.y + 20, 112, 42}, "Delete", true, 1, 20)) { a.deleteIdx = i; a.screens.push(Scr::ConfirmDelete); return; }
    }
    if (n > rows) {   // scrollbar
        float th = list.height * rows / n, ty = list.y + (list.height - th) * a.saveScroll / (float)(n - rows);
        DrawRectangle((int)(list.x + 846), (int)list.y, 8, (int)list.height, Color{120, 100, 80, 120}); DrawRectangle((int)(list.x + 846), (int)ty, 8, (int)th, ui::UBROWN);
    }
    if (!a.loadMsg.empty()) ui::textC(a.loadMsg, win.x + 460, win.y + 524, 18, ui::URED);
    if (button({win.x + 360, win.y + 556, 200, 42}, "Back", true, 0, 22)) { Scr s; a.screens.pop(s); }
}

static void drawConfirmDelete(App& a) {
    Rectangle win = {(a.lw - 560) / 2, (a.lh - 300) / 2, 560, 300};
    ui::panel(win);
    if (a.deleteIdx < 0 || a.deleteIdx >= a.saveList.size()) { Scr s; a.screens.pop(s); return; }
    const saves::Info& in = a.saveList[a.deleteIdx];
    ui::titleC("DELETE SAVE?", win.x + 280, win.y + 32, 22, ui::URED);
    ui::textC(in.name, win.x + 280, win.y + 84, 28, ui::INK);
    if (in.status == saves::Status::Ok) ui::textC(in.location + "  |  " + saves::formatPlaytime(in.playSeconds) + "  |  " + saves::formatDate(in.savedAt), win.x + 280, win.y + 122, 17, ui::UBROWN);
    ui::textC("This cannot be undone.", win.x + 280, win.y + 154, 20, ui::URED);
    Scr s;
    if (button({win.x + 50, win.y + 210, 220, 50}, "Delete forever", true, 1, 22)) {
        saves::remove(in.path);
        if (in.path == a.slotPath) a.slotPath.clear();
        refreshSaves(a); a.deleteIdx = -1; a.screens.pop(s);
    }
    if (button({win.x + 290, win.y + 210, 220, 50}, "Keep it", true, 0, 22)) { a.deleteIdx = -1; a.screens.pop(s); }
}

static void drawSettings(App& a) {
    Rectangle win = {(a.lw - 520) / 2, (a.lh - 440) / 2, 520, 440};
    ui::panel(win);
    textC("Settings", win.x + 260, win.y + 24, 32, ui::INK);
    text("Interface size", win.x + 40, win.y + 100, 20, ui::INK);
    if (button({win.x + 280, win.y + 92, 44, 38}, "-", a.set.uiScalePct > 80, 0, 22)) a.set.uiScalePct -= 10;
    textC(std::to_string(a.set.uiScalePct) + "%", win.x + 365, win.y + 100, 20, ui::UBROWN);
    if (button({win.x + 410, win.y + 92, 44, 38}, "+", a.set.uiScalePct < 150, 0, 22)) a.set.uiScalePct += 10;
    text("Fullscreen (F11)", win.x + 40, win.y + 160, 20, ui::INK);
    if (button({win.x + 340, win.y + 152, 120, 38}, a.set.fullscreen ? "On" : "Off", true, a.set.fullscreen ? 2 : 0, 20)) { a.set.fullscreen = !a.set.fullscreen; ToggleFullscreen(); }
    text("Minimap", win.x + 40, win.y + 220, 20, ui::INK);
    if (button({win.x + 340, win.y + 212, 120, 38}, a.set.minimap ? "On" : "Off", true, a.set.minimap ? 2 : 0, 20)) a.set.minimap = !a.set.minimap;
    text("Interaction hints", win.x + 40, win.y + 280, 20, ui::INK);
    if (button({win.x + 340, win.y + 272, 120, 38}, a.set.hints ? "On" : "Off", true, a.set.hints ? 2 : 0, 20)) a.set.hints = !a.set.hints;
    if (button({win.x + 130, win.y + 360, 260, 46}, "Back", true, 0, 22)) { Scr s; a.screens.pop(s); saveSettings(a); }
}

static void drawScreen(App& a, Scr sc) {
    switch (sc) {
        case Scr::Menu: drawMenu(a); break; case Scr::Trade: drawTrade(a); break; case Scr::Dialog: drawDialog(a); break;
        case Scr::Pause: drawPause(a); break; case Scr::Settings: drawSettings(a); break; case Scr::Controls: drawControls(a); break;
        case Scr::LoadGame: drawLoadGame(a); break; case Scr::NewGame: drawNewGame(a); break; case Scr::ConfirmDelete: drawConfirmDelete(a); break;
    }
}
void drawScreens(App& a) {
    const Scr* top = a.screens.peek();
    if (!top) return;
    DrawRectangle(0, 0, (int)a.lw, (int)a.lh, Color{0, 0, 0, a.inGame ? (unsigned char)140 : (unsigned char)90});
    if (*top == Scr::ConfirmDelete && a.screens.size() > 1) {   // show the list underneath, but make it inert
        Vector2 m = ui::mouse; bool p = ui::pressed, rp = ui::rpressed, d = ui::down;
        ui::mouse = {-9999, -9999}; ui::pressed = ui::rpressed = ui::down = false;
        drawScreen(a, a.screens.fromTop(1));
        ui::mouse = m; ui::pressed = p; ui::rpressed = rp; ui::down = d;
        DrawRectangle(0, 0, (int)a.lw, (int)a.lh, Color{0, 0, 0, 120});
    }
    drawScreen(a, *top);
}

// ---------------- DSA inspector ----------------
struct NP { int key, depth, x, l, r; };
template <class N> static int layoutBst(const N* n, int depth, int& ctr, ds::DynArray<NP>& out) {
    if (!n) return -1;
    int l = layoutBst(n->left, depth + 1, ctr, out);
    NP e; e.key = n->key; e.depth = depth; e.x = ctr++; e.l = l; e.r = -1;
    int me = out.size(); out.push_back(e);
    int r = layoutBst(n->right, depth + 1, ctr, out);
    out[me].r = r;
    return me;
}
static std::string hexId(const void* p) { char b[16]; std::snprintf(b, sizeof b, "0x%03lx", ((unsigned long)(size_t)p >> 4) & 0xfff); return b; }

void drawInspector(App& a) {
    Game& g = a.game; const World& w = g.world;
    Rectangle ip = {a.lw - 600, 56, 590, a.lh - 106};
    DrawRectangleRec(ip, Color{26, 20, 16, 255});
    ui::panel(ip, true);
    static const char* tabs[6] = {"List", "Stack", "Queue", "Graph", "BST", "Hash"};
    textC("DSA Inspector  (live data, F3 to close)", ip.x + ip.width / 2, ip.y + 8, 18, ui::UGOLD);
    for (int i = 0; i < 6; ++i) if (button({ip.x + 10 + i * 94.0f, ip.y + 34, 90, 28}, tabs[i], true, a.inspTab == i ? 2 : 0, 16)) a.inspTab = i;
    float x = ip.x + 16, y = ip.y + 76, W = ip.width - 32;
    Color lt = {240, 230, 210, 255}, dim = {180, 170, 150, 255};
    char b[160];
    if (a.inspTab == 0) {
        std::snprintf(b, sizeof b, "Linked list (Inventory): size %d, head %s", g.inv.list().size(), g.inv.list().head() ? hexId(g.inv.list().head()).c_str() : "null");
        text(b, x, y, 16, lt); y += 22;
        text("Insert: append/merge O(n)   Search: O(n)   Sort: merge sort O(n log n)", x, y, 13, dim); y += 26;
        int k = 0;
        for (auto* p = g.inv.list().head(); p; p = p->next, ++k) {
            Rectangle r = {x + (k % 4) * 140.0f, y + (k / 4) * 72.0f, 116, 56};
            DrawRectangleRec(r, Color{74, 54, 40, 255}); DrawRectangleLinesEx(r, 2, k == 0 ? ui::UGREEN : ui::UGOLD);
            icon(a, p->value.item, r.x + 4, r.y + 4, 28);
            text("x" + std::to_string(p->value.qty), r.x + 36, r.y + 8, 16, lt);
            text(hexId(p), r.x + 6, r.y + 38, 12, dim);
            text(p->next ? "->" + hexId(p->next) : "-> null", r.x + 50, r.y + 38, 12, p->next ? ui::UGOLD : ui::URED);
            if (!p->next) text("TAIL", r.x + 70, r.y - 14, 12, ui::URED);
            if (k == 0) text("HEAD", r.x + 4, r.y - 14, 12, ui::UGREEN);
        }
        if (!k) text("(empty list)", x, y, 16, dim);
    } else if (a.inspTab == 1) {
        std::snprintf(b, sizeof b, "Backtrack stack: size %d, capacity %d (bounded to 16)", g.backtrack.size(), g.backtrack.capacity());
        text(b, x, y, 16, lt); y += 22;
        text("push: entering a new landmark   pop: 'Go back' button   peek: top", x, y, 13, dim); y += 26;
        for (int i = 0; i < g.backtrack.size() && i < 9; ++i) {
            Rectangle r = {x, y + i * 30.0f, 300, 26};
            DrawRectangleRec(r, i == 0 ? Color{110, 84, 44, 255} : Color{74, 54, 40, 255}); DrawRectangleLinesEx(r, 1, ui::UGOLD);
            text((i == 0 ? "TOP  " : "     ") + w.landmarks[g.backtrack.fromTop(i)].name, r.x + 8, r.y + 4, 16, lt);
        }
        if (g.backtrack.empty()) text("(empty: walk between places)", x, y, 16, dim);
        float sy = y + 9 * 30 + 14;
        std::snprintf(b, sizeof b, "UI screen stack: size %d (Escape pops)", a.screens.size());
        text(b, x, sy, 16, lt);
        for (int i = 0; i < a.screens.size() && i < 4; ++i) { static const char* n[] = {"Pause", "Settings", "Menu", "Trade", "Dialog"}; text(std::string(i == 0 ? "TOP " : "    ") + n[(int)a.screens.fromTop(i)], x, sy + 24 + i * 20, 15, ui::UGOLD); }
    } else if (a.inspTab == 2) {
        static const char* cls[3] = {"Regen: herbs/bushes", "Regen: trees", "Regen: rocks"};
        for (int c = 0; c < 3; ++c) {
            std::snprintf(b, sizeof b, "%s  (size %d, front = next to regrow)", cls[c], g.regen[c].size());
            text(b, x, y, 14, lt); y += 18;
            std::string s;
            for (int i = 0; i < g.regen[c].size() && i < 5; ++i) { const RegenEvent& e = g.regen[c].at(i); std::snprintf(b, sizeof b, "[(%d,%d) %ds] ", e.x, e.y, (int)(e.due - g.gameTime())); s += b; }
            text(s.empty() ? "(empty)" : s, x, y, 13, ui::UGOLD); y += 22;
        }
        std::snprintf(b, sizeof b, "Enemy respawn queue (size %d)", g.respawns.size()); text(b, x, y, 14, lt); y += 18;
        std::string s;
        for (int i = 0; i < g.respawns.size() && i < 6; ++i) { std::snprintf(b, sizeof b, "[zone %d in %ds] ", g.respawns.at(i).zone, (int)(g.respawns.at(i).due - g.gameTime())); s += b; }
        text(s.empty() ? "(empty)" : s, x, y, 13, ui::UGOLD); y += 28;
        std::snprintf(b, sizeof b, "Crop growth queue (size %d): a crop advances a stage when its event is due", g.growQ.size()); text(b, x, y, 14, lt); y += 18;
        { std::string gs; for (int i = 0; i < g.growQ.size() && i < 5; ++i) { std::snprintf(b, sizeof b, "[(%d,%d) %ds] ", g.growQ.at(i).x, g.growQ.at(i).y, (int)(g.growQ.at(i).due - g.gameTime())); gs += b; } text(gs.empty() ? "(empty: water a crop)" : gs, x, y, 13, ui::UGOLD); y += 26; }
        std::snprintf(b, sizeof b, "Quest chain (FIFO, size %d): dequeue on completion", g.quests_.size()); text(b, x, y, 14, lt); y += 20;
        for (int i = 0; i < g.quests_.size() && i < 7; ++i) { text((i == 0 ? "FRONT " : "      ") + g.quests_.at(i).title, x, y, 14, i == 0 ? ui::UGREEN : dim); y += 18; }
    } else if (a.inspTab == 3) {
        text("Landmark graph: adjacency lists, BFS shortest path (Map tab)", x, y, 15, lt); y += 22;
        float S = 5.2f, ox = x, oy = y + 4;
        auto pos = [&](int i) { return Vector2{ox + w.landmarks[i].x * S, oy + w.landmarks[i].y * S}; };
        for (int u = 0; u < w.graph.size(); ++u) for (const ds::Graph::Edge* e = w.graph.neighbors(u); e; e = e->next) if (u < e->to) DrawLineEx(pos(u), pos(e->to), 1, Color{150, 140, 120, 200});
        const auto& route = g.route();
        for (int i = 0; i + 1 < route.size(); ++i) DrawLineEx(pos(route[i]), pos(route[i + 1]), 3, ui::UGOLD);
        const auto& order = g.bfsOrder();
        int hover = -1;
        for (int i = 0; i < w.graph.size(); ++i) {
            Vector2 p = pos(i); int vis = -1; for (int k = 0; k < order.size(); ++k) if (order[k] == i) vis = k;
            float dx = ui::mouse.x - p.x, dy = ui::mouse.y - p.y; if (dx * dx + dy * dy < 100) hover = i;
            DrawCircle((int)p.x, (int)p.y, 8, vis >= 0 ? Color{110, 170, 230, 255} : Color{110, 100, 90, 255}); DrawCircleLines((int)p.x, (int)p.y, 8, WHITE);
            if (vis >= 0) textC(std::to_string(vis), p.x, p.y - 6, 12, WHITE);
        }
        float ty = oy + 80 * S + 8;
        text("Blue number = BFS visit order. Gold = route found. Travel via the Map tab.", x, ty, 13, dim); ty += 20;
        if (hover >= 0) {
            std::string s = w.landmarks[hover].name + " -> ";
            for (const ds::Graph::Edge* e = w.graph.neighbors(hover); e; e = e->next) s += w.landmarks[e->to].name + ", ";
            ui::wrap(s, x, ty, W, 14, lt);
        } else if (route.size()) { std::string s = "Route: "; for (int i = 0; i < route.size(); ++i) s += (i ? " > " : "") + w.landmarks[route[i]].name; ui::wrap(s, x, ty, W, 14, lt); }
        else text("Hover a node for its adjacency list.", x, ty, 14, lt);
    } else if (a.inspTab == 4) {
        if (button({x, y - 4, 150, 26}, a.bstWhich == 0 ? "Item registry" : "Recipe registry", true, 0, 14)) a.bstWhich ^= 1;
        ds::DynArray<NP> nodes; int ctr = 0;
        int height, size;
        if (a.bstWhich == 0) { layoutBst(g.catalog.items.root(), 0, ctr, nodes); height = g.catalog.items.height(); size = g.catalog.items.size(); }
        else { layoutBst(g.catalog.recipes.root(), 0, ctr, nodes); height = g.catalog.recipes.height(); size = g.catalog.recipes.size(); }
        std::snprintf(b, sizeof b, "BST: %d nodes, height %d (median-first insertion)", size, height);
        text(b, x + 160, y, 14, lt);
        float sx = W / (float)std::max(1, ctr), oy = y + 50, dy = 62;
        for (int i = 0; i < nodes.size(); ++i) {
            Vector2 p = {x + nodes[i].x * sx + sx / 2, oy + nodes[i].depth * dy};
            if (nodes[i].l >= 0) DrawLineV(p, {x + nodes[nodes[i].l].x * sx + sx / 2, oy + nodes[nodes[i].l].depth * dy}, Color{180, 160, 120, 255});
            if (nodes[i].r >= 0) DrawLineV(p, {x + nodes[nodes[i].r].x * sx + sx / 2, oy + nodes[nodes[i].r].depth * dy}, Color{180, 160, 120, 255});
        }
        for (int i = 0; i < nodes.size(); ++i) {
            Vector2 p = {x + nodes[i].x * sx + sx / 2, oy + nodes[i].depth * dy};
            DrawCircle((int)p.x, (int)p.y, 11, Color{110, 84, 44, 255}); DrawCircleLines((int)p.x, (int)p.y, 11, ui::UGOLD);
            textC(std::to_string(nodes[i].key), p.x, p.y - 6, 11, WHITE);
            float ddx = ui::mouse.x - p.x, ddy = ui::mouse.y - p.y;
            if (ddx * ddx + ddy * ddy < 121) { if (a.bstWhich == 0) { const ItemDef* d = g.catalog.item(nodes[i].key); if (d) ui::tip(d->name, "key " + std::to_string(d->id)); } else { const Recipe* r = g.catalog.recipe(nodes[i].key); if (r) ui::tip(r->name, "recipe " + std::to_string(r->id)); } }
        }
        text("In-order traversal gives sorted ids (journal order). Hover a node for its name.", x, ip.y + ip.height - 30, 13, dim);
    } else {
        if (button({x, y - 4, 200, 26}, a.hashWhich == 0 ? "Discovered recipes" : (a.hashWhich == 1 ? "Experiment combos" : "Item names"), true, 0, 14)) a.hashWhich = (a.hashWhich + 1) % 3;
        const ds::HashTable<int>& t = a.hashWhich == 0 ? g.discovered : (a.hashWhich == 1 ? g.catalog.combos : g.catalog.itemNames);
        std::snprintf(b, sizeof b, "entries %d  buckets %d  load %.2f  collisions %d", t.size(), t.bucketCount(), (float)t.size() / t.bucketCount(), t.collisions());
        text(b, x, y + 28, 15, lt);
        text("djb2 hash, separate chaining, rehash at load 0.75", x, y + 50, 13, dim);
        int rows = 0;
        for (int i = 0; i < t.bucketCount() && rows < 16; ++i) {
            const auto* nd = t.bucketHead(i); if (!nd) continue;
            std::string s = "[" + std::to_string(i) + "] ";
            for (; nd; nd = nd->next) s += nd->key + (nd->next ? " -> " : "");
            text(s, x, y + 76 + rows * 20.0f, 14, t.bucketLength(i) > 1 ? Color{255, 150, 120, 255} : lt);
            ++rows;
        }
        text("Red rows = collisions (several keys share a bucket).", x, ip.y + ip.height - 30, 13, dim);
    }
}
