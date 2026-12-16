#include "items.hpp"
#include "../ds/algo.hpp"

namespace gen {

const char* tagName(Tag t) {
    switch (t) { case Tag::Wood: return "Wood"; case Tag::Stone: return "Stone"; case Tag::Herb: return "Herb";
        case Tag::Fruit: return "Fruit"; case Tag::Drop: return "Creature drop"; case Tag::Seed: return "Seed";
        case Tag::Crop: return "Crop"; case Tag::Fish: return "Fish"; default: return ""; }
}
const char* catName(Cat c) {
    switch (c) { case Cat::Material: return "Material"; case Cat::Tool: return "Tool"; case Cat::Weapon: return "Weapon";
        case Cat::Armor: return "Armor"; default: return "Consumable"; }
}
const char* slotName(Slot s) {
    switch (s) { case Slot::Axe: return "Axe"; case Slot::Pickaxe: return "Pickaxe"; case Slot::Weapon: return "Weapon";
        case Slot::Armor: return "Armor"; default: return ""; }
}

static ItemDef mk(int id, const char* name, const char* desc, Cat cat, Tag tag, int value, Slot slot = Slot::None, int power = 0, int heal = 0, int stam = 0, int buff = 0, int buffSec = 0) {
    ItemDef d; d.buff = buff; d.buffSec = buffSec; d.id = id; d.name = name; d.desc = desc; d.cat = cat; d.tag = tag; d.value = value; d.slot = slot; d.power = power; d.heal = heal; d.stamina = stam;
    return d;
}

static void insertBalanced(ds::BST<ItemDef>& t, const ItemDef* a, int lo, int hi) {
    if (lo > hi) return;
    int mid = (lo + hi) / 2;
    t.insert(a[mid].id, a[mid]);
    insertBalanced(t, a, lo, mid - 1); insertBalanced(t, a, mid + 1, hi);
}
static void insertBalancedR(ds::BST<Recipe>& t, const Recipe* a, int lo, int hi) {
    if (lo > hi) return;
    int mid = (lo + hi) / 2;
    t.insert(a[mid].id, a[mid]);
    insertBalancedR(t, a, lo, mid - 1); insertBalancedR(t, a, mid + 1, hi);
}

static Recipe rcs(int id, const char* name, int out, int outQty, Unlock u, int a1, int a2, const char* clue, int i1, int q1, int i2 = 0, int q2 = 0, int i3 = 0, int q3 = 0);
static Recipe rc(int id, const char* name, int out, int outQty, bool bench, Unlock u, int a1, int a2, const char* clue,
                 int i1, int q1, int i2 = 0, int q2 = 0, int i3 = 0, int q3 = 0) {
    Recipe r; r.id = id; r.name = name; r.out = out; r.outQty = outQty; r.needsBench = bench; r.unlock = u; r.arg1 = a1; r.arg2 = a2; r.clue = clue;
    r.ing[0] = {i1, q1}; r.ing[1] = {i2, q2}; r.ing[2] = {i3, q3};
    r.nIng = 1 + (i2 ? 1 : 0) + (i3 ? 1 : 0);
    return r;
}

static Recipe rcs(int id, const char* name, int out, int outQty, Unlock u, int a1, int a2, const char* clue, int i1, int q1, int i2, int q2, int i3, int q3) {
    Recipe r = rc(id, name, out, outQty, false, u, a1, a2, clue, i1, q1, i2, q2, i3, q3);
    r.needsStove = true; return r;
}

Catalog::Catalog() : itemNames(11), combos(7) {
    // Items are listed in ascending id order so they can be inserted into the BST median-first (balanced).
    const ItemDef defs[] = {
        mk(I_OAK, "Oak Log", "Sturdy, pale timber from oak trees.", Cat::Material, Tag::Wood, 3),
        mk(I_PINE, "Pine Log", "Light, resinous timber. Good for handles and spears.", Cat::Material, Tag::Wood, 3),
        mk(I_MAHOGANY, "Mahogany Log", "Dense red hardwood from the deep grove.", Cat::Material, Tag::Wood, 9),
        mk(I_GRANITE, "Granite", "Speckled grey stone. Hard enough to hold an edge.", Cat::Material, Tag::Stone, 3),
        mk(I_LIMESTONE, "Limestone", "Pale layered rock. Cuts cleanly, needs a pickaxe.", Cat::Material, Tag::Stone, 5),
        mk(I_BERRIES, "Berries", "Sweet red berries. Eat them for +12 stamina, or cook jam.", Cat::Material, Tag::Fruit, 2, Slot::None, 0, 0, 12),
        mk(I_CHAMOMILE, "Chamomile", "Small white flowers with a calming scent.", Cat::Material, Tag::Herb, 4),
        mk(I_LAVENDER, "Lavender", "Purple spikes used in soothing remedies.", Cat::Material, Tag::Herb, 4),
        mk(I_JELLY, "Slime Jelly", "Sticky jelly left by a slime.", Cat::Material, Tag::Drop, 4),
        mk(I_PELT, "Wolf Pelt", "Thick grey fur. Warm and tough.", Cat::Material, Tag::Drop, 10),
        mk(I_GRANITE_AXE, "Granite Hatchet", "Chops wood faster. Can fell mahogany.", Cat::Tool, Tag::None, 25, Slot::Axe, 2),
        mk(I_GRANITE_PICK, "Granite Pickaxe", "Mines faster. Can break limestone.", Cat::Tool, Tag::None, 28, Slot::Pickaxe, 2),
        mk(I_MAHOGANY_AXE, "Mahogany Hatchet", "Master's axe: fastest chopping, extra logs.", Cat::Tool, Tag::None, 60, Slot::Axe, 3),
        mk(I_LIME_PICK, "Limestone Pickaxe", "Master's pick: fastest mining, extra stone.", Cat::Tool, Tag::None, 64, Slot::Pickaxe, 3),
        mk(I_WATERING_CAN, "Watering Can", "Waters crops. Keep it in your bag, then click a dry crop. Rain waters crops too.", Cat::Tool, Tag::None, 20),
        mk(I_FISHING_ROD, "Fishing Rod", "Keep it in your bag, then click water to cast. Click again when a fish bites.", Cat::Tool, Tag::None, 18),
        mk(I_OAK_CLUB, "Oak Club", "A heavy club. Better than bare fists.", Cat::Weapon, Tag::None, 12, Slot::Weapon, 5),
        mk(I_GRANITE_SPEAR, "Granite Spear", "Pine shaft, granite tip. Solid damage.", Cat::Weapon, Tag::None, 34, Slot::Weapon, 8),
        mk(I_MAHOGANY_BLADE, "Mahogany Blade", "A fine blade with a limestone-honed edge.", Cat::Weapon, Tag::None, 85, Slot::Weapon, 12),
        mk(I_OAK_BUCKLER, "Oak Buckler", "Small shield. Reduces damage taken by 2.", Cat::Armor, Tag::None, 22, Slot::Armor, 2),
        mk(I_PELT_VEST, "Pelt Vest", "Warm wolf fur. Reduces damage taken by 4.", Cat::Armor, Tag::None, 45, Slot::Armor, 4),
        mk(I_MAHOGANY_CUIRASS, "Mahogany Cuirass", "Wood and stone plate. Reduces damage taken by 6.", Cat::Armor, Tag::None, 110, Slot::Armor, 6),
        mk(I_BERRY_JAM, "Berry Jam", "Restores 30 stamina and 10 health.", Cat::Consumable, Tag::None, 9, Slot::None, 0, 10, 30),
        mk(I_CHAM_TEA, "Chamomile Tea", "Calming tea. Restores 50 stamina.", Cat::Consumable, Tag::None, 14, Slot::None, 0, 0, 50),
        mk(I_LAV_SALVE, "Lavender Salve", "Soothing salve. Restores 50 health.", Cat::Consumable, Tag::None, 16, Slot::None, 0, 50, 0),
        mk(I_TONIC, "Hearty Tonic", "Restores 60 health and 60 stamina.", Cat::Consumable, Tag::None, 30, Slot::None, 0, 60, 60),
        mk(I_BREAD, "Bread", "Fresh from the market. Restores 35 stamina.", Cat::Consumable, Tag::None, 6, Slot::None, 0, 5, 35),
        mk(I_BANDAGE, "Bandage", "Clean linen. Restores 40 health.", Cat::Consumable, Tag::None, 10, Slot::None, 0, 40, 0),
        mk(I_VEG_STEW, "Veggie Stew", "Hearty stew. Restores 35 health and stamina. Hardy: +3 defence for 3 minutes.", Cat::Consumable, Tag::None, 22, Slot::None, 0, 35, 35, BUFF_HARDY, 180),
        mk(I_BERRY_PIE, "Berry Pie", "Sweet pie. Restores 25 health, 40 stamina. Forager: more bonus drops for 3 minutes.", Cat::Consumable, Tag::None, 24, Slot::None, 0, 25, 40, BUFF_FORAGER, 180),
        mk(I_GRILLED_FISH, "Grilled Fish", "Restores 40 health, 20 stamina. Energetic: stamina recovers much faster for 2.5 minutes.", Cat::Consumable, Tag::None, 20, Slot::None, 0, 40, 20, BUFF_ENERGETIC, 150),
        mk(I_FISH_SKEWER, "Fish Skewer", "A quick snack. Restores 20 health and 30 stamina.", Cat::Consumable, Tag::None, 12, Slot::None, 0, 20, 30),
        mk(I_TURNIP_SEED, "Turnip Seeds", "Plant in a garden plot. Select them, then click an empty plot.", Cat::Material, Tag::Seed, 3),
        mk(I_CARROT_SEED, "Carrot Seeds", "Plant in a garden plot. Select them, then click an empty plot.", Cat::Material, Tag::Seed, 4),
        mk(I_WHEAT_SEED, "Wheat Seeds", "Plant in a garden plot. Select them, then click an empty plot.", Cat::Material, Tag::Seed, 3),
        mk(I_ANGLER_FEAST, "Angler's Feast", "A legendary meal. Restores 70 health and stamina. Energetic for 4 minutes.", Cat::Consumable, Tag::None, 70, Slot::None, 0, 70, 70, BUFF_ENERGETIC, 240),
        mk(I_TURNIP, "Turnip", "Crunchy root. Eat for +8 stamina or cook it.", Cat::Material, Tag::Crop, 7, Slot::None, 0, 0, 8),
        mk(I_CARROT, "Carrot", "Sweet orange root. Eat for +10 stamina or cook it.", Cat::Material, Tag::Crop, 9, Slot::None, 0, 0, 10),
        mk(I_WHEAT, "Wheat", "Golden grain. Bake it into bread and pies at a stove.", Cat::Material, Tag::Crop, 5),
        mk(I_MINNOW, "Minnow", "A tiny silver fish. Fine for a skewer.", Cat::Material, Tag::Fish, 5),
        mk(I_TROUT, "Trout", "A plump lake trout. Grill it at a stove.", Cat::Material, Tag::Fish, 14),
        mk(I_GOLDEN_CARP, "Golden Carp", "A rare golden fish that bites most often at night or in the rain.", Cat::Material, Tag::Fish, 60),
    };
    const int nd = (int)(sizeof(defs) / sizeof(defs[0]));
    insertBalanced(items, defs, 0, nd - 1);
    for (int i = 0; i < nd; ++i) itemNames.put(defs[i].name, defs[i].id);

    const Recipe recs[] = {
        rc(1, "Granite Hatchet", I_GRANITE_AXE, 1, true, Unlock::Start, 0, 0, "", I_PINE, 3, I_GRANITE, 2),
        rc(2, "Granite Pickaxe", I_GRANITE_PICK, 1, true, Unlock::Start, 0, 0, "", I_OAK, 3, I_GRANITE, 3),
        rc(3, "Oak Club", I_OAK_CLUB, 1, true, Unlock::Start, 0, 0, "", I_OAK, 3),
        rc(4, "Berry Jam", I_BERRY_JAM, 1, false, Unlock::Start, 0, 0, "", I_BERRIES, 3),
        rc(5, "Chamomile Tea", I_CHAM_TEA, 1, false, Unlock::Experiment, 0, 0, "A calming flower steeped with something sweet. (Herb + Fruit)", I_CHAMOMILE, 2, I_BERRIES, 1),
        rc(6, "Lavender Salve", I_LAV_SALVE, 1, false, Unlock::Experiment, 0, 0, "Two different fragrant herbs, ground together. (Herb + Herb)", I_LAVENDER, 2, I_CHAMOMILE, 1),
        rc(7, "Hearty Tonic", I_TONIC, 1, false, Unlock::Experiment, 0, 0, "Healers mix both herbs with fruit for a strong tonic. (Herb + Herb + Fruit)", I_LAVENDER, 1, I_CHAMOMILE, 1, I_BERRIES, 2),
        rc(8, "Granite Spear", I_GRANITE_SPEAR, 1, true, Unlock::OnSkill, SK_COMBAT, 2, "Reach Combat level 2 by fighting.", I_PINE, 2, I_GRANITE, 3),
        rc(9, "Oak Buckler", I_OAK_BUCKLER, 1, true, Unlock::OnSkill, SK_CRAFTING, 2, "Reach Crafting level 2 by making things.", I_OAK, 3, I_GRANITE, 2),
        rc(10, "Mahogany Hatchet", I_MAHOGANY_AXE, 1, true, Unlock::OnItem, I_MAHOGANY, 0, "Fell your first mahogany tree.", I_MAHOGANY, 3, I_LIMESTONE, 2),
        rc(11, "Limestone Pickaxe", I_LIME_PICK, 1, true, Unlock::OnItem, I_LIMESTONE, 0, "Break your first limestone.", I_MAHOGANY, 2, I_LIMESTONE, 3, I_GRANITE, 1),
        rc(12, "Pelt Vest", I_PELT_VEST, 1, true, Unlock::OnItem, I_PELT, 0, "Collect a wolf pelt.", I_PELT, 3, I_PINE, 2),
        rc(13, "Mahogany Blade", I_MAHOGANY_BLADE, 1, true, Unlock::OnSkill, SK_COMBAT, 4, "Reach Combat level 4.", I_MAHOGANY, 3, I_LIMESTONE, 2, I_PELT, 1),
        rc(14, "Mahogany Cuirass", I_MAHOGANY_CUIRASS, 1, true, Unlock::OnSkill, SK_CRAFTING, 4, "Reach Crafting level 4.", I_MAHOGANY, 4, I_LIMESTONE, 3, I_PELT, 2),
        rc(15, "Bandage", I_BANDAGE, 2, false, Unlock::OnItem, I_JELLY, 0, "Collect slime jelly.", I_JELLY, 1, I_CHAMOMILE, 1),
        rc(16, "Watering Can", I_WATERING_CAN, 1, true, Unlock::Start, 0, 0, "", I_OAK, 2, I_GRANITE, 1),
        rc(17, "Fishing Rod", I_FISHING_ROD, 1, true, Unlock::Start, 0, 0, "", I_PINE, 3, I_OAK, 1),
        rcs(18, "Bread", I_BREAD, 2, Unlock::OnItem, I_WHEAT, 0, "Harvest your first wheat.", I_WHEAT, 3),
        rcs(19, "Veggie Stew", I_VEG_STEW, 1, Unlock::OnItem, I_CARROT, 0, "Harvest your first carrot.", I_CARROT, 2, I_TURNIP, 1, I_CHAMOMILE, 1),
        rcs(20, "Berry Pie", I_BERRY_PIE, 1, Unlock::OnItem, I_WHEAT, 0, "Harvest your first wheat.", I_WHEAT, 2, I_BERRIES, 3),
        rcs(21, "Grilled Fish", I_GRILLED_FISH, 1, Unlock::OnItem, I_TROUT, 0, "Catch a trout.", I_TROUT, 1, I_LAVENDER, 1),
        rcs(22, "Fish Skewer", I_FISH_SKEWER, 1, Unlock::OnItem, I_MINNOW, 0, "Catch a minnow.", I_MINNOW, 3),
        rcs(23, "Angler's Feast", I_ANGLER_FEAST, 1, Unlock::OnItem, I_GOLDEN_CARP, 0, "Catch a golden carp.", I_GOLDEN_CARP, 1, I_CARROT, 1, I_WHEAT, 1),
    };
    const int nr = (int)(sizeof(recs) / sizeof(recs[0]));
    insertBalancedR(recipes, recs, 0, nr - 1);
    for (int i = 0; i < nr; ++i) {
        if (recs[i].unlock != Unlock::Experiment) continue;
        combos.put(comboKey(recs[i].ing[0].item, recs[i].ing[1].item, recs[i].ing[2].item), recs[i].id);
    }
}

const ItemDef* Catalog::itemByName(const std::string& n) const {
    const int* id = itemNames.get(n);
    return id ? item(*id) : nullptr;
}

std::string Catalog::comboKey(int a, int b, int c) {
    int v[3] = {a, b, c};
    ds::insertionSort(v, 3, [](int x, int y) { return x < y; });
    std::string k;
    for (int i = 0; i < 3; ++i) if (v[i]) { if (!k.empty()) k += '+'; k += std::to_string(v[i]); }
    return k;
}
int Catalog::matchCombo(int a, int b, int c) const {
    const int* r = combos.get(comboKey(a, b, c));
    return r ? *r : 0;
}

// ---------------- Inventory ----------------
int Inventory::count(int item) const {
    int c = 0;
    for (auto* p = list_.head(); p; p = p->next) if (p->value.item == item) c += p->value.qty;
    return c;
}
bool Inventory::canAdd(int item, int qty) const {
    if (qty <= 0) return true;
    long room = 0;
    for (auto* p = list_.head(); p; p = p->next) if (p->value.item == item) room += kStackLimit - p->value.qty;
    room += (long)(kInventorySlots - list_.size()) * kStackLimit;
    return room >= qty;
}
int Inventory::add(int item, int qty) {
    for (auto* p = list_.head(); p && qty > 0; p = p->next) {
        if (p->value.item != item) continue;
        int take = kStackLimit - p->value.qty; if (take > qty) take = qty;
        p->value.qty += take; qty -= take;
    }
    while (qty > 0 && list_.size() < kInventorySlots) {
        int take = qty > kStackLimit ? kStackLimit : qty;
        list_.pushBack(ItemStack{item, take}); qty -= take;
    }
    return qty;
}
bool Inventory::remove(int item, int qty) {
    if (qty <= 0) return true;
    if (count(item) < qty) return false;
    for (auto* p = list_.head(); p && qty > 0; p = p->next) {
        if (p->value.item != item) continue;
        int take = p->value.qty < qty ? p->value.qty : qty;
        p->value.qty -= take; qty -= take;
    }
    while (list_.removeIf([](const ItemStack& s) { return s.qty <= 0; })) {}
    return true;
}
void Inventory::sortBy(SortMode m) {
    const Catalog* cat = cat_;
    switch (m) {
        case SortMode::Quantity:
            list_.sort([](const ItemStack& a, const ItemStack& b) { return a.qty > b.qty; }); break;
        case SortMode::Type:
            list_.sort([cat](const ItemStack& a, const ItemStack& b) {
                const ItemDef* x = cat->item(a.item); const ItemDef* y = cat->item(b.item);
                int cx = x ? (int)x->cat : 99, cy = y ? (int)y->cat : 99;
                return cx != cy ? cx < cy : a.item < b.item; }); break;
        default:
            list_.sort([cat](const ItemStack& a, const ItemStack& b) {
                const ItemDef* x = cat->item(a.item); const ItemDef* y = cat->item(b.item);
                return (x ? x->name : std::string()) < (y ? y->name : std::string()); }); break;
    }
}

}
