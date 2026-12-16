# DSA guide

The assessed operations are handwritten C++17. FTXUI performs terminal presentation; the separate Raylib sibling renders the graphical edition. C++ strings, streams, fixed-size utility values and `std::optional` for individual hash-slot lifetimes support the code without providing the assessed structures.

| Implementation | Invariant and operations | Complexity and use |
| --- | --- | --- |
| `Array2D<T, Rows, Columns>` | Native contiguous rows; signed checked coordinate lookup, set and fill. | Read, set and bounds check O(1); fill and storage O(R×C). World terrain, resource records and vertex map. |
| `SinglyLinkedList<T>` | Head, tail and count describe an owning node chain; tail’s `next` is null. Append, iterate, linear find, erase first match, clear. Empty or exact removal updates head/tail. | Tail append/count O(1); search, erase and traversal O(n); O(n) node storage. Inventory is one positive-quantity node per item ID. |
| `Stack<T, Capacity>` | Active entries are a prefix; push writes at count, pop retrieves count−1. Rejects full/empty operations. | Push, pop, peek O(1), O(H) fixed storage. History evicts its oldest record with a second stack in O(H) when full. A copied stack powers newest-first inspection. |
| `CircularQueue<T, Capacity>` | Front and next-insertion indices wrap modulo capacity; count disambiguates equal indices. | Enqueue, dequeue, front O(1), O(C) storage. Used for BFS frontier, placement flood fill, FIFO world events and the 32-record trade ledger. One turn’s event pass is O(p) in pending events. |
| `UndirectedGraph<V, E>` | Consecutive vertex IDs, one head per vertex, reciprocal edges in a native adjacency-entry pool. Invalid, duplicate and full insertions leave topology unchanged. | Add vertex O(1); connect and enumerate O(degree) of the source; O(V+E) storage. Separate instances serve five local maps and the five-vertex regional graph. |
| `BreadthFirstSearch<V>` | Manual queue, visited and parent arrays. Mark once when enqueued. Backtrack from target to reconstruct the shortest route. | O(V+E) time, O(V) scratch besides graph and output. In Brackenvale, **R** toggles the west-gate route and it is refreshed after each successful move; route queries do not advance time. |
| `BinarySearchTree<Key, Value>` | Node owns its key/value; left keys compare smaller, right keys larger. Duplicate keys are rejected. Erase transplants a successor in the two-child case. | Find/insert/erase O(h), worst O(n); in-order traversal/clear O(n) time with O(1) scratch using parent links, O(n) nodes. Recipe IDs and ordered journal. |
| `HashTable<Key, Value, Capacity>` | Linear probing compares complete canonical keys. Empty slots stop lookup, tombstones preserve the search path. Insertion remembers a tombstone but still checks for duplicate keys. | Expected O(1) at low occupied load with a good hash; worst O(C); O(C) slots. Ingredient combination → recipe ID; BST owns the corresponding definition. |
| Manual searching and sorting | Linked-list traversal compares item IDs; insertion sort orders ingredient records and equal IDs merge with overflow checks. The market insertion-sorts its offer rows by name and its sell view by stack value; the engine also exposes price and item-ID order. `find_offer_by_item` binary-searches an ID-sorted offer array and is covered by the economy suite. | Search O(n); ingredient canonicalization O(k²) time and O(k) scratch (`k ≤ 4`); offers O(o²) for at most ten offers; binary search O(log o). |

## Follow one transaction

Experimenting with a Lavender and a Chamomile, in either order, builds the same canonical key. The hash table resolves it to recipe 30; the tree identifies the Herb Sachet definition. The inventory preflights every ingredient and the output stack’s resulting quantity. Any absent output node is allocated before ingredients are removed. On success the game learns ID 30, awards Crafting XP, schedules a turn, processes due events, and pushes one history record. A miss, insufficient inventory, or injected output allocation failure leaves the session unchanged. The same list exchange supports duplicate serialized ingredient records and input/output overlap.

A market purchase preflights the merchant, offer index, quantity, live stock, coin balance and inventory limit. Only then does it add the stack, subtract the price, decrement finite stock, append a trade record and learn a recipe if the offer is a scroll. No turn event is scheduled. A sale additionally rejects equipped tools and the one-off Merchant's Seal or Wayfinder Lantern, then removes the sold units, credits the merchant price and updates lifetime earnings.

## Inspect the live structures

Open **X** or **F2** in the fullscreen terminal. The **Recipe BST** row reports node, root, child-link and leaf counts; the **Ingredient hash** row reports occupied slots, tombstones, collision count and the longest probe; the **Inventory list** row reports node and unit counts; the **Action stack** and **Event queue** rows show the bounded LIFO history and the pending FIFO world events; the **Regional graph** row lists each region's real neighbours and degree; and the **Tile graph and BFS** row shows walkable vertices, edges, and the player's vertex and neighbours. Press **R** in Brackenvale to display the current BFS west-gate route and its step count. The market demonstrates the manual sorting: offer rows are ordered by name and sell views by stack value.


---

## Consolidation addendum (December 2026) — verification against the source

The statements above were checked against `include/genesis/dsa/*.hpp` and every call site. Everything above holds, with the following precisions.

**1. Implemented *and* used by gameplay (confirmed call sites).** `Array2D` (terrain, resources, navigation vertex map), `SinglyLinkedList` (inventory; one node per item ID), `Stack` (bounded action history of 64 with a temporary second stack for eviction), `CircularQueue` (world events, trade ledger, BFS frontier), `BinarySearchTree` (recipe registry), `HashTable` (recipe lookup by canonical ingredient key), `UndirectedGraph` + `BreadthFirstSearch` (tile navigation and the 5-region graph), insertion sorts of ingredient records, market offer rows by name, and sell views by value.

**2. Implemented and unit-tested, but not called by the running game.** `find_offer_by_item` (binary search over offers) is called only from `tests/economy_tests.cpp`. `sort_offers_by_price` and `sort_offers_by_item` are also not called by the UI, which uses the by-name offer sort and the by-value sell-view sort. They are implemented and unit-tested, but they are not used by gameplay.

**3. Standard library inside the project.** Game logic, the DSA headers, persistence and the classic interface use no STL containers. `std::vector<std::string>` appears **only** in the FTXUI-facing presentation layer (`src/tui/layout.cpp`, `main.cpp`, `panels.*`) and in `src/main.cpp` for command-line arguments. `std::optional` and `std::less` are used as small helpers inside the hash table and BST; `std::mt19937` provides seeded placement; `std::min`/`std::max` appear for clamping. No `std::sort`, `std::find`, `std::map`, `std::queue` or `std::stack`. The manual-DSA rule was applied to game logic, while FTXUI itself requires `std::vector<Element>`.

**4. Design contrast with the GUI.** These structures have compile-time capacities and return `false` when full rather than growing; the hash table is open addressing with linear probing and tombstones and never resizes. The GUI uses growable heap structures and separate chaining. See [../../docs/DSA_OVERVIEW.md](../../docs/DSA_OVERVIEW.md).
