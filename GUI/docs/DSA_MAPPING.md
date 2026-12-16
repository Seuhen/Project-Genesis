> **Consolidation note (December 2026).** This is the authors' original mapping, preserved unchanged below.
> It was checked against the source during consolidation. Most rows are confirmed, but three claims are not
> supported by the code: insertion sort is **not** used for hotbar ordering; `ds::linearSearch` and
> `LinkedList::find` are defined but never called; and `Grid2D zoneMap` is an unused spare layer. See
> [DSA_GUIDE.md](DSA_GUIDE.md) section 6 for the verified table, which supersedes this file where they differ.

# Data structures and algorithms -> gameplay

Every structure is hand written under `src/ds/`. Each one is used for a real purpose and can be inspected live with **F3** (DSA Inspector). The inspector reads the actual runtime objects; nothing is simulated.

| Structure | File | Where it is used | Operations demonstrated |
|---|---|---|---|
| 2D array (`Grid2D`) | `ds/grid.hpp` | World tile layer, object layer (resources, depletion state), BFS parent grid | indexed access, bounds check, fill/resize |
| Dynamic array (`DynArray`) | `ds/dynarray.hpp` | Paths, routes, enemy list, floating texts, particles | push, pop, removeAt, swapRemove, copy |
| Linked list | `ds/linked_list.hpp` | **Player inventory** (`Inventory` in `game/items.cpp`) | pushFront/pushBack, insertAt, find, removeIf, removeAt, forEach, destruction, **stable merge sort** (Sort buttons in the Bag) |
| Stack (bounded, array based) | `ds/stack.hpp` | **Backtrack** history of visited landmarks (Backspace / "Go back" pops it); **UI screen stack** (Escape pops menus) | push (drops oldest when full), pop, peek, capacity growth |
| Queue (circular buffer) | `ds/queue.hpp` | **Resource regeneration** (3 FIFO queues by regrow time), **crop growth events** (each watered crop advances a stage when its event is due), **enemy respawns**, **quest chain**, notifications, game events, BFS frontier | enqueue, dequeue, front, wrap-around growth |
| Graph (adjacency lists) | `ds/graph.hpp` | **Landmark network** (13 places joined by roads) | addNode, addEdge, neighbours |
| BFS | `ds/graph.hpp`, `game/world.cpp` | Landmark BFS gives the fewest-hop route for **Travel**; tile-grid BFS gives click-to-walk, approach-to-interact and the per-segment path of Travel | shortest path on unweighted graph, visit order shown in the inspector |
| Binary search tree | `ds/bst.hpp` | **Item registry** and **recipe registry** keyed by id (`Catalog`); in-order traversal gives the sorted journal | insert (median-first so the tree is balanced), find, remove, in-order, height |
| Hash table (djb2, chaining, rehash) | `ds/hashtable.hpp` | Recipes unlocked by cooking/fishing/farming first-obtain events; **Discovered recipes**, **experiment combinations** (sorted ingredient-id key -> recipe), **item-name lookup**, seen items (first-obtain unlocks) | put/get/remove, collisions, rehash at load 0.75 |
| Quick sort | `ds/algo.hpp` | Crafting list ordering (craftable recipes first); **save-slot list** (loadable saves first, newest first) | median-of-three, insertion cutoff |
| Insertion sort | `ds/algo.hpp` | Hotbar ordering, experiment key normalisation | |
| Binary search | `ds/algo.hpp` | Merchant stock lookup by item id (`Game::buyPrice`, 8 goods including seeds) | |
| Linear search | `ds/linked_list.hpp`, `ds/algo.hpp` | Inventory item lookup/count | |
| Merge sort | `ds/linked_list.hpp` | Inventory sorting (name / quantity / type) | |

## Consistency guarantees (tested)
* Inventory `add` returns the overflow; `remove` is all-or-nothing; stacks never exceed 99; at most 24 stacks.
* Crafting removes ingredients, checks room for the product, and **rolls back** if it does not fit.
* Experiments consume nothing. Gathering never destroys a node unless the whole yield fits in the bag.
* Save files are validated completely before they replace the running game.

* Save files are validated completely (by loading into a scratch game) before they are listed or loaded; corrupted, truncated and incompatible files are reported and can be deleted; the previous version of every save is kept as `.bak`.
* Farming state is packed into the object grid (2D array): crop type in `variant`, growth stage and watered flag in `hp`.
