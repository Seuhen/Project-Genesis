# Project Genesis — overview

## 1. What Genesis is

Genesis is a **classless fantasy sandbox RPG**. The design vision is a living fantasy world where the player is not locked into a character class. They choose their own way of life: explore, gather, craft, experiment with recipes, trade, develop skills, talk to NPCs, take quests, farm, fish, cook, settle somewhere and, optionally, fight. The long-term ambition is a substantial fantasy RPG, not a small academic demonstration.

That is the **design vision**. What each implementation actually delivers is narrower, and is documented separately and honestly in [VERSION_COMPARISON.md](VERSION_COMPARISON.md). In particular, **neither implementation contains housing or an "establish a home" system** (source search: the GUI has an inn where the player rests, and the TUI has wooden furniture only as a trade good, not as something to place). The vision is the shared target, and the two codebases are two different, partial answers to it.

## 2. Context: a Data Structures and Algorithms project

Genesis is the final lab project for **CSC211 — Data Structures and Algorithms**. The course requires the assessed core structures and algorithms (stack, queue, linked list, searching, sorting, binary search tree, graph traversal and so on) to be implemented manually. Ordinary utilities and presentation libraries are permitted. This shapes both codebases: gameplay is used as the *reason* each structure exists, and both versions include a way to inspect those structures live (a DSA Inspector).

## 3. Two independent implementations

| | **TUI** | **GUI** |
|---|---|---|
| Folder | [`TUI/`](../TUI/) | [`GUI/`](../GUI/) |
| Presentation | Full-screen terminal (FTXUI) plus a dependency-free ASCII "classic" mode | Raylib window with procedural pixel art |
| Developed primarily with | OpenCode | Claude |
| Game shape | Turn-based, five-region campaign in four chapters | Real-time, one 100×80 open world with a 15-quest chain |
| DSA style | Fixed-capacity, compile-time sized templates | Growable heap structures |
| Build | CMake ≥ 3.20, FTXUI vendored, offline | CMake ≥ 3.16, Raylib 5.5 fetched or installed |

They are **not** a frontend and a backend of one game, and neither replaces the other. They share a concept and a course, not code. Each was designed, built and tested separately, with its own data-structure implementations, its own game rules, and its own documentation. The repository keeps them in separate trees with separate CMake projects so that each can be built, run and defended on its own. A source-level check confirmed there are no references between the trees: the TUI mentions no Raylib, the GUI mentions no FTXUI, and neither includes files from the other.

(A third experimental browser version made with StepFun exists but is outside the scope of this repository and is not included.)

## 4. Why two implementations exist

The two builds represent two ways of realising the same idea with AI assistance. One emphasises engine design, tests and an inspectable terminal interface. The other emphasises a playable graphical world and a broader set of gameplay activities. Comparing them is itself instructive for a DSA course: the same problems (inventory, recipes, pathfinding, timed events, saving) were solved with different structures and trade-offs. [DSA_OVERVIEW.md](DSA_OVERVIEW.md) lays those choices side by side.

## 5. Where to go next

* Run something: [BUILD_GUIDE.md](BUILD_GUIDE.md), then [`TUI/README.md`](../TUI/README.md) or [`GUI/README.md`](../GUI/README.md).
* Compare: [VERSION_COMPARISON.md](VERSION_COMPARISON.md), [DSA_OVERVIEW.md](DSA_OVERVIEW.md).
* Understand how the work was done: [DEVELOPMENT_OVERVIEW.md](DEVELOPMENT_OVERVIEW.md).
* See what was verified and what was not: [../FINAL_VERIFICATION.md](../FINAL_VERIFICATION.md).
