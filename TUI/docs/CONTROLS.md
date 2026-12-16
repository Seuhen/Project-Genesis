# TUI — Controls

Taken from the authors' original README and checked against the running program where noted. The full-screen edition needs a real interactive terminal (at least 60×24 is usable, 120×35 shows the full layout).

**Verified by interactive pseudo-terminal runs:** `Enter` (title), `?`, `X`, `F2`, `M`, `I`, `J`, `W`, `B`, `Up/Down`, `Enter`/`Y` (trade confirm), `Tab`, `Esc`, `T`, `E`, `C`, `K`, `L`, `Q`/`N`/`Y` (quit prompt), terminal resize. Other keys are as documented by the authors.

## World

| Key | Action |
| --- | --- |
| WASD / arrow keys | Move, cross roads, approach resources |
| **E** | Gather the first available adjacent resource (north, west, south, east) |
| **G** | Choose an adjacent resource by direction and name |
| **T** | Talk to or inspect the adjacent person or landmark |
| **.** | Wait one turn |
| **R** | Toggle the west-gate BFS route in Brackenvale |
| **U** | Toggle Unicode / ASCII glyphs |

## Panels

| Key | Action |
| --- | --- |
| **B** | Open the market beside Mira, Rowan, Tamsin or Elin |
| **I** | Inventory and equipment |
| **J** | Known-recipe journal (press **Tab** for the resource field guide) |
| **H** | Action history |
| **C** | Crafting (**Enter** reviews a known recipe, **Y** crafts, **E** opens the Experiment Bench) |
| **M** | Regional map and current chapter objective |
| **X** / **F2** | Live DSA Inspector (Up/Down chooses the structure, PgUp/PgDn pages) |
| **? / F1** | Help |
| **Tab** | World/sidebar focus, next market tab, or journal ↔ field guide |
| **Esc** | Close a panel, or open the quit prompt; **Q** also quits |

Panel rows are browsed with **Up/Down** and **Page Up/Down**.

## Market

**Tab** cycles Buy → Sell → Contracts. **Enter** reviews a trade and **Y** confirms it. Trading does not advance the turn.

## Experiment Bench

Accepts up to four ingredient records. **F** reviews the draft and **Y** submits it.

## Saving

**K** saves and **L** loads `saves/genesis-terminal.genesis` in the directory the game was launched from. Both are case-insensitive plain letter keys. The former function-key shortcuts were replaced because IDE terminals can intercept function keys for their own commands; K/L were verified in the VS Code integrated terminal on Windows and in a Windows pseudo-console.

## Command-line options

`--seed N` (0–4294967295), `--ascii`, `--no-mouse`, `--classic`.

## Classic mode

`--classic` is a line-based interface for the original single-region sandbox and accepts redirected input. Example sequence used by the authors and by the consolidation check: `R w e e I . H Q`.
