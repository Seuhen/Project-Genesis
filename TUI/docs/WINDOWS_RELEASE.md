# Genesis Academic Edition 2.0 — Windows terminal edition

Extract the complete release to a writable directory and open `genesis.exe` in Windows Terminal or another VT-capable console. The default build is a full-screen FTXUI application with no installer, network access or asset download. Run it from the extracted directory so the save stays beside the game.

1. At the title screen choose **New adventure**, **Continue saved adventure** or **Quit**.
2. **WASD** or the arrow keys move. **T** talks to an adjacent person or landmark, **E** gathers, and **B** opens the market beside a merchant.
3. **I**, **J**, **H** and **C** open inventory, the recipe journal, action history and crafting. **M** shows the regional map, and **X** or **F2** opens the live DSA Inspector. In the journal, **Tab** opens the resource field guide, which lists every species you have gathered with its map glyph, harvest item and regrowth time.
4. **K** saves to `saves/genesis-terminal.genesis` and **L** reloads it (both case-insensitive, so they also work in the VS Code integrated terminal). Saving uses format 3; copies of version-1 and version-2 saves are imported without rewriting the original file.
5. **?** or **F1** lists the controls, **U** toggles Unicode/ASCII glyphs, and **Esc** or **Q** opens the quit prompt.

If the console cannot run the full-screen edition, launch `genesis.exe --classic` for the dependency-free ASCII interface. The fallback covers the original single-region Brackenvale sandbox and the shared engine, crafting and assessed data structures; the five-region campaign, market, regional map, Inspector and save shortcuts are full-screen features.

## Packaging notes

FTXUI is linked statically. A locally built MSYS2 UCRT64 executable may still need `libgcc_s_seh-1.dll`, `libstdc++-6.dll` and `libwinpthread-1.dll` on `PATH`; those runtime files are not part of this repository. When distributing a compiled build or its source, include `THIRD_PARTY_NOTICES.md` with the full FTXUI MIT notice. No installer or registry changes are used.
