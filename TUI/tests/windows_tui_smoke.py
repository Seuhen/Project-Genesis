"""Drive the fullscreen terminal edition through a real Windows pseudo-console.

This is an interactive smoke test, not part of CTest. It checks the title screen,
the campaign HUD, the panel keys, saving, loading, quitting and resizing while the
child process sees a genuine console. It requires the optional `pywinpty` test
dependency (`pip install pywinpty`); the game itself does not use it.
"""

import argparse
from pathlib import Path
import threading
import time

from winpty import PtyProcess


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


class Console:
    def __init__(self, executable, directory, seed, columns=120, rows=35):
        self.directory = Path(directory)
        self.chunks = []
        self.stop = threading.Event()
        self.process = PtyProcess.spawn(
            [str(Path(executable).resolve()), "--seed", str(seed)],
            cwd=str(self.directory), dimensions=(rows, columns))
        self.reader = threading.Thread(target=self._read, daemon=True)
        self.reader.start()

    def _read(self):
        while not self.stop.is_set():
            try:
                data = self.process.read(4096)
            except (EOFError, OSError):
                break
            if not data:
                if not self.process.isalive():
                    break
                continue
            self.chunks.append(data)

    def text(self):
        return "".join(self.chunks)

    def mark(self):
        return len(self.text())

    def wait_for(self, needle, timeout=6.0, start=0):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            if needle in self.text()[start:]:
                return
            if not self.process.isalive():
                raise RuntimeError(f"Genesis exited before showing {needle!r}:\n{self.text()[-2000:]}")
            time.sleep(0.05)
        raise RuntimeError(f"Did not observe {needle!r} within {timeout}s:\n{self.text()[-2000:]}")

    def key(self, *keys, delay=0.28):
        for key in keys:
            self.process.write(key)
            time.sleep(delay)

    def resize(self, columns, rows):
        self.process.setwinsize(rows, columns)
        time.sleep(0.45)

    def exited(self):
        return not self.process.isalive()

    def wait(self, timeout=8.0):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            if not self.process.isalive():
                return self.process.exitstatus
            time.sleep(0.05)
        return None

    def close(self):
        self.stop.set()
        if self.process.isalive():
            self.process.terminate()
        self.process.close()
        (self.directory / "terminal.log").write_text(self.text(), encoding="utf-8")


def read_save(directory):
    slot = Path(directory) / "saves" / "genesis-terminal.genesis"
    require(slot.exists(), "K wrote saves/genesis-terminal.genesis")
    saved = slot.read_text(encoding="ascii")
    require(saved.startswith("GENESIS 3\n"), "The terminal slot uses save version 3")
    require("\neconomy " in saved and "\nmarket" in saved, "The save stores the economy block")
    world = next(line for line in saved.splitlines() if line.startswith("world "))
    economy = next(line for line in saved.splitlines() if line.startswith("economy "))
    catalogue = next(line for line in saved.splitlines() if line.startswith("catalogue "))
    fields = world.split()
    require(fields[1] == "42", "The seed survives a save")
    require(int(catalogue.split()[1]) != 0, "The save stores the recorded resource catalogue")
    return int(fields[2]), int(economy.split()[1]), saved


def first_run(executable, directory):
    console = Console(executable, directory, 42)
    try:
        console.wait_for("Academic Edition 2.0")
        console.wait_for("New adventure")
        console.key("\r")
        console.wait_for("Talk to Mira", 10)
        console.wait_for("Coins: 30")

        console.key("?")
        console.wait_for("talk or inspect")
        console.wait_for("K: save | L: load")
        console.key("\x1b")
        console.key("x")
        console.wait_for("DSA Inspector")
        console.wait_for("Recipe BST")
        console.key("\x1b")
        f2_mark = console.mark()
        console.key("\x1bOQ")  # F2 should also open the Inspector.
        console.wait_for("DSA Inspector", start=f2_mark)
        console.key("\x1b")

        console.key("m")
        console.wait_for("Regional map")
        console.key("\x1b")
        console.key("i")
        console.wait_for("Inventory and equipment")
        console.key("\x1b")
        console.key("j")
        console.wait_for("Known recipe journal")
        console.key("\x1b")

        # Step beside Mira, then trade one Charcoal and sell it back.
        console.key("w", delay=0.5)
        console.key("b")
        console.wait_for("Market | Mira")
        console.key("\x1b[B", "\r")  # Charcoal is the second offer by name.
        console.wait_for("Confirm trade")
        console.key("y", delay=0.6)
        console.wait_for("Coins: 22")
        console.key("\t")
        console.wait_for("Market | Mira | Sell")
        console.key("\r")
        console.wait_for("Confirm trade")
        console.key("y", delay=0.6)
        console.wait_for("Coins: 24")
        console.key("\x1b")

        console.key("t")
        console.wait_for("Welcome to Brackenvale", 8)
        console.key("\r")

        # Record a resource, then inspect it in the journal's field guide.
        console.key("e", delay=0.6)
        console.wait_for("Gathered Chamomile")
        console.key("j")
        console.wait_for("Known recipe journal")
        console.key("\t")
        console.wait_for("Field guide | recorded resources")
        console.wait_for("Chamomile")
        console.wait_for("Recorded 1 of 11 resource species.")
        console.wait_for("Harvest: Chamomile x1")
        console.wait_for("Regrows in 8 turns.")
        console.key("\x1b")

        console.key("k", delay=0.8)  # K saves.
        console.wait_for("Saved to")
        turn, coins, saved = read_save(directory)
        require(turn == 2, f"Moving to Mira and gathering advanced exactly two turns, saved {turn}")
        require(coins == 24, f"Buying and selling Charcoal produced the expected balance, saved {coins}")
        require("inventory 1\n" in saved and "\n9 1\n" in saved, "The gathered Chamomile is in the inventory")
        require("\ncatalogue " in saved, "The save stores the resource catalogue section")

        console.resize(60, 24)
        console.wait_for("Wayfarer")
        console.key("q")
        console.wait_for("Quit Genesis")
        console.wait_for("The session will end.")
        console.wait_for("Save with K first")
        console.wait_for("continue later.")
        console.key("n")
        require(not console.exited(), "A narrow quit prompt wraps without leaving the screen")
        console.resize(120, 35)
        console.resize(30, 12)
        console.wait_for("Resize to at least")
        console.resize(120, 35)

        console.key("q")
        console.wait_for("Quit Genesis")
        console.wait_for("The session will end.")
        console.wait_for("continue later.")
        console.key("n")
        require(not console.exited(), "Cancelling the quit prompt keeps the session")
        console.key("q")
        console.wait_for("Quit Genesis")
        console.key("y")
        require(console.wait() == 0, "Confirming quit exits cleanly")
    finally:
        console.close()


def second_run(executable, directory):
    console = Console(executable, directory, 7, columns=100, rows=30)
    try:
        console.wait_for("Continue saved adventure")
        console.key("\x1b[B", "\r")  # Down, Enter: Continue.
        console.wait_for("Loaded", 10)
        console.wait_for("Turn 2")
        console.key("s", delay=0.6)  # Leave the saved position and advance a turn.
        console.wait_for("Turn 3")
        reload_mark = console.mark()
        console.key("l", delay=0.8)  # L reloads the slot.
        console.wait_for("at turn 2.", start=reload_mark)
        console.wait_for("Turn 2", start=reload_mark)
        console.key("j")
        console.wait_for("Known recipe journal")
        console.key("\t")
        console.wait_for("Field guide | recorded resources")
        console.wait_for("Chamomile")
        console.wait_for("Recorded 1 of 11 resource species.")
        console.key("\x1b")
        console.key("q", "y")
        require(console.wait() == 0, "The loaded session exits cleanly")
    finally:
        console.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--workdir", type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    directory = args.workdir or root / "build" / "tui-smoke"
    directory.mkdir(parents=True, exist_ok=True)
    for leftover in directory.glob("saves/*"):
        leftover.unlink()
    first_run(args.executable.resolve(), directory)
    second_run(args.executable.resolve(), directory)
    print(f"Windows terminal smoke passed; isolated save: {directory / 'saves'}")


if __name__ == "__main__":
    main()
