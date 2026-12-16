#!/usr/bin/env python3
"""Drive the fullscreen TUI through a Linux pseudo-terminal and capture screens.

This is a Linux/POSIX companion to tests/windows_tui_smoke.py. It follows the same
key sequence and checks the same visible text, but uses the standard-library `pty`
module plus the `pyte` terminal emulator (`pip install pyte pillow`) instead of
pywinpty. Besides pass/fail checks, it renders the emulated terminal buffer to PNG
files so the report can use genuine terminal captures.

Usage:
    python3 tests/linux_pty_capture.py <path-to-genesis-executable> <output-dir>

It is not part of CTest, and the game itself does not depend on Python.
Saves are isolated in <output-dir>/run and never touch the repository.
"""

import fcntl
import os
import pty
import re
import select
import signal
import struct
import sys
import termios
import time
from pathlib import Path

import pyte
from PIL import Image, ImageDraw, ImageFont

FONT_PATH = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
FONT_BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"
CELL_W, CELL_H, FONT_SIZE = 10, 20, 16

NAMED = {
    "black": (0, 0, 0), "red": (205, 49, 49), "green": (13, 188, 121), "brown": (229, 229, 16),
    "blue": (36, 114, 200), "magenta": (188, 63, 188), "cyan": (17, 168, 205), "white": (229, 229, 229),
    "brightblack": (102, 102, 102), "brightred": (241, 76, 76), "brightgreen": (35, 209, 139),
    "brightbrown": (245, 245, 67), "brightblue": (59, 142, 234), "brightmagenta": (214, 112, 214),
    "brightcyan": (41, 184, 219), "brightwhite": (255, 255, 255),
}
DEFAULT_FG, DEFAULT_BG = (204, 204, 204), (24, 24, 24)


def color(value, default):
    if value == "default":
        return default
    if value in NAMED:
        return NAMED[value]
    if len(value) == 6:
        try:
            return tuple(int(value[i:i + 2], 16) for i in (0, 2, 4))
        except ValueError:
            pass
    return default


FALLBACKS = [
    "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/truetype/freefont/FreeMono.ttf",
    "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuMathTeXGyre.ttf",
    "/usr/share/fonts/opentype/unifont/unifont.otf",
]


def load_fallbacks():
    from fontTools.ttLib import TTFont
    chain = []
    for path in FALLBACKS:
        if Path(path).exists():
            chain.append((ImageFont.truetype(path, FONT_SIZE), TTFont(path, fontNumber=0).getBestCmap()))
    return chain


def pick_font(chain, ch):
    for font, cmap in chain:
        if ord(ch) in cmap:
            return font
    return chain[0][0]


def render(screen, path):
    chain = load_fallbacks()
    bold = ImageFont.truetype(FONT_BOLD, FONT_SIZE)
    img = Image.new("RGB", (screen.columns * CELL_W, screen.lines * CELL_H), DEFAULT_BG)
    draw = ImageDraw.Draw(img)
    for y in range(screen.lines):
        row = screen.buffer[y]
        for x in range(screen.columns):
            ch = row[x]
            fg, bg = color(ch.fg, DEFAULT_FG), color(ch.bg, DEFAULT_BG)
            if ch.reverse:
                fg, bg = bg, fg
            if bg != DEFAULT_BG:
                draw.rectangle([x * CELL_W, y * CELL_H, (x + 1) * CELL_W - 1, (y + 1) * CELL_H - 1], fill=bg)
            if ch.data and ch.data != " ":
                draw.text((x * CELL_W, y * CELL_H), ch.data, font=pick_font(chain, ch.data[0]) if not (ch.bold and ord(ch.data[0]) in chain[0][1]) else bold, fill=fg)
    img.save(path)


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


class Console:
    def __init__(self, executable, directory, seed, columns=120, rows=35, extra_args=()):
        self.directory = Path(directory)
        self.directory.mkdir(parents=True, exist_ok=True)
        self.columns, self.rows = columns, rows
        self.screen = pyte.Screen(columns, rows)
        self.stream = pyte.ByteStream(self.screen)
        self.raw = bytearray()
        exe = str(Path(executable).resolve())
        pid, fd = pty.fork()
        if pid == 0:
            os.chdir(self.directory)
            env = dict(os.environ, TERM="xterm-256color", COLORTERM="truecolor", LANG="C.UTF-8", LC_ALL="C.UTF-8")
            os.execve(exe, [exe, "--seed", str(seed), *extra_args], env)
        self.pid, self.fd = pid, fd
        self._winsize(rows, columns)
        self.status = None

    def _winsize(self, rows, columns):
        fcntl.ioctl(self.fd, termios.TIOCSWINSZ, struct.pack("HHHH", rows, columns, 0, 0))

    def pump(self, seconds=0.2):
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            ready, _, _ = select.select([self.fd], [], [], 0.03)
            if not ready:
                continue
            try:
                data = os.read(self.fd, 65536)
            except OSError:
                return
            if not data:
                return
            self.raw.extend(data)
            # pyte does not understand terminal capability queries (DECRQM / XTVERSION / DECRQSS);
            # drop them so they are not drawn as stray characters. Rendering is unaffected.
            data = re.sub(rb"\x1b\[[?>]?[0-9;]*\$p|\x1b\[>[0-9]*q|\x1bP\$q[^\x1b]*\x1b\\", b"", data)
            self.stream.feed(data)

    def text(self):
        return "\n".join(self.screen.display)

    def alive(self):
        if self.status is not None:
            return False
        done, status = os.waitpid(self.pid, os.WNOHANG)
        if done:
            self.status = os.waitstatus_to_exitcode(status)
            return False
        return True

    def wait_for(self, needle, timeout=8.0):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            self.pump(0.1)
            if needle in self.text():
                return
            if not self.alive():
                raise RuntimeError(f"exited before showing {needle!r}\n{self.text()}")
        raise RuntimeError(f"did not observe {needle!r} within {timeout}s\n{self.text()}")

    def key(self, *keys, delay=0.3):
        for key in keys:
            os.write(self.fd, key.encode())
            self.pump(delay)

    def resize(self, columns, rows):
        self.columns, self.rows = columns, rows
        self.screen.resize(rows, columns)
        self._winsize(rows, columns)
        os.kill(self.pid, signal.SIGWINCH)
        self.pump(0.6)

    def wait_exit(self, timeout=8.0):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            self.pump(0.1)
            if not self.alive():
                return self.status
        return None

    def close(self):
        if self.alive():
            os.kill(self.pid, signal.SIGKILL)
            os.waitpid(self.pid, 0)
        os.close(self.fd)


def main():
    executable, out = Path(sys.argv[1]), Path(sys.argv[2])
    shots = out / "screens"
    shots.mkdir(parents=True, exist_ok=True)
    run_dir = out / "run"
    results = []

    def check(name):
        results.append(name)
        print("PASS", name, flush=True)

    c = Console(executable, run_dir, 42)

    def snap(name):
        c.pump(0.25)
        render(c.screen, shots / f"{name}.png")
        (shots / f"{name}.txt").write_text(c.text() + "\n", encoding="utf-8")

    try:
        c.wait_for("Academic Edition 2.0"); c.wait_for("New adventure"); snap("01_title"); check("title screen")
        c.key("\r"); c.wait_for("Talk to Mira"); c.wait_for("Coins: 30"); snap("02_campaign_hud"); check("campaign HUD, 30 coins")
        c.key("?"); c.wait_for("talk or inspect"); c.wait_for("K: save | L: load"); snap("03_help"); c.key("\x1b"); check("help panel")
        c.key("x"); c.wait_for("DSA Inspector"); c.wait_for("Recipe BST"); snap("04_inspector_first"); check("DSA Inspector via X")
        for index, name in enumerate(("05_inspector_row2", "06_inspector_row3", "07_inspector_row4"), start=2):
            c.key("\x1b[B"); snap(name)
        c.key("\x1b")
        c.key("\x1bOQ"); c.wait_for("DSA Inspector"); c.key("\x1b"); check("DSA Inspector via F2")
        c.key("m"); c.wait_for("Regional map"); snap("08_regional_map"); c.key("\x1b"); check("regional map")
        c.key("i"); c.wait_for("Inventory and equipment"); snap("09_inventory"); c.key("\x1b"); check("inventory panel")
        c.key("j"); c.wait_for("Known recipe journal"); snap("10_journal"); c.key("\x1b"); check("recipe journal")
        c.key("w", delay=0.5); c.key("b"); c.wait_for("Market | Mira"); snap("11_market_buy")
        c.key("\x1b[B", "\r"); c.wait_for("Confirm trade"); snap("12_market_confirm")
        c.key("y", delay=0.6); c.wait_for("Coins: 22"); check("market buy 30 -> 22")
        c.key("\t"); c.wait_for("Market | Mira | Sell"); snap("13_market_sell")
        c.key("\r"); c.wait_for("Confirm trade"); c.key("y", delay=0.6); c.wait_for("Coins: 24"); check("market sell 22 -> 24")
        c.key("\x1b")
        c.key("t"); c.wait_for("Welcome to Brackenvale", 8); snap("14_dialogue"); c.key("\r"); check("NPC dialogue")
        c.key("e", delay=0.6); c.wait_for("Gathered Chamomile"); check("gather Chamomile")
        c.key("j"); c.wait_for("Known recipe journal"); c.key("\t"); c.wait_for("Field guide | recorded resources")
        c.wait_for("Recorded 1 of 11 resource species."); snap("15_field_guide"); c.key("\x1b"); check("journal field guide")
        c.key("c"); c.pump(0.4); snap("16_crafting"); c.key("\x1b")
        c.key("k", delay=0.8); c.wait_for("Saved to"); check("K save message")
        slot = run_dir / "saves" / "genesis-terminal.genesis"
        require(slot.exists(), "save slot written")
        saved = slot.read_text(encoding="ascii")
        require(saved.startswith("GENESIS 3\n"), "save version 3")
        require("\neconomy " in saved and "\ncatalogue " in saved, "economy/catalogue present")
        world = next(l for l in saved.splitlines() if l.startswith("world "))
        economy = next(l for l in saved.splitlines() if l.startswith("economy "))
        require(world.split()[2] == "2" and economy.split()[1] == "24", "turn 2, 24 coins saved")
        check("save file: GENESIS 3, seed/turn/coins correct")
        # "Wayfarer" is the wide-layout sidebar title only; the compact layout shows the status header.
        c.resize(60, 24); c.wait_for("Turn 2 | Coins 24"); require("Wayfarer" not in c.text(), "compact layout replaces the wide sidebar"); snap("17_compact_60x24")
        c.key("q"); c.wait_for("Quit Genesis"); c.wait_for("The session will end."); snap("18_quit_prompt_60x24")
        c.key("n"); require(c.alive(), "quit cancel keeps session"); check("narrow quit prompt wraps and cancels")
        c.resize(120, 35); c.resize(30, 12); c.wait_for("Resize to at least"); snap("19_too_small_30x12"); c.resize(120, 35)
        check("resize to minimum / back")
        c.key("q"); c.wait_for("Quit Genesis"); c.key("y")
        require(c.wait_exit() == 0, "clean exit status 0"); check("confirmed quit exits 0")
        # Continue + L reload from the same directory.
        c.close()
        c = Console(executable, run_dir, 42)
        c.wait_for("Continue saved adventure"); snap("20_title_with_save")
        c.key("\x1b[B", "\r"); c.wait_for("Coins: 24"); snap("21_continued"); check("Continue restores 24 coins")
        c.key("s", delay=0.6); c.wait_for("Turn 3")
        c.key("l", delay=0.8)  # L reloads the turn-2 save.
        c.wait_for("at turn 2."); check("L reload restores turn 2")
        c.key("q"); c.wait_for("Quit Genesis"); c.key("y"); require(c.wait_exit() == 0, "second session exits 0")
        check("second session exits 0")
        print(f"ALL {len(results)} CHECKS PASSED")
    except Exception as error:
        print("FAIL:", error, flush=True)
        (out / "failure_screen.txt").write_text(c.text(), encoding="utf-8")
        sys.exit(1)
    finally:
        c.close()


if __name__ == "__main__":
    main()
