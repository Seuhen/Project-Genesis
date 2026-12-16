# TUI vs GUI — version comparison

Both are independent implementations of Genesis. This comparison is based on reading the source of each. "Absent" means a search of the game logic found nothing, so the feature is not implemented in that version.

Verification legend: **T** = covered by automated tests in that version; **S** = exercised by a scripted run or screenshots only; **D** = documented by the authors, not independently checked.

## 1. At a glance

| | TUI | GUI |
|---|---|---|
| Interface | Full-screen terminal (FTXUI 7.0.3), plus ASCII "classic" mode | Raylib 5.5 window, 1280×720 logical UI |
| Primary tooling | OpenCode | Claude |
| Game pacing | Turn-based (a turn passes when you act) | Real-time with a 300-second day |
| Size, production code | ≈ 7.7 k lines (headers 2.2 k + sources 5.5 k) | ≈ 5.1 k lines |
| Size, tests | ≈ 4.0 k lines in 20 files, 19 suites | ≈ 0.5 k lines, 1 file, 371 checks |
| Of which manual DSA | 8 headers, ≈ 1.0 k lines | 9 headers, ≈ 0.4 k lines |
| Build system | CMake ≥ 3.20, Ninja or any generator | CMake ≥ 3.16 |
| External libraries | FTXUI (vendored, offline) | Raylib (installed or fetched from GitHub) |
| Runtime assets | None | Two OFL fonts; all graphics generated in code |
| Executables | `genesis`, `genesis_tests` | `genesis`, `genesis_tests` |
| Licence | MIT (root `LICENSE`) | MIT (root `LICENSE`) |

## 2. Gameplay features

| Feature | TUI | GUI |
|---|---|---|
| Open-world exploration | 5 separate regional maps (40×20 shown for Brackenvale) joined by a regional graph | One 100×80 tile world with 13 landmarks |
| Gathering with tool gating | Yes (T); tools Axe, Pick, Field gear | Yes (T); hatchet and pickaxe tiers |
| Crafting | Yes (T) | Yes (T) |
| Hidden-recipe experimentation | Yes (T), up to 4 ingredient records | Yes (T), 3 ingredients |
| Skills, no classes | 4 skills (Woodcutting, Mining, Herbalism, Crafting) (T) | 8 skills (adds Combat, Exploration, Farming, Fishing) (T) |
| Trading | 4 merchants, buy/sell/contracts, 8 commissions, merchant titles (T) | 1 merchant (Bram), buy/sell (T) |
| NPC interaction | Dialogue per region; story chapters (T) | 2 NPCs (Bram, Elder Maren); quest hints (S) |
| Quests / story | 4 chapters, relic ending (T) | 15-quest chain (T) |
| Farming | Absent | Yes (T) |
| Fishing | Absent | Yes (T) |
| Cooking and buffs | Absent | Yes (T) |
| Combat | Absent | Yes: Slime and Wolf enemies, weapons, armour (S) |
| Day/night, weather | Absent | Yes (S) |
| Housing / "establish a home" | Absent (furniture exists as a trade good only) | Absent (an inn for resting) |
| Save / load | One slot, format 3, F5/F9 (T) | Multi-slot with metadata, autosave, delete (T) |
| In-game DSA Inspector | 8 views (S) | List, graph, BST, hash, queue views (S) |
| Mouse / click control | Optional terminal mouse tracking | Click-to-act, drag-and-drop hotbar |

Neither version implements the entire original vision; the TUI's strengths are structure, economy and story, the GUI's are breadth of activities and presentation.

## 3. Architecture

| | TUI | GUI |
|---|---|---|
| Layering | `dsa` → `game` → `persistence`/`terminal` → `tui` (FTXUI) | `ds` → `game` (library `genesis_core`) → `ui`/`gfx` → `main`/`screens` |
| Graphics-free core | Yes; the classic mode uses it with no FTXUI | Yes; tests build without Raylib |
| State mutation | Rules in `game/`; presentation reads state and dispatches actions | Input becomes intents on `gen::Game`; renderer reads const queries |
| Capacity policy | Compile-time fixed; returns `false` when full | Growable on the heap |
| Error handling in structures | `bool` / `nullptr` results; DSA headers throw nothing and are widely `noexcept` (the game layer has one `std::logic_error` for a navigation capacity overflow) | No exceptions or assertions anywhere; accessors such as `Grid2D::at` do no bounds checking (callers test `in()` first) |
| Testing style | Many small suites by subsystem | One suite with nine groups |
| Presentation testing | Presentation and panel logic tested without a terminal | Rendering not asserted; screenshot tour only |

## 4. Verification summary (consolidation run, Linux)

| | TUI | GUI |
|---|---|---|
| Configure + build | OK, one 3-line portability fix for GCC 13 | OK, unmodified |
| Automated tests | 19/19 suites | 371/371 checks |
| Runtime launch | Real full-screen binary driven in a pseudo-terminal, 21/21 checks | `--selftest` under Xvfb, 35 screenshots, exit 0 |
| Windows cross-build | Builds; imports KERNEL32 and msvcrt only; **not run** | Builds; imports standard Windows DLLs only; **not run** |
| Manual playthrough | Not done | Not done |

See [../FINAL_VERIFICATION.md](../FINAL_VERIFICATION.md) for the full record and limits.

## 5. Similarities

* Both are C++17 and CMake-based, with the DSA kept in a layer that does not depend on the presentation library.
* Both manually implement list, stack, queue, hash table, BST, graph and BFS, plus searching and sorting.
* Both use a linked-list inventory, a BST recipe catalogue, a hash table for ingredient/recipe lookup, queues for timed events and BFS for pathfinding.
* Both ship a live DSA Inspector and versioned text save files, and test the DSA and the game rules without a display.

## 6. Key design differences

* **Hash table:** TUI is open addressing with linear probing, tombstones and fixed capacity; GUI is separate chaining with djb2 and automatic rehash.
* **BST:** TUI keeps parent links, walks iteratively and relinks nodes on erase; GUI is a recursive tree that copies the successor's value, and is built median-first to stay balanced.
* **Stack when full:** TUI `push` fails and the history code evicts the oldest record itself; GUI's bounded stack silently discards the oldest.
* **Inventory:** TUI one list node per item ID; GUI multiple stacks per item (99 per stack, 24 slots).
* **Sorting:** TUI uses insertion sorts for market and ingredient ordering, and has no list sort; GUI has a stable merge sort on the list plus a quicksort with insertion-sort cutoff.
* **Searching:** TUI has a tested binary search that gameplay does not call; GUI's binary search is used by the merchant.
* **Graph:** TUI stores a fixed pool with duplicate rejection; GUI uses a growable adjacency list that does not reject duplicate edges.

## 7. Known limitations of each

**TUI:** no combat, farming, fishing, weather or housing; single save slot; pacing never measured; unit-test only, no automated test of a real Windows console in CI.

**GUI:** only two NPCs and two enemy types; rendering and menus not covered by assertions; the original DSA mapping over-claimed in three places (corrected in `GUI/docs/DSA_GUIDE.md`); Windows build re-run not possible during consolidation; the executable opens a console window alongside the game.
