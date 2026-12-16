# Development overview

How the two implementations were built, based on the repository evidence (Git history, development notes and file contents). Statements about *who did what* come from the project owner's description (TUI primarily with OpenCode, GUI primarily with Claude) and the tool-specific configuration used in each project. Nothing here is inferred about individual contributions beyond that.

## 1. Course context and rules that shaped the work

The course rules, as recorded in the project's working notes, were:

* Core data structures, algorithms and their operations must be implemented manually.
* **AI-assisted development was permitted**, subject to the same manual-implementation requirement.
* Ordinary utilities and presentation libraries are permitted.
* The priority was "core DSA first, then gameplay features".

Both implementations followed "manual DSA, tested independently, then integrated into gameplay".

## 2. TUI — developed primarily with OpenCode

| | |
|---|---|
| Tooling | OpenCode, with standing instructions and a project context document (the assistant's configuration and working notes are not part of this repository) |
| Method | Milestone by milestone (01 → 05C.2): each build recorded as "verified locally", then an "independently reviewed and playtested" entry, with the user's playtest feedback noted |
| Records | A development log and handover notes (not included here) and `TUI/docs/TESTING.md` |
| Commits | 12 commits, 1–2 December 2026 (see §4). The log shows later work, up to 9 December, was not committed |

Progression recorded in the development notes and commit subjects: project context and AI-environment setup → foundational linked list → stack and circular queue → first playable world (v0.1) → graph and BFS navigation → seeded resources and regeneration → BST, hash table and recipe registry → crafting, discovery and action history → FTXUI prototype and live integration → (8 Dec) one consolidated `genesis` target with the economy, four merchants and a five-region campaign → (9 Dec) playtest fixes (quit-prompt wrapping), the resource field guide and build cleanup.

## 3. GUI — developed primarily with Claude

| | |
|---|---|
| Tooling | Claude, in a separate project, with handover notes so that a later session could resume (not included here) |
| Method | A playable baseline first, then an "evolution" pass driven by playtest findings, adding features in batches and keeping the headless test suite growing (229 → 371 checks) |
| Commits | 10 commits, 7–9 December 2026 |

Commit subjects, in order: playable baseline (229 checks); "edible berries, explicit hotbar, playtime, save format v2, multi-slot save manager, regression tests"; OFL fonts with new title/load/new-game/controls/delete screens, bag redesign, drag-and-drop hotbar, atmosphere and animation; farming, cooking, fishing, buffs, two new skills and four new quests (371 checks); art and UI for those systems; documentation; three README build-instruction updates for MSYS2; a HUD layout fix and an initial save slot file.

The commit "Core: edible berries, explicit hotbar…" lines up with playtest findings (items with no Use action, unclear hotbar assignment), which is the kind of defect-driven iteration the development notes describe.

## 4. Git facts

| | TUI | GUI |
|---|---|---|
| Commits | 12 | 10 |
| Branches | `main` | `master` |
| Remotes, tags | none | none |
| History complete in the ZIP | Yes (not shallow) | Yes (not shallow) |
| Uncommitted work in the ZIP | **Large: 85 changes against HEAD**, including most of the economy, adventure, persistence, panels, many tests and almost all documentation (they exist only in the working tree) | Small: one modified `.bak` plus ignored runtime files (screenshots, a save, settings) |

The consolidated repository does **not** import either original history; it starts from a single commit.

## 5. Human oversight and integration decisions

Evidence in the repository of human decisions: playtests and their feedback recorded in the TUI log; the instruction to rename every project header to `.hpp` in the GUI (the baseline commit message notes the `.hpp` headers); the decision to retain a dependency-free classic mode in the TUI so the assessed engine runs without FTXUI; the decision to keep the two projects independent; and, in this consolidation, the rule that nothing be rewritten, merged or silently changed.

## 6. Challenges and how they were handled (as recorded)

| Challenge | Handling |
|---|---|
| Whether FTXUI is allowed | Classic fallback keeps the same engine and assessed DSA without it; approval still unconfirmed |
| Title menu "did nothing" under the pseudo-console | Title loop now exits explicitly for all three choices (TUI log, 8 Dec) |
| Quit prompt overflowing the panel | Central `wrap_text_lines` wrapping and header clipping (TUI log, 9 Dec) |
| Playtest bugs in the GUI (berries with no use, bag description overlapping sort controls, unclear hotbar) | Fixed in the 7–8 Dec commits, regression tests added |
| Staying dependency-light on Windows | TUI vendors FTXUI with a SHA-256 pin; GUI statically links `libgcc`/`libstdc++` under MinGW |
| Compiler differences | One GCC 13 portability fix found during consolidation |
| Keeping documents honest | Original documents over-claimed in a few places; corrected with evidence (see the DSA overview and audit) |

## 7. What was not recorded

There are no timing or effort records, no pacing measurements, and no record of what share of any file was written by a person versus an assistant. The report therefore describes tools and process, not proportions.
