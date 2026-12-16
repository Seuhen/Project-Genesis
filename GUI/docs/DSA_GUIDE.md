# GUI — Data structures and algorithms guide

Every assessed structure in the GUI edition is implemented by hand in `src/ds/` (header-only templates or plain classes). This guide was written by reading those headers and every place they are used. Where the original `DSA_MAPPING.md` disagreed with the code, the code wins; differences are listed in [§6](#6-corrections-to-the-original-dsa_mappingmd).

For the TUI's different design see [../../TUI/docs/DSA_GUIDE.md](../../TUI/docs/DSA_GUIDE.md); for the side-by-side view see [../../docs/DSA_OVERVIEW.md](../../docs/DSA_OVERVIEW.md).

## 1. Design philosophy

The GUI's structures are **growable and heap-based**: `DynArray`, `Queue` and `HashTable` enlarge themselves, so game code never has to guess a capacity. (The TUI makes the opposite choice, with compile-time capacities and no growth; see the comparison document.)

## 2. Structures

| Structure | File | How it works (from the code) | Cost |
|---|---|---|---|
| `DynArray<T>` | `ds/dynarray.hpp` | Heap array with size and capacity; the first growth allocates 8 slots, then capacity doubles; copy constructor and assignment copy the contents | index O(1); `push_back`/`pop_back` amortised O(1); `removeAt` O(n) (shifts left); `swapRemove` O(1) (order not preserved) |
| `Grid2D<T>` | `ds/grid.hpp` | One contiguous row-major block; `at(x,y)` does no bounds check, `in(x,y)` is a separate test | access O(1); space O(W·H) |
| `LinkedList<T>` | `ds/linked_list.hpp` | Singly linked with a **tail pointer**; `pushFront`, `pushBack`, `insertAt`, `removeAt`, `removeIf`, `find`, `sort` | `pushFront`/`pushBack` O(1); `insertAt`/`removeAt`/`removeIf`/`find` O(n); `sort` is a **stable merge sort**, O(n log n) |
| `Stack<T>` | `ds/stack.hpp` | Array-backed LIFO with an optional bound. When a bounded stack is full, `push` **discards the oldest element** by shifting | `push`/`pop`/`top` O(1); `push` into a full bounded stack O(capacity) |
| `Queue<T>` | `ds/queue.hpp` | Circular buffer with head and size; **doubles its capacity** (starting at 8) when full | `enqueue` amortised O(1); `dequeue` O(1) |
| `HashTable<V>` | `ds/hashtable.hpp` | String keys, **djb2** hash, **separate chaining** (new node at bucket head), rehash to `2n+1` buckets when load factor exceeds 0.75; `collisions()` reports chain overlap for the Inspector | `get`/`put` average O(1), worst O(n); rehash O(n), amortised O(1) |
| `BST<T>` | `ds/bst.hpp` | Unbalanced binary search tree keyed by `int`; `insert` replaces the value on a duplicate key; `remove` copies the in-order successor's value; in-order traversal | `insert`/`find`/`remove` O(h): O(log n) when the tree is built balanced, O(n) in the worst case |
| `Graph` | `ds/graph.hpp` | Undirected, adjacency lists (`Edge{to,next}` chains); `bfs(start, goal, out…)` with a parent array and a `Queue`, early exit at the goal | BFS O(V+E); `addEdge` does **not** reject duplicates |

### Algorithms (`ds/algo.hpp`)

| Algorithm | Implementation notes | Cost |
|---|---|---|
| `insertionSort` | Shifts elements right, standard | O(n²) worst, O(n) nearly sorted |
| `quickSort` | Median-of-three pivot, Lomuto partition, falls back to insertion sort when `hi − lo < 12` (ranges of at most 12 elements), recurses on the smaller side so the stack depth stays O(log n) | Average O(n log n), worst O(n²) |
| `binarySearch` | Iterative on a sorted array | O(log n) |
| `linearSearch` | Present as a template | O(n) — **not called by game code** (see §6) |

## 3. Where each structure is used in the running game

Each row was confirmed by locating the declaration or call site (file:line is from the supplied source and will drift).

| Structure | Used for | Where |
|---|---|---|
| `Grid2D<Tile>`, `Grid2D<ObjCell>` | The 100×80 ground layer and the object layer | `game/world.hpp` (`tiles_`, `objs_`) |
| `Grid2D<int>` + `Queue<int>` | Parent grid and frontier of the tile-level BFS used for walking and travel | `game/world.cpp` (pathfinding) |
| `Grid2D<uint8_t>` + `Queue<int>` | Reachability flood fill during world generation | `game/world.cpp` (generation) |
| `Graph` | The 13-landmark connectivity graph; also drawn on the Map tab | `game/world.hpp` (`graph`), `screens.cpp` |
| `Graph::bfs` | Landmark route for `travelTo` | `game/game.cpp` |
| `Stack<int> backtrack` (bounded at 16) | `Backspace` / `goBack()` returns to the previous landmark | `game/game.hpp` |
| `Stack<Scr> screens` | UI menu history; `Esc` pops | `app.hpp` |
| `Queue<RegenEvent> regen[3]` | Three FIFO queues of pending resource regeneration, one per delay class | `game/game.hpp` |
| `Queue<GrowEvent> growQ` | Crops advance a stage when their event is due | `game/game.hpp` |
| `Queue<SpawnEvent> respawns` | Enemy respawns | `game/game.hpp` |
| `Queue<Quest> quests_` | The quest chain; the front is the active quest | `game/game.hpp` |
| `Queue<Notice>`, `Queue<GameEvent>` | On-screen notices and the event hand-off from rules to the renderer | `game/game.hpp` |
| `LinkedList<ItemStack>` | The inventory (24 slots, 99 per stack). Add, count and room checks walk the list by pointer | `game/items.hpp`, `items.cpp` |
| `LinkedList::sort` (merge sort) | Inventory sort by Name / Qty / Type | `game/items.cpp` |
| `BST<ItemDef>`, `BST<Recipe>` | Item and recipe catalogues keyed by ID, built **median-first** from arrays declared in ascending ID order | `game/items.cpp` (`insertBalanced`, `insertBalancedR`) |
| `HashTable<int> itemNames` | Item name → ID | `game/items.hpp` |
| `HashTable<int> combos` | Normalised ingredient key → recipe (experiment lookup) | `game/items.hpp` |
| `HashTable<int> discovered`, `seenItems` | Which recipes and items the player has discovered (`"r<id>"`, `"i<id>"` keys) | `game/game.hpp` |
| `binarySearch` | Merchant price lookup over the shop array, which is stored in ascending item-ID order (verified: IDs 50, 51, 52, 54, 55, 60, 61, 62) | `game/game.cpp` |
| `insertionSort` | Normalising the three experiment ingredients into a canonical key | `game/items.cpp` |
| `quickSort` | Ordering the craftable-recipe list and the save-slot list | `screens.cpp`, `game/savemgr.cpp` |
| `DynArray<T>` | General growable storage (buffs, particles, save list, map route, …) | throughout |

The in-game **DSA Inspector** (`F3` or the **DSA** button) shows the live list, graph, BST, hash table and queues (`screens.cpp`). Genuine captures are in `docs/screenshots/run-2026-12-10/shot_15_dsa_list.png` through `shot_19_dsa_queue.png`.

## 4. Standard-library use

Per source inspection, project code does not use `std::vector`, `std::list`, `std::map`, `std::unordered_map`, `std::stack`, `std::queue`, `std::sort` or similar. What it does include: `<string>` (names, messages), `<filesystem>` (save slot management), `<cstdio>`/`<cstring>`/`<cmath>`/`<cstdint>`, and `<algorithm>` for `std::min` / `std::max` clamping only. Raylib draw and input calls are the presentation library.

## 5. Why these choices

* **Linked-list inventory.** Items are added and removed at runtime, stacks are split and merged, and the merge sort gives a visible, demonstrable use of a classic list algorithm.
* **BST built median-first.** The `BST` class does not rebalance, so the catalogues are inserted from an already-sorted array starting at the middle. This is why item arrays are declared in ascending ID order. Inserting the same data in order would degrade the tree to a list.
* **Chained hash with rehash.** Keys are strings (`"r12"`, normalised ingredient keys), a natural fit for djb2.
* **Queues for time.** Regeneration, growth and respawns are "do this in order when due", so FIFO queues model them directly.
* **Graph + BFS twice.** One BFS routes between landmarks, another routes tiles; both are unweighted shortest paths.

## 6. Corrections to the original `DSA_MAPPING.md`

| Original claim | Finding |
|---|---|
| Insertion sort used for "hotbar ordering" | **Not found.** Insertion sort is used for experiment-key normalisation and as the quicksort small-range fallback. |
| Generic linear search | `ds::linearSearch` exists but has no callers. Searching the inventory is done by hand-written pointer loops over the list. |
| `LinkedList::find` | Defined but not called by game code. |
| `Grid2D zoneMap` | Declared, not persisted, and marked in the source as an unused spare layer. |
| 13 landmarks, 3 regeneration queues, balanced BST build, binary-searched shop | **Confirmed.** |

## 7. Limits of this analysis

Complexities above come from reading the implementations, not from benchmarking. No performance measurements were made. Behaviour of the renderer and Inspector was checked from screenshots only.
