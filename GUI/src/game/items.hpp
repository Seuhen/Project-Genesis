// Item catalogue, recipe catalogue (BST + hash table) and the linked-list Inventory.
#pragma once
#include <string>
#include "../ds/bst.hpp"
#include "../ds/hashtable.hpp"
#include "../ds/linked_list.hpp"
#include "../ds/dynarray.hpp"
#include "common.hpp"

namespace gen {

enum ItemId {
    I_NONE = 0,
    I_OAK = 1, I_PINE = 2, I_MAHOGANY = 3, I_GRANITE = 4, I_LIMESTONE = 5,
    I_BERRIES = 6, I_CHAMOMILE = 7, I_LAVENDER = 8, I_JELLY = 9, I_PELT = 10,
    I_GRANITE_AXE = 20, I_GRANITE_PICK = 21, I_MAHOGANY_AXE = 22, I_LIME_PICK = 23,
    I_OAK_CLUB = 30, I_GRANITE_SPEAR = 31, I_MAHOGANY_BLADE = 32,
    I_OAK_BUCKLER = 40, I_PELT_VEST = 41, I_MAHOGANY_CUIRASS = 42,
    I_BERRY_JAM = 50, I_CHAM_TEA = 51, I_LAV_SALVE = 52, I_TONIC = 53, I_BREAD = 54, I_BANDAGE = 55,
    I_WATERING_CAN = 24, I_FISHING_ROD = 25,
    I_VEG_STEW = 56, I_BERRY_PIE = 57, I_GRILLED_FISH = 58, I_FISH_SKEWER = 59,
    I_TURNIP_SEED = 60, I_CARROT_SEED = 61, I_WHEAT_SEED = 62, I_ANGLER_FEAST = 63,
    I_TURNIP = 65, I_CARROT = 66, I_WHEAT = 67,
    I_MINNOW = 70, I_TROUT = 71, I_GOLDEN_CARP = 72
};
enum BuffType { BUFF_NONE = 0, BUFF_HARDY = 1, BUFF_ENERGETIC = 2, BUFF_FORAGER = 3 };

enum class Cat { Material, Tool, Weapon, Armor, Consumable };
enum class Slot { None = 0, Axe, Pickaxe, Weapon, Armor };
enum class Tag { None, Wood, Stone, Herb, Fruit, Drop, Seed, Crop, Fish };

struct ItemDef {
    int id = 0;
    std::string name, desc;
    Cat cat = Cat::Material;
    Slot slot = Slot::None;
    Tag tag = Tag::None;
    int value = 0;     // coins when sold
    int power = 0;     // tool power / weapon damage / armor defence
    int heal = 0, stamina = 0;
    int buff = 0, buffSec = 0;   // BuffType granted when eaten
};

enum class Unlock { Start, OnItem, OnSkill, Experiment };
struct Ingredient { int item = 0; int qty = 0; };
struct Recipe {
    int id = 0;
    std::string name;
    int out = 0, outQty = 1;
    Ingredient ing[3];
    int nIng = 0;
    bool needsBench = true;
    bool needsStove = false;
    Unlock unlock = Unlock::Start;
    int arg1 = 0, arg2 = 0;      // OnItem: item id. OnSkill: skill, level.
    std::string clue;
};

const char* tagName(Tag t);
const char* catName(Cat c);
const char* slotName(Slot s);

class Catalog {
public:
    Catalog();
    const ItemDef* item(int id) const { return items.find(id); }
    const Recipe* recipe(int id) const { return recipes.find(id); }
    // Looks up an item by display name through the hash table.
    const ItemDef* itemByName(const std::string& n) const;
    // Experiment lookup: returns recipe id for this set of item types (order-independent) or 0.
    int matchCombo(int a, int b, int c) const;
    static std::string comboKey(int a, int b, int c);

    ds::BST<ItemDef> items;
    ds::BST<Recipe> recipes;
    ds::HashTable<int> itemNames;
    ds::HashTable<int> combos;
};

struct ItemStack { int item = 0; int qty = 0; };
constexpr int kStackLimit = 99;
constexpr int kInventorySlots = 24;

enum class SortMode { Name, Quantity, Type };

// Linked-list backed inventory. All mutations keep totals consistent.
class Inventory {
public:
    explicit Inventory(const Catalog* cat) : cat_(cat) {}
    int count(int item) const;
    bool canAdd(int item, int qty) const;
    int add(int item, int qty);          // returns the number that did NOT fit
    bool remove(int item, int qty);      // all-or-nothing
    int slotsUsed() const { return list_.size(); }
    void clear() { list_.clear(); }
    void sortBy(SortMode m);
    const ds::LinkedList<ItemStack>& list() const { return list_; }
    ds::LinkedList<ItemStack>& listMut() { return list_; }
private:
    const Catalog* cat_;
    ds::LinkedList<ItemStack> list_;
};

}
