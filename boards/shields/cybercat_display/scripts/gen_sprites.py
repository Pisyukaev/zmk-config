#!/usr/bin/env python3
"""Generate LVGL 9 LV_COLOR_FORMAT_I1 sprites and OLED preview PNGs for cybercat_display.

OLED polarity (mriya_dongle.overlay has `inversion-on`):
  - LVGL palette index 0 (0xff, 0xff, 0xff, 0xff, bit 0) -> DARK (off) OLED pixel
  - LVGL palette index 1 (0x00, 0x00, 0x00, 0xff, bit 1) -> LIT (glowing) OLED pixel
"""

from __future__ import annotations

import os
import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WIDGETS_DIR = ROOT / "widgets"
ARTIFACT_DIR = Path(
    r"C:\Users\pisyukaev\.gemini\antigravity\brain\59e45221-aa71-49e1-921e-d9ea49637b2b"
)

CAT_W, CAT_H = 64, 42


class Canvas:
    def __init__(self, w: int, h: int) -> None:
        self.w = w
        self.h = h
        self.px = [[0] * w for _ in range(h)]

    def set(self, x: int, y: int, val: int = 1) -> None:
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[y][x] = 1 if val else 0

    def get(self, x: int, y: int) -> int:
        if 0 <= x < self.w and 0 <= y < self.h:
            return self.px[y][x]
        return 0

    def hline(self, x0: int, x1: int, y: int, val: int = 1) -> None:
        if x0 > x1:
            x0, x1 = x1, x0
        for x in range(x0, x1 + 1):
            self.set(x, y, val)

    def vline(self, x: int, y0: int, y1: int, val: int = 1) -> None:
        if y0 > y1:
            y0, y1 = y1, y0
        for y in range(y0, y1 + 1):
            self.set(x, y, val)

    def rect(self, x: int, y: int, w: int, h: int, val: int = 1) -> None:
        self.hline(x, x + w - 1, y, val)
        self.hline(x, x + w - 1, y + h - 1, val)
        self.vline(x, y, y + h - 1, val)
        self.vline(x + w - 1, y, y + h - 1, val)

    def fill_rect(self, x: int, y: int, w: int, h: int, val: int = 1) -> None:
        for yy in range(y, y + h):
            self.hline(x, x + w - 1, yy, val)

    def stamp(self, x: int, y: int, rows: list[str], erase_dot: bool = False) -> None:
        for dy, row in enumerate(rows):
            for dx, ch in enumerate(row):
                if ch == "#":
                    self.set(x + dx, y + dy, 1)
                elif ch == " " and erase_dot:
                    self.set(x + dx, y + dy, 0)
                elif ch == "-":
                    self.set(x + dx, y + dy, 0)

    def blit(self, src: "Canvas", dx: int, dy: int, transparent: bool = False) -> None:
        for y in range(src.h):
            for x in range(src.w):
                v = src.px[y][x]
                if not transparent or v:
                    self.set(dx + x, dy + y, v)

    def invert_rect(self, x: int, y: int, w: int, h: int) -> None:
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                if 0 <= xx < self.w and 0 <= yy < self.h:
                    self.px[yy][xx] ^= 1


def draw_corners(c: Canvas) -> None:
    # Subtle cyberpunk frame brackets
    c.hline(0, 3, 0)
    c.vline(0, 0, 3)

    c.hline(60, 63, 0)
    c.vline(63, 0, 3)

    c.hline(0, 3, 41)
    c.vline(0, 38, 41)

    c.hline(60, 63, 41)
    c.vline(63, 38, 41)


def draw_desk_and_mug(c: Canvas, steam_phase: int, sleep: bool = False) -> None:
    # Desk surface (y=35) and subtle lower trim
    c.hline(2, 61, 35, 1)
    c.hline(4, 59, 39, 1)
    # Small cyber desk accents
    c.set(2, 36, 1)
    c.set(3, 37, 1)
    c.set(61, 36, 1)
    c.set(60, 37, 1)
    c.hline(5, 8, 37, 1)
    c.hline(55, 58, 37, 1)

    # Coffee mug on left (x=4..10, y=28..34)
    c.fill_rect(4, 28, 7, 7, 0)
    c.rect(4, 28, 7, 7, 1)
    # Hollow rim look + cyber band
    c.hline(5, 9, 29, 0)
    c.hline(5, 9, 31, 1)
    c.set(6, 32, 0)
    c.set(8, 32, 0)
    # Handle on left
    c.vline(2, 29, 32, 1)
    c.set(3, 29, 1)
    c.set(3, 32, 1)

    # Steam wisps
    if sleep:
        return
    if steam_phase == 0:
        c.stamp(5, 22, [
            ".#..",
            "#...",
            ".#..",
            "..#.",
            ".#..",
        ])
    elif steam_phase == 1:
        c.stamp(5, 21, [
            "..#.",
            ".#..",
            "#...",
            ".#..",
            "..#.",
        ])
    else:
        # Turbo energetic steam
        c.stamp(4, 19, [
            ".#..#.",
            "#..#..",
            ".#..#.",
            "..#.#.",
            ".#.#..",
            "#..#..",
        ])


def draw_terminal(c: Canvas, mode: str) -> None:
    """Draw angled/beveled retro-cyber monitor on the right (x=40..61, y=12..34)."""
    # Clear screen background
    c.fill_rect(40, 11, 22, 24, 0)

    # Monitor outer frame with beveled top-right corner
    c.hline(41, 58, 12, 1)
    c.set(59, 13, 1)
    c.vline(60, 14, 28, 1)
    c.vline(41, 12, 28, 1)
    c.hline(41, 60, 29, 1)

    # Titlebar inside monitor
    c.hline(42, 59, 15, 1)
    c.set(43, 13, 1)
    c.set(45, 13, 1)
    c.set(47, 13, 1)
    c.hline(52, 57, 13, 1)

    # Inner screen content (x=43..58, y=17..27)
    if mode == "idle_0":
        c.hline(43, 49, 17, 1)
        c.hline(43, 55, 19, 1)
        c.hline(45, 52, 21, 1)
        c.hline(45, 49, 23, 1)
        c.hline(43, 46, 25, 1)
        # Blinking block cursor ON
        c.fill_rect(48, 25, 2, 2, 1)
    elif mode == "idle_1":
        c.hline(43, 49, 17, 1)
        c.hline(43, 55, 19, 1)
        c.hline(45, 52, 21, 1)
        c.hline(45, 49, 23, 1)
        c.hline(43, 46, 25, 1)
        # Cursor OFF
    elif mode == "type_left":
        c.hline(43, 54, 17, 1)
        c.hline(45, 51, 19, 1)
        c.hline(43, 57, 21, 1)
        c.hline(45, 53, 23, 1)
        c.hline(43, 48, 25, 1)
        c.fill_rect(50, 25, 2, 2, 1)
        c.hline(43, 50, 27, 1)
    elif mode == "type_right":
        c.hline(45, 56, 17, 1)
        c.hline(43, 52, 19, 1)
        c.hline(45, 58, 21, 1)
        c.hline(43, 49, 23, 1)
        c.hline(45, 55, 25, 1)
        c.hline(43, 51, 27, 1)
        c.fill_rect(53, 27, 2, 1, 1)
    elif mode == "turbo_0":
        c.hline(43, 58, 17, 1)
        c.hline(43, 50, 19, 1)
        c.hline(52, 58, 19, 1)
        c.hline(45, 57, 21, 1)
        c.hline(43, 53, 23, 1)
        c.hline(55, 58, 23, 1)
        c.hline(43, 56, 25, 1)
        c.hline(45, 58, 27, 1)
        # Bright cursor flash
        c.fill_rect(57, 24, 2, 2, 1)
    elif mode == "turbo_1":
        c.hline(43, 52, 17, 1)
        c.hline(54, 58, 17, 1)
        c.hline(45, 58, 19, 1)
        c.hline(43, 49, 21, 1)
        c.hline(51, 58, 21, 1)
        c.hline(43, 56, 23, 1)
        c.hline(45, 51, 25, 1)
        c.hline(53, 58, 25, 1)
        c.hline(43, 55, 27, 1)
    elif mode in ("sleep_0", "sleep_1"):
        # Standby pulse line
        c.hline(43, 48, 22, 1)
        c.hline(53, 58, 22, 1)
        if mode == "sleep_0":
            c.fill_rect(50, 21, 2, 3, 1)
        else:
            c.hline(49, 52, 22, 1)

    # Monitor stand & base
    c.vline(49, 30, 33, 1)
    c.vline(52, 30, 33, 1)
    c.hline(45, 56, 33, 1)
    c.hline(44, 57, 34, 1)
    # Power LED dot
    c.set(58, 29, 0)
    c.set(57, 27, 1) if mode.startswith("sleep") else None


def draw_keyboard_deck(c: Canvas) -> None:
    # Low-profile cyber keyboard deck centered under the cat (x=15..38, y=32..35)
    c.fill_rect(15, 32, 24, 3, 0)
    c.hline(16, 37, 32, 1)
    c.set(15, 33, 1)
    c.set(38, 33, 1)
    c.set(14, 34, 1)
    c.set(39, 34, 1)
    # Keycap dashes
    for x in range(17, 36, 3):
        c.hline(x, x + 1, 33, 1)
    c.hline(20, 32, 34, 1)


def draw_cybercat_body(
    c: Canvas,
    head_dx: int = 0,
    head_dy: int = 0,
    visor_mode: str = "idle_0",
    antenna_blink: bool = False,
    paw_left_up: bool = False,
    paw_right_up: bool = False,
    sleeping: bool = False,
) -> None:
    hx = 15 + head_dx
    hy = 9 + head_dy

    if sleeping:
        # Cozy curled cat head resting low on desk (sleek closed-eye cyber visor)
        head_art = [
            "----##---------##----",
            "---#--#-------#--#---",
            "--#-#--#######--#-#--",
            "--#---------------#--",
            "-#-----------------#-",
            "-#--#############--#-",
            "#---#-----------#---#",
            "#---#--###-###--#---#",
            "#----##-------##----#",
            "#---------#---------#",
            "-#-------#-#-------#-",
            "--#---------------#--",
            "---###############---",
        ]
        c.stamp(hx, hy + 8, head_art, erase_dot=True)
        # Resting paws tucked beside head
        c.stamp(hx + 2, 31, [
            "-####-",
            "#----#",
            "#-#--#",
        ], erase_dot=True)
        c.stamp(hx + 13, 31, [
            "-####-",
            "#----#",
            "#--#-#",
        ], erase_dot=True)
        # Short antenna folded/dim
        c.set(hx + 18, hy + 7, 1)
        c.set(hx + 19, hy + 6, 1)
        if antenna_blink:
            c.set(hx + 20, hy + 5, 1)
        return

    # Cute cyberpunk cat ears + head silhouette (21x17)
    head_art = [
        "--##-----------##----",
        "-#--#---------#--#---",
        "-#-#-#-------#-#-#---",
        "-#----#######----#---",
        "-#---------------#---",
        "#-----------------#--",
        "#-----------------#--",
        "#-----------------#--",
        "#-----------------#--",
        "#-----------------#--",
        "#-----------------#--",
        "-#----------------#--",
        "-#-------#-------#---",
        "--#-----#-#-----#----",
        "---#-----------#-----",
        "----###########------",
    ]
    c.stamp(hx, hy, head_art, erase_dot=True)

    # Cyber antenna sticking up from right ear
    ax = hx + 18
    ay = hy + 1
    c.set(ax, ay, 1)
    c.set(ax + 1, ay - 1, 1)
    c.set(ax + 2, ay - 2, 1)
    c.vline(ax + 2, ay - 5, ay - 2, 1)
    if antenna_blink:
        # Glowing ping tip
        c.set(ax + 1, ay - 5, 1)
        c.set(ax + 3, ay - 5, 1)
        c.set(ax + 2, ay - 6, 1)
    else:
        c.set(ax + 2, ay - 5, 1)

    # Cute side whiskers
    c.hline(hx - 2, hx - 1, hy + 10, 1)
    c.hline(hx - 2, hx - 1, hy + 12, 1)
    c.hline(hx + 19, hx + 20, hy + 10, 1)
    c.hline(hx + 19, hx + 20, hy + 12, 1)

    # Cyberpunk glowing wrap-around visor glasses (x=hx+2..hx+16, y=hy+5..hy+9)
    vx, vy = hx + 2, hy + 5
    # Visor frame (solid glowing rim)
    c.hline(vx, vx + 14, vy, 1)
    c.hline(vx, vx + 14, vy + 4, 1)
    c.vline(vx, vy + 1, vy + 3, 1)
    c.vline(vx + 14, vy + 1, vy + 3, 1)
    # Strap to sides of head
    c.set(vx - 1, vy + 1, 1)
    c.set(vx + 15, vy + 1, 1)
    # Dark glass interior
    c.fill_rect(vx + 1, vy + 1, 13, 3, 0)
    # Nose bridge notch on bottom
    c.hline(vx + 6, vx + 8, vy + 4, 0)
    c.hline(vx + 6, vx + 8, vy + 3, 1)

    # Animated visor eyes / glints!
    if visor_mode == "idle_0":
        # Two glowing pixel eyes + diagonal visor glint
        c.fill_rect(vx + 3, vy + 1, 2, 2, 1)
        c.fill_rect(vx + 10, vy + 1, 2, 2, 1)
        c.set(vx + 1, vy + 2, 1)
    elif visor_mode == "idle_1":
        # Blink / scanline sweep
        c.hline(vx + 2, vx + 5, vy + 2, 1)
        c.hline(vx + 9, vx + 12, vy + 2, 1)
    elif visor_mode == "type_left":
        # Focused eyes looking slightly right toward monitor
        c.fill_rect(vx + 4, vy + 1, 2, 2, 1)
        c.fill_rect(vx + 11, vy + 1, 2, 2, 1)
        c.set(vx + 2, vy + 1, 1)
        c.set(vx + 1, vy + 2, 1)
    elif visor_mode == "type_right":
        # Focused glint shifted right
        c.fill_rect(vx + 4, vy + 1, 2, 2, 1)
        c.fill_rect(vx + 11, vy + 1, 2, 2, 1)
        c.set(vx + 7, vy + 1, 1)
        c.set(vx + 13, vy + 2, 1)
    elif visor_mode == "turbo_0":
        # Overdrive > < glowing visor!
        c.fill_rect(vx + 1, vy + 1, 13, 3, 0)
        c.stamp(vx + 2, vy + 1, [
            "##-------##",
            "-##-----##-",
            "##--###--##",
        ], erase_dot=True)
    elif visor_mode == "turbo_1":
        # Overdrive bright full slit scan flash with dark eye cutouts
        c.fill_rect(vx + 1, vy + 1, 13, 3, 1)
        c.hline(vx + 3, vx + 4, vy + 2, 0)
        c.hline(vx + 10, vx + 11, vy + 2, 0)

    # Cute cat nose & mouth (`w`)
    c.set(hx + 9, hy + 11, 1)
    c.set(hx + 8, hy + 12, 1)
    c.set(hx + 10, hy + 12, 1)
    c.set(hx + 7, hy + 11, 1)
    c.set(hx + 11, hy + 11, 1)

    # Hoodie torso / shoulders under head (y=25..31)
    bx = 16
    c.fill_rect(bx, 25, 19, 7, 0)
    c.vline(bx + 1, 25, 31, 1)
    c.set(bx, 27, 1)
    c.vline(bx, 27, 31, 1)
    c.vline(bx + 17, 25, 31, 1)
    c.vline(bx + 18, 27, 31, 1)
    # Cyber jacket collar V + glowing chest stripe
    c.set(bx + 7, 26, 1)
    c.set(bx + 9, 28, 1)
    c.set(bx + 11, 26, 1)
    c.vline(bx + 9, 28, 31, 1)

    # Keyboard deck underneath paws
    draw_keyboard_deck(c)

    # Left paw
    if paw_left_up:
        c.stamp(16, 26, [
            "-####-",
            "##--##",
            "#----#",
            "##--##",
            "-####-",
        ], erase_dot=True)
    else:
        c.stamp(16, 30, [
            "-####-",
            "#----#",
            "#-#--#",
            "######",
        ], erase_dot=True)

    # Right paw
    if paw_right_up:
        c.stamp(29, 26, [
            "-####-",
            "##--##",
            "#----#",
            "##--##",
            "-####-",
        ], erase_dot=True)
    else:
        c.stamp(29, 30, [
            "-####-",
            "#----#",
            "#--#-#",
            "######",
        ], erase_dot=True)


def draw_spark(c: Canvas, x: int, y: int) -> None:
    c.set(x, y, 1)
    c.set(x - 1, y, 1)
    c.set(x + 1, y, 1)
    c.set(x, y - 1, 1)
    c.set(x, y + 1, 1)


def build_frames() -> list[tuple[str, Canvas]]:
    frames: list[tuple[str, Canvas]] = []

    # 1. idle_0
    c = Canvas(CAT_W, CAT_H)
    draw_corners(c)
    draw_desk_and_mug(c, steam_phase=0)
    draw_terminal(c, "idle_0")
    draw_cybercat_body(c, visor_mode="idle_0", antenna_blink=False)
    frames.append(("cybercat_idle_0", c))

    # 2. idle_1
    c = Canvas(CAT_W, CAT_H)
    draw_corners(c)
    draw_desk_and_mug(c, steam_phase=1)
    draw_terminal(c, "idle_1")
    draw_cybercat_body(c, visor_mode="idle_1", antenna_blink=True)
    frames.append(("cybercat_idle_1", c))

    # 3. type_left
    c = Canvas(CAT_W, CAT_H)
    draw_corners(c)
    draw_desk_and_mug(c, steam_phase=1)
    draw_terminal(c, "type_left")
    draw_cybercat_body(
        c, head_dx=-1, head_dy=1, visor_mode="type_left",
        antenna_blink=True, paw_left_up=False, paw_right_up=True,
    )
    # Keypress impact burst near left paw
    c.set(13, 30, 1)
    c.set(12, 31, 1)
    c.set(13, 32, 1)
    frames.append(("cybercat_type_left", c))

    # 4. type_right
    c = Canvas(CAT_W, CAT_H)
    draw_corners(c)
    draw_desk_and_mug(c, steam_phase=0)
    draw_terminal(c, "type_right")
    draw_cybercat_body(
        c, head_dx=1, head_dy=1, visor_mode="type_right",
        antenna_blink=False, paw_left_up=True, paw_right_up=False,
    )
    # Keypress impact burst near right paw
    c.set(37, 30, 1)
    c.set(38, 31, 1)
    c.set(37, 32, 1)
    frames.append(("cybercat_type_right", c))

    # 5. turbo_0
    c = Canvas(CAT_W, CAT_H)
    draw_corners(c)
    draw_desk_and_mug(c, steam_phase=2)
    draw_terminal(c, "turbo_0")
    draw_cybercat_body(
        c, head_dx=-1, head_dy=0, visor_mode="turbo_0",
        antenna_blink=True, paw_left_up=False, paw_right_up=True,
    )
    # Cyber-overdrive sparks & speed lines
    draw_spark(c, 9, 7)
    draw_spark(c, 50, 6)
    c.hline(5, 8, 12, 1)
    c.hline(3, 6, 15, 1)
    c.set(13, 29, 1)
    c.set(12, 31, 1)
    c.set(14, 33, 1)
    c.set(59, 6, 1)
    c.set(57, 8, 1)
    # Cute lightning bolt (well separated from antenna tip)
    c.stamp(40, 2, [
        ".##",
        "#..",
        ".#.",
        "..#",
        ".#.",
    ])
    frames.append(("cybercat_turbo_0", c))

    # 6. turbo_1
    c = Canvas(CAT_W, CAT_H)
    draw_corners(c)
    draw_desk_and_mug(c, steam_phase=2)
    draw_terminal(c, "turbo_1")
    draw_cybercat_body(
        c, head_dx=1, head_dy=1, visor_mode="turbo_1",
        antenna_blink=False, paw_left_up=True, paw_right_up=False,
    )
    # Alternate overdrive sparks & speed lines
    draw_spark(c, 12, 5)
    draw_spark(c, 55, 6)
    c.hline(4, 7, 10, 1)
    c.hline(6, 9, 14, 1)
    c.set(37, 29, 1)
    c.set(38, 31, 1)
    c.set(36, 33, 1)
    c.set(39, 8, 1)
    c.set(41, 5, 1)
    c.stamp(6, 16, [
        ".#",
        "#.",
        "##",
        ".#",
    ])
    frames.append(("cybercat_turbo_1", c))

    # 7. sleep_0
    c = Canvas(CAT_W, CAT_H)
    draw_corners(c)
    draw_desk_and_mug(c, steam_phase=0, sleep=True)
    draw_terminal(c, "sleep_0")
    draw_cybercat_body(c, sleeping=True, antenna_blink=False)
    # Small 'z'
    c.stamp(29, 11, [
        "####",
        "..#.",
        ".#..",
        "####",
    ])
    frames.append(("cybercat_sleep_0", c))

    # 8. sleep_1
    c = Canvas(CAT_W, CAT_H)
    draw_corners(c)
    draw_desk_and_mug(c, steam_phase=0, sleep=True)
    draw_terminal(c, "sleep_1")
    draw_cybercat_body(c, head_dy=1, sleeping=True, antenna_blink=True)
    # Rising 'z' and big 'Z'
    c.stamp(27, 11, [
        "###",
        ".#.",
        "###",
    ])
    c.stamp(32, 5, [
        "#####",
        "...#.",
        "..#..",
        ".#...",
        "#####",
    ])
    frames.append(("cybercat_sleep_1", c))

    return frames


def make_icon(rows: list[str]) -> Canvas:
    h = len(rows)
    w = len(rows[0])
    c = Canvas(w, h)
    for y, r in enumerate(rows):
        assert len(r) == w, f"Row width mismatch: {r!r}"
        for x, ch in enumerate(r):
            if ch == "#":
                c.set(x, y, 1)
    return c


def build_icons() -> list[tuple[str, Canvas]]:
    return [
        (
            "cyber_sym_usb",
            make_icon([
                "....#.....",
                "..#.##....",
                ".#..#..#..",
                "##########",
                ".#..#..#..",
                "..#.##....",
                "....#.....",
                "..........",
            ]),
        ),
        (
            "cyber_sym_bt",
            make_icon([
                "...#...",
                "...##..",
                ".#.#.#.",
                "..###..",
                "..###..",
                ".#.#.#.",
                "...##..",
                "...#...",
            ]),
        ),
        (
            "cyber_sym_ok",
            make_icon([
                "....#",
                "...#.",
                "#.#..",
                ".#...",
                ".....",
            ]),
        ),
        (
            "cyber_sym_nok",
            make_icon([
                "#...#",
                ".#.#.",
                "..#..",
                ".#.#.",
                "#...#",
            ]),
        ),
        (
            "cyber_sym_open",
            make_icon([
                ".###.",
                "#...#",
                "#...#",
                "#...#",
                ".###.",
            ]),
        ),
    ]


def canvas_to_i1_bytes(c: Canvas) -> tuple[int, list[int]]:
    stride = (c.w + 7) // 8
    data: list[int] = [
        # Palette index 0 (LVGL white -> OLED dark with inversion-on)
        0xFF, 0xFF, 0xFF, 0xFF,
        # Palette index 1 (LVGL black -> OLED lit with inversion-on)
        0x00, 0x00, 0x00, 0xFF,
    ]
    for y in range(c.h):
        for bx in range(stride):
            byte = 0
            for bit in range(8):
                x = bx * 8 + bit
                if x < c.w and c.px[y][x]:
                    byte |= 1 << (7 - bit)
            data.append(byte)
    return stride, data


def emit_c_images(items: list[tuple[str, Canvas]], out_path: Path, header_comment: str) -> None:
    lines = [
        "/*",
        f" * {header_comment}",
        " *",
        " * Generated by boards/shields/cybercat_display/scripts/gen_sprites.py",
        " * SPDX-License-Identifier: MIT",
        " */",
        "",
        "#include <lvgl.h>",
        "",
        "#ifndef LV_ATTRIBUTE_MEM_ALIGN",
        "#define LV_ATTRIBUTE_MEM_ALIGN",
        "#endif",
        "",
        "#ifndef LV_ATTRIBUTE_LARGE_CONST",
        "#define LV_ATTRIBUTE_LARGE_CONST",
        "#endif",
        "",
    ]

    for name, c in items:
        stride, data = canvas_to_i1_bytes(c)
        lines.append(
            f"const LV_ATTRIBUTE_MEM_ALIGN LV_ATTRIBUTE_LARGE_CONST uint8_t {name}_map[] = {{"
        )
        lines.append("    0xff, 0xff, 0xff, 0xff, /* Index 0: OLED dark (inversion-on) */")
        lines.append("    0x00, 0x00, 0x00, 0xff, /* Index 1: OLED lit  (inversion-on) */")
        for y in range(c.h):
            start = 8 + y * stride
            row_bytes = data[start : start + stride]
            hex_str = ", ".join(f"0x{b:02x}" for b in row_bytes)
            lines.append(f"    {hex_str},")
        lines.append("};")
        lines.append("")
        lines.append(f"const lv_img_dsc_t {name} = {{")
        lines.append("    .header.cf = LV_COLOR_FORMAT_I1,")
        lines.append(f"    .header.w = {c.w},")
        lines.append(f"    .header.h = {c.h},")
        lines.append(f"    .data_size = {len(data)},")
        lines.append(f"    .data = {name}_map,")
        lines.append("};")
        lines.append("")

    out_path.write_text("\n".join(lines), encoding="utf-8")


# Minimal 5x7 crisp pixel font for preview PNG rendering
FONT_5X7 = {
    " ": ["00000", "00000", "00000", "00000", "00000", "00000", "00000"],
    ">": ["10000", "01000", "00100", "00010", "00100", "01000", "10000"],
    ":": ["00000", "00100", "00100", "00000", "00100", "00100", "00000"],
    "-": ["00000", "00000", "00000", "11111", "00000", "00000", "00000"],
    "_": ["00000", "00000", "00000", "00000", "00000", "00000", "11111"],
    "%": ["11001", "11010", "00010", "00100", "01000", "01011", "10011"],
    "0": ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
    "1": ["00100", "01100", "00100", "00100", "00100", "00100", "01110"],
    "2": ["01110", "10001", "00001", "00110", "01000", "10000", "11111"],
    "3": ["11110", "00001", "00001", "01110", "00001", "00001", "11110"],
    "4": ["00010", "00110", "01010", "10010", "11111", "00010", "00010"],
    "5": ["11111", "10000", "11110", "00001", "00001", "10001", "01110"],
    "6": ["00110", "01000", "10000", "11110", "10001", "10001", "01110"],
    "7": ["11111", "00001", "00010", "00100", "01000", "01000", "01000"],
    "8": ["01110", "10001", "10001", "01110", "10001", "10001", "01110"],
    "9": ["01110", "10001", "10001", "01111", "00001", "00010", "01100"],
    "A": ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    "B": ["11110", "10001", "10001", "11110", "10001", "10001", "11110"],
    "C": ["01110", "10001", "10000", "10000", "10000", "10001", "01110"],
    "D": ["11110", "10001", "10001", "10001", "10001", "10001", "11110"],
    "E": ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    "F": ["11111", "10000", "10000", "11110", "10000", "10000", "10000"],
    "G": ["01110", "10001", "10000", "10111", "10001", "10001", "01110"],
    "H": ["10001", "10001", "10001", "11111", "10001", "10001", "10001"],
    "I": ["01110", "00100", "00100", "00100", "00100", "00100", "01110"],
    "K": ["10001", "10010", "10100", "11000", "10100", "10010", "10001"],
    "L": ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
    "M": ["10001", "11011", "10101", "10101", "10001", "10001", "10001"],
    "N": ["10001", "11001", "10101", "10011", "10001", "10001", "10001"],
    "O": ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    "P": ["11110", "10001", "10001", "11110", "10000", "10000", "10000"],
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    "S": ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    "T": ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
    "U": ["10001", "10001", "10001", "10001", "10001", "10001", "01110"],
    "V": ["10001", "10001", "10001", "10001", "10001", "01010", "00100"],
    "W": ["10001", "10001", "10001", "10101", "10101", "11011", "10001"],
    "Y": ["10001", "10001", "01010", "00100", "00100", "00100", "00100"],
    "Z": ["11111", "00001", "00010", "00100", "01000", "10000", "11111"],
    "a": ["00000", "00000", "01110", "00001", "01111", "10001", "01111"],
    "b": ["10000", "10000", "11110", "10001", "10001", "10001", "11110"],
    "c": ["00000", "00000", "01110", "10000", "10000", "10000", "01110"],
    "d": ["00001", "00001", "01111", "10001", "10001", "10001", "01111"],
    "e": ["00000", "00000", "01110", "10001", "11111", "10000", "01110"],
    "f": ["00110", "01000", "11100", "01000", "01000", "01000", "01000"],
    "g": ["00000", "01111", "10001", "01111", "00001", "01110", "00000"],
    "h": ["10000", "10000", "11110", "10001", "10001", "10001", "10001"],
    "i": ["00100", "00000", "01100", "00100", "00100", "00100", "01110"],
    "l": ["01100", "00100", "00100", "00100", "00100", "00100", "01110"],
    "m": ["00000", "00000", "11010", "10101", "10101", "10001", "10001"],
    "n": ["00000", "00000", "11110", "10001", "10001", "10001", "10001"],
    "o": ["00000", "00000", "01110", "10001", "10001", "10001", "01110"],
    "p": ["00000", "00000", "11110", "10001", "11110", "10000", "10000"],
    "r": ["00000", "00000", "10110", "11001", "10000", "10000", "10000"],
    "s": ["00000", "00000", "01111", "10000", "01110", "00001", "11110"],
    "t": ["01000", "01000", "11100", "01000", "01000", "01001", "00110"],
    "u": ["00000", "00000", "10001", "10001", "10001", "10011", "01101"],
    "y": ["00000", "00000", "10001", "10001", "01111", "00001", "01110"],
}


def draw_text(c: Canvas, x: int, y: int, text: str, val: int = 1, spacing: int = 1) -> None:
    cx = x
    for ch in text:
        glyph = FONT_5X7.get(ch, FONT_5X7[" "])
        for gy, row in enumerate(glyph):
            for gx, bit in enumerate(row):
                if bit == "1":
                    c.set(cx + gx, y + gy, val)
        cx += 5 + spacing


def build_oled_mockup(
    cat: Canvas,
    icons: dict[str, Canvas],
    layer_name: str,
    layer_inverted: bool,
    bat_l: int,
    bat_r: int,
    active_mods: set[str],
    hid_text: str,
    hid_inverted: bool,
    energy: int,
    usb_active: bool,
) -> Canvas:
    scr = Canvas(128, 64)

    # Top-left output status
    scr.blit(icons["cyber_sym_usb"], 1, 1)
    scr.blit(icons["cyber_sym_ok"] if usb_active else icons["cyber_sym_nok"], 12, 3)
    if usb_active:
        scr.hline(1, 16, 9, 1)

    scr.blit(icons["cyber_sym_bt"], 20, 1)
    draw_text(scr, 28, 1, "1", val=1)
    scr.blit(icons["cyber_sym_open"] if usb_active else icons["cyber_sym_ok"], 36, 3)
    if not usb_active:
        scr.hline(20, 40, 9, 1)

    # Top-right layer banner (76x10 at x=51, y=0)
    scr.rect(51, 0, 76, 10, 1)
    if layer_inverted:
        scr.fill_rect(52, 1, 74, 8, 1)
    text = f">{layer_name}"
    tw = len(text) * 6 - 1
    tx = 51 + max(2, (76 - tw) // 2)
    draw_text(scr, tx, 2, text[:12], val=0 if layer_inverted else 1)

    # HUD dividers
    scr.hline(0, 127, 11, 1)
    scr.vline(67, 12, 63, 1)

    # Left pane: CyberCat + energy bar
    scr.blit(cat, 1, 13)
    scr.rect(1, 56, 64, 7, 1)
    for i in range(energy):
        scr.fill_rect(3 + i * 6, 58, 4, 3, 1)

    # Right pane: batteries
    for idx, (label, pct) in enumerate([("L", bat_l), ("R", bat_r)]):
        ry = 14 + idx * 11
        draw_text(scr, 70, ry + 1, label, val=1)
        scr.rect(79, ry + 1, 12, 7, 1)
        scr.vline(91, ry + 3, ry + 5, 1)
        fill_w = max(1, (pct * 8 + 50) // 100) if pct > 0 else 0
        if fill_w:
            scr.fill_rect(81, ry + 3, fill_w, 3, 1)
        draw_text(scr, 94, ry + 1, f"{pct:3d}%", val=1)

    scr.hline(70, 125, 36, 1)

    # Modifiers (W A C S)
    for i, m in enumerate(["W", "A", "C", "S"]):
        mx = 70 + i * 14
        active = m in active_mods
        my = 39 if active else 40
        if active:
            scr.fill_rect(mx, my, 13, 13, 1)
            draw_text(scr, mx + 4, my + 3, m, val=0)
        else:
            scr.rect(mx, my, 13, 13, 1)
            draw_text(scr, mx + 4, my + 3, m, val=1)

    # HID lock indicator (y=54..62)
    if hid_inverted:
        scr.fill_rect(70, 54, 55, 9, 1)
    hw = len(hid_text) * 6 - 1
    hx = 70 + max(0, (55 - hw) // 2)
    draw_text(scr, hx, 55, hid_text, val=0 if hid_inverted else 1)

    return scr


def write_png(path: Path, width: int, height: int, pixels_rgb: bytearray) -> None:
    def chunk(ctype: bytes, data: bytes) -> bytes:
        return (
            struct.pack(">I", len(data))
            + ctype
            + data
            + struct.pack(">I", zlib.crc32(ctype + data) & 0xFFFFFFFF)
        )

    raw = bytearray()
    row_bytes = width * 3
    for y in range(height):
        raw.append(0)  # filter type 0
        raw.extend(pixels_rgb[y * row_bytes : (y + 1) * row_bytes])

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    png = (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", ihdr)
        + chunk(b"IDAT", zlib.compress(bytes(raw), level=6))
        + chunk(b"IEND", b"")
    )
    path.write_bytes(png)


def render_oled_png(
    panels: list[tuple[str, Canvas]],
    cols: int,
    rows: int,
    scale: int,
    out_path: Path,
) -> None:
    pw, ph = panels[0][1].w, panels[0][1].h
    pad = 16
    label_h = 18
    cell_w = pw * scale + 8
    cell_h = ph * scale + 8 + label_h
    img_w = pad + cols * (cell_w + pad)
    img_h = pad + rows * (cell_h + pad)

    bg = (16, 22, 30)
    bezel = (36, 48, 62)
    oled_off = (6, 10, 16)
    oled_on = (158, 244, 255)  # crisp cyan-white OLED glow
    label_rgb = (180, 210, 230)

    buf = bytearray(bg * (img_w * img_h))

    def set_px(x: int, y: int, rgb: tuple[int, int, int]) -> None:
        if 0 <= x < img_w and 0 <= y < img_h:
            i = (y * img_w + x) * 3
            buf[i : i + 3] = rgb

    def fill(x0: int, y0: int, w: int, h: int, rgb: tuple[int, int, int]) -> None:
        for yy in range(y0, y0 + h):
            for xx in range(x0, x0 + w):
                set_px(xx, yy, rgb)

    for idx, (title, c) in enumerate(panels):
        col = idx % cols
        row = idx // cols
        ox = pad + col * (cell_w + pad)
        oy = pad + row * (cell_h + pad)

        # Title text (2x scale)
        tc = Canvas(len(title) * 6 + 2, 8)
        draw_text(tc, 0, 0, title, val=1)
        for ty in range(tc.h):
            for tx in range(tc.w):
                if tc.px[ty][tx]:
                    fill(ox + tx * 2, oy + ty * 2, 2, 2, label_rgb)

        # OLED bezel
        bx, by = ox, oy + label_h
        fill(bx, by, pw * scale + 8, ph * scale + 8, bezel)
        sx, sy = bx + 4, by + 4
        fill(sx, sy, pw * scale, ph * scale, oled_off)

        # Draw crisp scaled OLED pixels (tiny 1px scan gap when scale >= 4)
        for y in range(ph):
            for x in range(pw):
                if c.px[y][x]:
                    px_size = scale - 1 if scale >= 4 else scale
                    fill(sx + x * scale, sy + y * scale, px_size, px_size, oled_on)

    write_png(out_path, img_w, img_h, buf)


def main() -> None:
    WIDGETS_DIR.mkdir(parents=True, exist_ok=True)
    ARTIFACT_DIR.mkdir(parents=True, exist_ok=True)

    frames = build_frames()
    icons = build_icons()

    emit_c_images(
        frames,
        WIDGETS_DIR / "cybercat_images.c",
        "CyberCat 64x42 LVGL 9 I1 animation frames",
    )
    emit_c_images(
        icons,
        WIDGETS_DIR / "output_status_sym.c",
        "CyberCat compact transport status icons (LVGL 9 I1)",
    )

    frame_map = dict(frames)
    icon_map = dict(icons)

    # Render 8-frame contact sheet
    sheet_panels = [(name.replace("cybercat_", ""), c) for name, c in frames]
    sheet_path = ARTIFACT_DIR / "cybercat_frames_sheet.png"
    render_oled_png(sheet_panels, cols=2, rows=4, scale=4, out_path=sheet_path)

    # Render 2x2 full 128x64 OLED screen mockups
    mockups = [
        (
            "IDLE - BASE",
            build_oled_mockup(
                frame_map["cybercat_idle_0"], icon_map,
                layer_name="Base", layer_inverted=False,
                bat_l=88, bat_r=76, active_mods=set(),
                hid_text="SYS:OK", hid_inverted=False,
                energy=0, usb_active=True,
            ),
        ),
        (
            "TYPING - MODS",
            build_oled_mockup(
                frame_map["cybercat_type_left"], icon_map,
                layer_name="Base", layer_inverted=False,
                bat_l=88, bat_r=76, active_mods={"C", "S"},
                hid_text="SYS:OK", hid_inverted=False,
                energy=5, usb_active=True,
            ),
        ),
        (
            "TURBO - LAYER+CAPS",
            build_oled_mockup(
                frame_map["cybercat_turbo_0"], icon_map,
                layer_name="Game_base", layer_inverted=True,
                bat_l=87, bat_r=75, active_mods={"A", "S"},
                hid_text="CAPS", hid_inverted=True,
                energy=10, usb_active=False,
            ),
        ),
        (
            "SLEEP - AFK",
            build_oled_mockup(
                frame_map["cybercat_sleep_1"], icon_map,
                layer_name="Base", layer_inverted=False,
                bat_l=86, bat_r=74, active_mods=set(),
                hid_text="SYS:OK", hid_inverted=False,
                energy=0, usb_active=True,
            ),
        ),
    ]
    mockup_path = ARTIFACT_DIR / "cybercat_oled_mockup.png"
    render_oled_png(mockups, cols=2, rows=2, scale=4, out_path=mockup_path)

    print(f"Generated {len(frames)} cat frames, {len(icons)} icons.")
    print(f"Previews: {sheet_path} , {mockup_path}")


if __name__ == "__main__":
    main()
