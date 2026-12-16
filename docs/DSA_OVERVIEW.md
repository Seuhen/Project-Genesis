# Data structures and algorithms — combined overview

This is the shared index. The detailed, implementation-specific guides are [TUI/docs/DSA_GUIDE.md](../TUI/docs/DSA_GUIDE.md) and [GUI/docs/DSA_GUIDE.md](../GUI/docs/DSA_GUIDE.md). Everything here was checked against the headers and every call site. Complexities come from reading the implementations; nothing was benchmarked.

**Reading the "Actual application" column:** it lists only uses confirmed in the running game's logic. "Implemented and tested only" means the code exists and a unit test calls it, but gameplay does not.

## 1. Comparison table

| Structure / algorithm | TUI implementation | GUI implementation | Actual application | Complexity |
|---|---|---|---|---|
| **Dynamic array** | None. Fixed-size arrays instead (this is the TUI's capacity policy) | `DynArray<T>` (`ds/dynarray.hpp`): first growth 8, then doubling | GUI only: general growable storage (buffs, particles, save list, map route) | index O(1); `push_back` amortised O(1); `removeAt` O(n) |
| **2D array** | `Array2D<T,R,C>`, compile-time size; `get` returns `nullptr` out of bounds | `Grid2D<T>`, one contiguous row-major block; `at` unchecked | TUI: terrain, resources, navigation vertex map. GUI: 100×80 tile and object layers, BFS parent grid, generation flood-fill | access O(1) |
| **Singly linked list** | `SinglyLinkedList<T>`: `push_back`, `find_if`, `erase_first_if`, `for_each`, `clear` | `LinkedList<T>` with tail pointer: `pushFront`, `pushBack`, `insertAt`, `removeAt`, `removeIf`, `find`, `sort` | Both: the **inventory**. TUI: one node per item ID. GUI: several stacks per item (99 each, 24 slots) | push at tail O(1) (GUI also at head O(1)); search/remove O(n) |
| **Stack** | `Stack<T,N>`, fixed; `push` returns `false` when full | `Stack<T>`, growable, optional bound; a full bounded stack drops the oldest | TUI: action history (capacity 64), evicting the oldest via a second stack. GUI: landmark backtrack (16) and UI screen history | push/pop O(1); TUI eviction O(H); GUI push into a full bounded stack O(capacity) |
| **Queue** | `CircularQueue<T,N>`, fixed ring buffer | `Queue<T>`, circular, doubles when full | TUI: world events, trade ledger, BFS frontier. GUI: 3 regeneration queues, crop growth, respawns, quest chain, notices, events, BFS frontier | enqueue/dequeue O(1) (GUI enqueue amortised) |
| **Hash table** | `HashTable<K,V,N>`: **open addressing, linear probing, tombstones**, fixed capacity, never resizes | `HashTable<V>`: string keys, **djb2**, **separate chaining**, rehash at load > 0.75 to `2n+1` | TUI: recipe lookup by canonical ingredient key (33 of 53 slots used in the Inspector). GUI: item names, experiment combos, discovered-recipe and seen-item sets | average O(1); worst O(n) |
| **Binary search tree** | `BinarySearchTree<K,V>`: parent links, iterative in-order walk, erase relinks the successor node, duplicates rejected, iterative `clear` | `BST<T>` keyed by `int`: recursive, duplicate key replaces the value, erase copies the in-order successor's value | TUI: recipe registry (33 nodes at start). GUI: item and recipe catalogues, built **median-first** so the tree is balanced | O(h): O(log n) if balanced, O(n) worst case. Neither tree rebalances itself |
| **Graph** | `UndirectedGraph<V,E>`: fixed pool, index-based adjacency, rejects duplicate edges and self-loops | `Graph`: growable adjacency lists, does not reject duplicate edges | TUI: tile navigation graph and the 5-region graph (4 edges). GUI: 13-landmark graph | add edge O(1) (TUI checks neighbours, O(deg)) |
| **Breadth-first search** | `BreadthFirstSearch` workspace: visited, parent array, `CircularQueue` frontier, path reconstruction | `Graph::bfs` with early exit, plus a second BFS over the tile grid in `world.cpp` | TUI: navigation, the Brackenvale route toggle, resource-placement reachability. GUI: travel (landmark BFS then tile BFS), world-generation reachability | O(V+E) |
| **Insertion sort** | Ingredient records, market offers by name, sell views by value | Experiment-key normalisation; small-range fallback inside quicksort | Both, as listed | O(n²) worst, O(n) nearly sorted |
| **Quicksort** | None | Median-of-three, Lomuto partition, insertion sort for ranges of at most 12, recurses on the smaller side | GUI: craftable-recipe list ordering, save-slot list ordering | average O(n log n), worst O(n²); stack depth O(log n) |
| **Merge sort** | None | `LinkedList::sort`, stable | GUI: inventory sort by Name / Qty / Type | O(n log n) |
| **Binary search** | `find_offer_by_item` over an ID-sorted offer array | `binarySearch` over the merchant's ID-sorted shop array | **GUI:** merchant price lookup. **TUI: implemented and tested only; gameplay does not call it** | O(log n) |
| **Linear search** | `find_if` and scans | Hand-written pointer loops over the inventory list | Both: inventory lookups. (GUI's generic `linearSearch` and `LinkedList::find` have no callers) | O(n) |

## 2. Standard library used (and not used)

| | TUI | GUI |
|---|---|---|
| STL containers (`vector`, `map`, `queue`, …) | **Only** in the FTXUI-facing presentation layer (`std::vector<std::string>` for text lines and panel rows) and for command-line arguments. None in game logic, the DSA headers, persistence or the classic interface | None |
| `std::sort`, `std::find` and similar | None | None |
| Utilities | `std::optional`, `std::less` as helpers inside the hash table and BST; `std::mt19937` for seeded placement; `std::string`, `std::min`/`std::max` | `std::string`, `<filesystem>` (save slots), `std::min`/`std::max` |
| Presentation library | FTXUI (requires `std::vector<Element>`) | Raylib |

## 3. Design contrast in one paragraph

The TUI chose **fixed, compile-time capacities** and "return false when full", which makes memory use predictable and pushes full-structure handling into the game rules (for example, the action history evicts its own oldest record). The GUI chose **growable structures** so that game code rarely thinks about capacity, and used balanced insertion order, a rehashing hash table and a stable merge sort to keep behaviour efficient. Both are valid designs for the same assessed structures, and neither is a wrapper around a standard container.

## 4. Corrections made to earlier documentation during consolidation

| Where | Original statement | Finding |
|---|---|---|
| `GUI/docs/DSA_MAPPING.md` | Insertion sort used for hotbar ordering | Not found in the code |
| `GUI/docs/DSA_MAPPING.md` | Linear search as a gameplay structure | The generic helpers are unused; inventory loops do the searching |
| `TUI/docs/DSA_GUIDE.md` | Binary search over offers (described as available) | Correct, but only tests call it; now stated explicitly |
| Both | "No STL" | TUI uses `std::vector` in the presentation layer; stated explicitly |

## 5. Gaps

No benchmark data exists for either version. Complexity claims depend on the implementations as read; for example, the hash tables are only O(1) on average, and the BSTs only O(log n) while their data stays reasonably balanced.
