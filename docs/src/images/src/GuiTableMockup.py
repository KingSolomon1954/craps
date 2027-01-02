#!/usr/bin/env python3
#
# Draws the mockups of the GUI's table screen as SVG files:
#
#   docs/src/images/src/GuiTableMockup.py docs/src/images/pub
#
#   GuiTableMockup.svg         the table
#   GuiProgressiveMockup.svg   with the progressive bets window open
#   GuiStatesMockup.svg        parts that change, in each of their states
#   GuiWindowsMockup.svg       with the dice, messages and player windows
#
# The numbers here are the proposed layout, in the GUI's design units
# (1920 x 1080). They are a sketch to agree on, not used by the game.

import sys
from html import escape
from pathlib import Path
from xml.etree import ElementTree

W, H = 1920, 1080
CHIP = 28                       # chip diameter
MIN_FONT = 18                   # smallest text, 12 pixels at 1280 x 720
WHITE = "#ffffff"
# Each of these is a color gradient, defined in DEFS
GOLD, DARK, RAIL, FELT, FELT2, HOT, RED, COUNT, LEAD, DIE = (
    f"url(#{n})" for n in ("gold", "dark", "rail", "felt", "felt2", "hot",
                           "red", "count", "lead", "die"))
WIN, LOSE, POINT = "#5fe08a", "#ff7a70", "#d9a2ff"
SEATS = [                       # name, balance, net, seat color, skin
    ("Ivy",    1240,  240, "#ff7043", "#f1c7a3"),
    ("Marcus",  860, -140, "#4dd8f0", "#8d5a3b"),
    ("You",    2015,  515, "#ffd23f", "#e9b48c"),
    ("Lola",    430,  -70, "#4cd964", "#c98f64"),
    ("Dutch",  3300,  300, "#e58cff", "#f3d2b8"),
    (None, 0, 0, "#7f8db8", ""),
]
SHOOTER = 3
VALUE = {1: "#e8e8e8", 5: "#c0392b", 25: "#1e8449", 100: "#222222"}

# Sample bets by location: (seat, wager, odds)
BETS = {
    "LAY 4": [(4, 100, 0)], "LAY 10": [(4, 100, 0), (1, 25, 0)],
    "DON'T COME 9": [(4, 25, 100)],
    "COME 5": [(0, 5, 25), (2, 25, 25)], "COME 8": [(3, 5, 0)],
    "PLACE 6": [(0, 5, 0), (1, 25, 0), (2, 25, 0), (3, 5, 0)],
    "PLACE 8": [(0, 5, 0), (1, 25, 0), (3, 5, 0)], "PLACE 5": [(1, 25, 0)],
    "BUY 4": [(1, 25, 0), (2, 100, 0)], "BUY 10": [(2, 100, 0)],
    "Don't Come": [(4, 25, 0)], "Come": [(1, 5, 0)],
    "Field": [(0, 5, 0), (3, 1, 0)], "Don't Pass": [(4, 100, 100)],
    "Pass Line": [(0, 5, 25), (1, 25, 25), (2, 25, 100), (3, 5, 5)],
    "Hard 6": [(3, 5, 0), (0, 5, 0)], "Hard 8": [(2, 25, 0)],
    "C & E": [(1, 5, 0)], "World": [(3, 5, 0)],
}

# The progressive bets: name, lowest count that pays, last count, and sample
# bets (seat, wager, count reached)
RUNS_L = [
    ("PassLine Run", 3, 6, [(0, 5, 1), (2, 25, 1)]),
    ("DontPass Run", 3, 10, [(4, 25, 4)]),
    ("Craps Run", 1, 3, []),
    ("Natural Run", 1, 4, [(3, 5, 0)]),
    ("Field Run", 3, 7, [(0, 5, 2)]),
]
RUNS_R = [
    ("Point Ratchet", 3, 6, [(2, 5, 1)]),
    ("Edge Ratchet", 2, 5, []),
    ("Rainbow Ratchet", 5, 10, [(1, 5, 3), (2, 5, 3), (4, 25, 3)]),
    None,
    ("DontField Run", 3, 10, []),
]
NUMS, HARD = [4, 5, 6, 8, 9, 10], [4, 6, 8, 10]
RUNS_N = [                      # the bets that take a number
    ("Place Run", 1, 4, NUMS, {6: [(2, 5, 0)], 8: [(2, 5, 2), (1, 5, 1)]}),
    ("DontPlace Run", 6, 9, NUMS, {4: [(4, 25, 7)]}),
    ("Hardway Run", 1, 3, HARD, {8: [(2, 5, 1), (3, 5, 0)]}),
    ("Easyway Run", 1, 4, HARD, {6: [(0, 5, 2)]}),
]
PROG = [b for r in RUNS_L + RUNS_R if r for b in r[3]] + \
       [b for r in RUNS_N for v in r[4].values() for b in v]

out, spots = [], set()


def money(n, sign=False):
    return ("-" if n < 0 else "+" if sign else "") + f"${abs(n):,}"


def net_color(n):
    return WIN if n > 0 else LOSE if n < 0 else WHITE


def on_table(seat):
    """Number and amount of a player's bets, the progressives too"""
    a = [w + o for v in BETS.values() for s, w, o in v if s == seat]
    a += [w for s, w, _ in PROG if s == seat]
    return len(a), sum(a)


def linear(name, *stops):
    """Top to bottom"""
    return (f'<linearGradient id="{name}" x1="0" y1="0" x2="0" y2="1">' +
            "".join(f'<stop offset="{o}" stop-color="{c}"/>'
                    for o, c in stops) + "</linearGradient>")


def radial(name, cx, cy, r, *stops):
    """Around one point of the screen, so all the cells share one light"""
    return (f'<radialGradient id="{name}" gradientUnits="userSpaceOnUse" '
            f'cx="{cx}" cy="{cy}" r="{r}">' +
            "".join(f'<stop offset="{o}" stop-color="{c}"/>'
                    for o, c in stops) + "</radialGradient>")


DEFS = "<defs>" + "".join([
    linear("gold", (0, "#fff3b0"), (.5, "#f0c63f"), (1, "#c08e1c")),
    linear("dark", (0, "#1a2f78"), (1, "#070f2e")),
    linear("red", (0, "#c22a55"), (1, "#5e0a22")),
    linear("felt2", (0, "#2445a8"), (1, "#132a78")),
    linear("hot", (0, "#6b92ff"), (1, "#3f66dc")),
    linear("count", (0, "#3852b8"), (1, "#22357f")),
    linear("lead", (0, "#17276a"), (1, "#0b153e")),
    linear("die", (0, "#e0304a"), (1, "#970f20")),
    radial("felt", 960, 480, 980, (0, "#2045b8"), (1, "#11276f")),
    radial("rail", 960, 520, 1080, (.6, "#127342"), (1, "#042414")),
]) + "</defs>"


def rect(x, y, w, h, fill="none", stroke="none", sw=2, r=0, extra=""):
    out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" '
               f'fill="{fill}" stroke="{stroke}" stroke-width="{sw}" {extra}/>')


def circle(x, y, r, fill, stroke="none", sw=2, extra=""):
    out.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{fill}" '
               f'stroke="{stroke}" stroke-width="{sw}" {extra}/>')


def text(x, y, s, size=MIN_FONT, fill=WHITE, anchor="middle", bold=True,
         family="Georgia, serif"):
    assert size >= MIN_FONT, s
    out.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{fill}" '
               f'text-anchor="{anchor}" font-family="{family}" '
               f'font-weight="{"bold" if bold else "normal"}">{escape(s)}</text>')


def chip(x, y, value, seat, r=CHIP / 2):
    """The middle shows the value, the ring shows whose it is."""
    circle(x, y + 2, r, "#000", extra='opacity="0.35"')
    circle(x, y, r - 1.5, VALUE[value], SEATS[seat][3], 3.5)
    circle(x, y, r * 0.45, "none", "#fff", 1.2, 'opacity="0.7"')


def mark(x, y, seat, r=8):
    """A progressive bet's marker, in the seat's color"""
    circle(x, y, r, SEATS[seat][3], DARK, 2)


def spot(name, x, y, w, h, cx, cy, hot=False, slot=45, new=True):
    """One betting location, a cell of the grid: neighbors share a line.
    Each seat always has the same place in it, three across and two down
    around cx, cy."""
    if new:
        spots.add(name)
    rect(x, y, w, h, HOT if hot else FELT, WHITE, 2.5)
    for seat, wager, odds in BETS.get(name, ()):
        px = cx + (seat % 3 - 1) * slot
        py = cy + (seat // 3) * (CHIP + 1) - CHIP / 2
        if odds:
            chip(px + 7, py, max(v for v in VALUE if v <= odds), seat)
            px -= 7
        chip(px, py, wager, seat)


def hand(x, y, angle, skin, sleeve, scale=1.0, flip=1, reach=0):
    """A cartoon hand from above, fingers pointing up before rotation."""
    parts = [(-22, -46, 11, 40), (-10, -54, 11, 48), (2, -52, 11, 46),
             (13, -43, 10, 38), (-23, -20, 46, 46)]
    out.append(f'<g transform="translate({x} {y}) rotate({angle}) '
               f'scale({scale * flip} {scale})">')
    rect(-21, 34, 42, 30 + reach, sleeve, "#1a0d08", 3, 5)
    rect(-25, 24, 50, 14, "#fff", "#1a0d08", 3, 5)
    out.append(f'<g transform="rotate(38 -20 2)">')
    rect(-34, -24, 13, 36, skin, "#1a0d08", 3, 6)
    out.append('</g>')
    for stroke, sw in (("#1a0d08", 5), ("none", 0)):
        for px, py, w, h in parts:
            rect(px, py, w, h, skin, stroke, sw, 6 if w < 20 else 14)
    out.append('</g>')


def die(x, y, n, s=40):
    rect(x, y, s, s, DIE, "#5c0a14", 2, 8)
    a, b, c = s * .25, s * .5, s * .75
    for dx, dy in {1: [(b, b)], 2: [(a, a), (c, c)],
                   3: [(a, a), (b, b), (c, c)],
                   4: [(a, a), (a, c), (c, a), (c, c)],
                   5: [(a, a), (a, c), (b, b), (c, a), (c, c)],
                   6: [(a, a), (a, b), (a, c), (c, a), (c, b), (c, c)]}[n]:
        circle(x + dx, y + dy, s * .095, "#fff")


def window(x, y, w, h, title):
    """A window the user can move, resize and close"""
    rect(x + 8, y + 10, w, h, "#000", r=12, extra='opacity="0.45"')
    rect(x, y, w, h, DARK, GOLD, 4, 12)
    out.append(f'<path d="M{x + 2} {y + 40} v-26 a12 12 0 0 1 12 -12 '
               f'h{w - 28} a12 12 0 0 1 12 12 v26 z" fill="{RED}"/>')
    text(x + w / 2, y + 29, title, 22, GOLD)
    text(x + w - 26, y + 30, "✕", 22, WHITE)
    for k in (8, 15, 22):
        out.append(f'<path d="M{x + w - k} {y + h - 6} L{x + w - 6} '
                   f'{y + h - k}" stroke="{GOLD}" stroke-width="2"/>')


def messages(x, y, w, h, lines):
    window(x, y, w, h, "Messages")
    for i, parts in enumerate(lines):
        spans = "".join(f'<tspan fill="{c}">{escape(s)}</tspan>'
                        for s, c in parts)
        out.append(f'<text x="{x + 16}" y="{y + 64 + i * 25}" font-size="18" '
                   f'font-family="Georgia, serif" xml:space="preserve">'
                   f'{spans}</text>')
    bar = h - 72
    rect(x + w - 18, y + 46, 9, bar, "#2a3a78", r=4)
    rect(x + w - 18, y + 46 + bar * 0.6, 9, bar * 0.4, GOLD, r=4)


def plate(x, y, seat, w=212, end=False):
    """Name, balance (net), and what is on the table"""
    name, bal, net, color, _ = SEATS[seat]
    h = 104 if end else 84
    if name is None:
        rect(x - w / 2, y - h / 2, w, h, "none", "#5f9a78", 2, 8,
             'stroke-dasharray="6 5"')
        text(x, y + 6, "Open", 20, "#a9d3b8", bold=False)
        return
    rect(x - w / 2, y - h / 2, w, h, DARK, color, 5 if seat == 2 else 3, 8)
    text(x, y - h / 2 + 24, name + (" ⚄" if seat == SHOOTER else ""), 20,
         color)
    n, amount = on_table(seat)
    if end:
        text(x, y - 5, money(bal))
        text(x, y + 18, money(net, True), fill=net_color(net))
        text(x, y + 41, f"{n}: {money(amount)}", bold=False)
    else:
        out.append(f'<text x="{x}" y="{y + 6}" font-size="18" fill="{WHITE}" '
                   f'text-anchor="middle" font-family="Georgia, serif" '
                   f'font-weight="bold">{money(bal)} (<tspan '
                   f'fill="{net_color(net)}">{money(net, True)}</tspan>)'
                   f'</text>')
        text(x, y + 31, f"{n} bets, {money(amount)}", bold=False)


def pair(seat, x, y, angle, gap, flips=(-1, 1)):
    if SEATS[seat][0]:
        for flip in flips:
            dx, dy = (flip * gap, 0) if angle == 0 else (0, flip * gap)
            hand(x + dx, y + dy, angle, SEATS[seat][4], SEATS[seat][3], 0.72,
                 flip if angle != 90 else -flip)


def draw_bars():
    """The menus and the title, then the roll history"""
    rect(0, 0, W, 46, DARK)
    for i, s in enumerate(["Game", "Betting", "View", "Stats", "Help"]):
        text(70 + i * 112, 31, s, 22, GOLD)
    text(960, 33, "♛  Las Vegas Strip  ♛", 30, GOLD)
    text(1890, 31, "Min $10   Max $2,000   Odds 5x", 20, WHITE, "end", False)
    rect(0, 46, W, 44, "#050b24", GOLD, 2)
    text(20, 75, "ROLLS", MIN_FONT, GOLD, "start")
    x = 124
    # Newest first, colored as in the console: p point, w winner, s seven-out
    for r in ("8 11 5 6p 7s 9 8 12 10 4 4 5 6p 11 10w 9 3 10p 7s 8 7 9w 4 9p "
              "7s 6 10 5 8p 7w 6w 12 8 4 6p 2 7s 11 5p 9 10 7s 6 4p 3 5 "
              "9w 11 6").split():
        color = {"p": POINT, "w": GOLD, "s": LOSE}.get(r[-1], WHITE)
        text(x, 76, r.rstrip("pws"), 22, color, bold=color != WHITE)
        x += 37


def point_panel(x, y, come_out=False):
    """The point, the roll number, the shooter and the last roll"""
    rect(x, y, 620, 74, DARK, GOLD, 2, 8)
    if come_out:
        text(x + 16, y + 31, "COME OUT", 24, POINT, "start")
    else:
        text(x + 16, y + 31, "Point 6", 24, GOLD, "start")
    text(x + 16, y + 60, "Roll #113" if come_out else "Roll #112", 20, WHITE,
         "start", False)
    text(x + 190, y + 31, "Shooter", MIN_FONT, GOLD, "start", False)
    text(x + 190, y + 60, SEATS[SHOOTER][0], 22, SEATS[SHOOTER][3], "start")
    text(x + 422, y + 45, "Last roll", MIN_FONT, GOLD, "start", False)
    die(x + 518, y + 17, 4 if come_out else 5)
    die(x + 566, y + 17, 3)


def house_panel(x, y):
    rect(x, y, 610, 74, DARK, GOLD, 2, 8)
    n = sum(on_table(s)[0] for s in range(6))
    amount = sum(on_table(s)[1] for s in range(6))
    text(x + 10, y + 45, "HOUSE", 20, GOLD, "start")
    for dx, tab, rows in (
            (112, 92, [("Net", "-$845", LOSE),
                       ("On table", f"{n} bets, {money(amount)}", WHITE),
                       ("Last", "+$20  120W, 100L", WIN)]),
            (408, 62, [("Bets", "116", WHITE), ("Won", "74, 63.79%", WHITE),
                       ("Lost", "42, 36.21%", WHITE)])):
        for i, (label, value, color) in enumerate(rows):
            text(x + dx, y + 20 + i * 23, label, MIN_FONT, GOLD, "start",
                 False)
            text(x + dx + tab, y + 20 + i * 23, value, MIN_FONT, color,
                 "start", False)


def draw_rail():
    """The rail, and on the house's side the point, the chips, the house"""
    rect(8, 96, 1904, 878, RAIL, GOLD, 5, 46)
    rect(118, 180, 1684, 676, FELT2, GOLD, 5, 6)
    point_panel(128, 104)
    rect(762, 112, 406, 58, "#04200f", GOLD, 2, 8)
    for i, v in enumerate([100, 100, 25, 5, 5, 1]):
        for k in range(4):
            chip(792 + i * 64 + k * 6, 141, v, 5, 17)
    house_panel(1182, 104)


GX, GY, TAG, COL = 128, 190, 96, 158
GR = GX + TAG + 6 * COL         # where the numbers end and the props start
GE = 1792


def draw_numbers():
    y = GY
    for tag, h in [("LAY", 62), ("DON'T COME", 62), (None, 50), ("COME", 62),
                   ("PLACE", 62), ("BUY", 62)]:
        rect(GX, y, TAG, h, FELT2, WHITE, 2.5)
        words = tag.split() if tag else []
        for k, w in enumerate(words):
            text(GX + TAG / 2, y + h / 2 + 7 + (k * 2 - len(words) + 1) * 11,
                 w, MIN_FONT, GOLD)
        for i, n in enumerate(NUMS):
            x = GX + TAG + i * COL
            if tag:
                spot(f"{tag} {n}", x, y, COL, h, x + COL / 2, y + h / 2,
                     (tag, n) == ("PLACE", 8))
                continue
            rect(x, y, COL, h, FELT2, WHITE, 2.5)
            text(x + COL / 2 - (16 if n == 6 else 0), y + 38, {6: "SIX", 9: "NINE"}.get(n, str(n)),
                 36, GOLD)
            if n == 6:
                circle(x + 131, y + 25, 19, "#fff", "#222", 3)
                text(x + 131, y + 31, "ON", MIN_FONT, "#111", family="Arial")
        y += h

    w = GR - GX
    spot("Don't Come", GX, 550, 254, 76, GX + 190, 588, slot=32)
    text(GX + 72, 582, "DON'T", 22, GOLD)
    text(GX + 72, 609, "COME", 22, GOLD)
    spot("Come", GX + 254, 550, w - 254, 76, GR - 80, 588)
    text(GX + 560, 601, "COME", 40, GOLD)
    spot("Field", GX, 626, w, 76, GR - 80, 664)
    text(GX + 90, 675, "FIELD", 32, GOLD)
    for i, s in enumerate("②  3  4  9  10  11  ⑫".split()):
        text(GX + 330 + i * 80, 664, s, 28)
    text(GX + 330, 690, "2 to 1", bold=False)
    text(GX + 810, 690, "3 to 1", bold=False)
    spot("Don't Pass", GX, 702, w, 62, GR - 80, 733)
    text(GX + 372, 743, "DON'T PASS   ·   PUSH", 28, GOLD)
    die(GX + 552, 713, 6)
    die(GX + 598, 713, 6)
    spot("Pass Line", GX, 764, w, 82, GR - 80, 805)
    text(GX + 420, 822, "PASS LINE", 46, GOLD)


def progressive_title(x, y, w, hot=False):
    rect(x, y, w, 46, HOT if hot else FELT2, WHITE, 2.5)
    text(x + w / 2, y + 31, "♛  PROGRESSIVE BETS  ♛  ▸", 24,
         WHITE if hot else GOLD)


def draw_props():
    w, half = GE - GR, (GE - GR) / 2

    def prop(name, x, y, pw, h, pays):
        spot(name, x, y, pw, h, x + pw - 72, y + h / 2, slot=36)
        text(x + 16, y + h / 2 - 3, name, 22, GOLD, "start")
        text(x + 16, y + h / 2 + 20, pays, anchor="start", bold=False)

    def title(y, h, s):
        rect(GR, y, w, h, FELT2, WHITE, 2.5)
        text(GR + half, y + 29, f"♛  {s}  ♛", 24, GOLD)

    title(190, 40, "HARDWAYS")
    for i, (n, pays) in enumerate([(6, "9 to 1"), (8, "9 to 1"),
                                   (4, "7 to 1"), (10, "7 to 1")]):
        x, y = GR + i % 2 * half, 230 + i // 2 * 94
        spot(f"Hard {n}", x, y, half, 94, x + half - 68, y + 47, slot=36)
        die(x + 14, y + 12, n // 2, 40)
        die(x + 60, y + 12, n // 2, 40)
        text(x + 116, y + 43, str(n), 30, GOLD, "start")
        text(x + 14, y + 78, f"Hard, {pays}", anchor="start", bold=False)
    title(418, 41, "ONE ROLL BETS")
    for i, (n, pays) in enumerate([("Any Seven", "4 to 1"),
                                   ("Any Craps", "7 to 1"),
                                   ("C & E", "2, 3, 12 and 11"),
                                   ("7 or 11", "7 and 11"),
                                   ("Horn", "2, 3, 11, 12"),
                                   ("World", "Horn and 7")]):
        prop(n, GR + i % 2 * half, 459 + i // 2 * 81, half, 81, pays)

    # The progressive strip: one box a seat, count over amount
    progressive_title(GR, 702, w)
    for s in range(6):
        x, cw = GR + s * w / 6, w / 6
        a = [b[1] for b in PROG if b[0] == s]
        taken = SEATS[s][0]
        for y, value in ((748, str(len(a))), (797, money(sum(a)))):
            rect(x, y, cw, 49, SEATS[s][3] if taken else FELT2, WHITE, 2.5)
            if taken:
                text(x + cw / 2, y + 33, value, 24, "#101010")


def draw_players(reaching):
    """A pair of hands on the rail each, seat 1 to 6 left to right"""
    pair(0, 72, 518, 90, 92)
    plate(64, 518, 0, 104, True)
    for k, seat in enumerate([1, 2, 3, 4]):
        x = 336 + k * 416
        pair(seat, x, 908, 0, 134, (-1,) if seat == 1 and reaching else (-1, 1))
        plate(x, 914, seat)
    plate(1856, 518, 5, 104, True)


def draw_strip(button):
    """The user's chips and the roll button"""
    rect(0, 980, W, 100, DARK, GOLD, 2)
    for i, v in enumerate([1, 5, 25, 100]):
        cx = 740 + i * 98
        circle(cx, 1030, 41, VALUE[v], GOLD, 5)
        circle(cx, 1030, 29, "none", "#fff", 2, 'stroke-dasharray="7 6"')
        text(cx, 1038, f"${v}", 20 if v == 100 else 26,
             "#111" if v == 1 else "#fff")
    rect(1106, 995, 160, 70, "#000", GOLD, 3, 10)
    text(1186, 1042, "$30", 34, GOLD)
    for i, s in enumerate(["Clear", "Undo"]):
        rect(1284 + i * 122, 995, 110, 70, FELT2, GOLD, 2, 10)
        text(1339 + i * 122, 1038, s, 24)
    roll_button(1532, 989, button)


def roll_button(x, y, state):
    """Pause, then the roll button, which holds a buddy's countdown"""
    rect(x, y + 6, 58, 70, FELT2, GOLD, 2, 10)
    if state == "paused":
        out.append(f'<path d="M{x + 20} {y + 26} l22 15 l-22 15 z" '
                   f'fill="{GOLD}"/>')
    else:
        for dx in (19, 33):
            rect(x + dx, y + 27, 8, 28, GOLD, r=2)
    x += 70
    rolling = state == "rolling"
    rect(x, y, 300, 82, "#4a3040" if rolling else RED,
         "#9c8a5a" if rolling else GOLD, 5, 16)
    if state in ("ready", "rolling"):
        text(x + 150, y + 54, "ROLLING" if rolling else "ROLL DICE", 36,
             "#b8a878" if rolling else GOLD)
        return
    left = 0.6                          # the part of the wait that is left
    rect(x, y, 300, 82, "#451823", r=16)
    rect(x, y, 300 * left, 82, RED, r=16)
    rect(x + 150, y, 300 * left - 150, 82, RED)         # its end is straight
    rect(x, y, 300, 82, "none", GOLD, 5, 16)
    text(x + 150, y + 42, "ROLL DICE", 32, GOLD)
    text(x + 150, y + 68,
         f"{SEATS[SHOOTER][0]} in 6 s" +
         (" (paused)" if state == "paused" else ""), 20, WHITE)


def draw_table(reaching=True, button="counting"):
    out.append(f'<svg xmlns="http://www.w3.org/2000/svg" '
               f'viewBox="0 0 {W} {H}">{DEFS}')
    rect(0, 0, W, H, "#050b24")
    draw_bars()
    draw_rail()
    draw_numbers()
    draw_props()
    draw_players(reaching)
    draw_strip(button)


def pointer(x, y):
    out.append(f'<path d="M{x} {y} l0 30 l8 -7 l6 13 l6 -3 l-6 -12 l10 0 z" '
               f'fill="#fff" stroke="#000" stroke-width="2"/>')


MARCUS, LOLA = [(SEATS[i][0], SEATS[i][3]) for i in (1, 3)]
LINES = [
    [LOLA, (" won ", WHITE), ("$1", WIN), (" on Field", WHITE)],
    [LOLA, (" has the dice. The point is 6.", WHITE)],
    [MARCUS, (" bets ", WHITE), ("$5", WIN), (" on Come", WHITE)],
]


def progressive_window():
    """Every progressive bet and every player's bets on it"""
    X, Y, B, R = 236, 100, 50, 38        # corner, box width, box height
    window(X, Y, 1448, 742, "Progressive Bets")

    def boxes(x, y, first, last, bets, hot=False):
        """The betting box, then one box for each count"""
        for c in range(last + 1):
            fill = (HOT if hot else FELT) if c == 0 else \
                   LEAD if c < first else COUNT
            rect(x + c * B, y, B, R, fill, WHITE, 2)
            here = [s for s, _, n in bets if n == c]
            if c and not here:
                text(x + c * B + B / 2, y + 25, str(c), MIN_FONT,
                     GOLD if c >= first else "#8f9cc9", bold=False)
            for s in here:
                mark(x + c * B + B / 2 + (s % 3 - 1) * 15,
                     y + R / 2 + (s // 3 * 2 - 1) * 8, s)

    for x, runs in ((X + 24, RUNS_L), (X + 874, RUNS_R)):
        for i, run in enumerate(runs):
            if run:
                y = Y + 50 + i * 67
                text(x, y + 17, run[0], 20, GOLD, "start")
                boxes(x, y + 23, run[1], run[2], run[3])
                spots.add(run[0])
    x = X + 16
    for name, first, last, numbers, bets in RUNS_N:
        y = Y + 398
        text(x + 38, y + 16, name, 20, GOLD, "start")
        for i, n in enumerate(numbers):
            text(x + 18, y + 26 + i * R + 26, str(n), 20)
            boxes(x + 38, y + 26 + i * R, first, last, bets.get(n, ()),
                  (name, n) == ("Hardway Run", 6))
            spots.add(f"{name} {n}")
        x += 38 + (last + 1) * B + 16
    for s in range(5):
        a = [b[1] for b in PROG if b[0] == s]
        lx = X + 40 + s * 230
        mark(lx, Y + 706, s, 10)
        text(lx + 20, Y + 712, f"{SEATS[s][0]}  {len(a)}, {money(sum(a))}",
             20, SEATS[s][3], "start")
    rect(X + 1220, Y + 686, 180, 40, FELT2, GOLD, 2, 8)
    text(X + 1310, Y + 713, "Payouts", 20)
    # The tip sits in the free corner under the short tables
    tx = X + 16 + 38 + 250 + 16 + 38 + 500 + 16 + 38
    rect(tx, Y + 596, 506, 66, "#050b24", GOLD, 3, 8)
    text(tx + 253, Y + 623, "Hardway Run on 6, wins from 1 in a row", 20, GOLD)
    text(tx + 253, Y + 648, "Click the first box to bet $30", bold=False)
    pointer(tx + 28, Y + 480)


def dice_window():
    X, Y = 470, 196
    window(X, Y, 700, 420, "Lola is rolling   ·   Point 6")
    rect(X + 12, Y + 50, 676, 344, FELT, WHITE, 3, 8)
    text(X + 350, Y + 118, "♛", 60, "#3d63d6")
    for x0, y0, bend in ((170, 330, 90), (190, 350, 160)):
        out.append(f'<path d="M{X + x0} {Y + y0} q{bend} -210 {bend + 130} '
                   f'-120 t150 30" fill="none" stroke="#fff" opacity="0.55" '
                   f'stroke-width="3" stroke-dasharray="4 12"/>')
    for x, y, a, n in ((430, 170, 24, 5), (530, 250, -17, 3)):
        out.append(f'<g transform="translate({X + x} {Y + y}) rotate({a})">')
        rect(-44, -36, 92, 92, "#000", r=18, extra='opacity="0.35"')
        die(-46, -46, n, 92)
        out.append('</g>')
    hand(X + 130, Y + 318, 38, SEATS[3][4], SEATS[3][3], 1.15, 1, 6)


def player_window():
    X, Y = 190, 640
    n, amount = on_table(1)
    rect(X + 6, Y + 8, 292, 206, "#000", r=10, extra='opacity="0.45"')
    rect(X, Y, 292, 206, DARK, SEATS[1][3], 4, 10)
    text(X + 146, Y + 30, "Marcus", 22, SEATS[1][3])
    rows = [("Balance", "$860", WHITE), ("Net", "-$140", LOSE),
            ("Bets", "55  21W, 34L", WHITE), ("Won", "38.18%", WHITE),
            ("Last", "+$80  180W, 100L", WIN),
            ("On table", f"{n} bets, {money(amount)}", WHITE)]
    for i, (label, value, color) in enumerate(rows):
        text(X + 14, Y + 58 + i * 26, label, MIN_FONT, GOLD, "start", False)
        text(X + 104, Y + 58 + i * 26, value, MIN_FONT, color, "start", False)
    pointer(350, 890)


def save(name):
    out.append("</svg>")
    svg = "\n".join(out) + "\n"
    ElementTree.fromstring(svg)         # stops here if it is not valid
    (Path(sys.argv[1]) / name).write_text(svg, encoding="utf-8")
    out.clear()


# ---- The table, with Marcus betting and the mouse on Place 8

draw_table()
hand(615, 581, 25, SEATS[1][4], SEATS[1][3], 0.8, 1, 392)
chip(636, 536, 5, 1)
messages(8, 982, 640, 96, LINES[1:])
rect(720, 496, 262, 66, "#050b24", GOLD, 3, 8)
text(851, 523, "Place 8, pays 7 to 6", 20, GOLD)
text(851, 547, "Click to bet $30", bold=False)
pointer(792, 448)
save("GuiTableMockup.svg")

# ---- The progressive bets window

draw_table(False)
messages(8, 982, 640, 96, LINES[1:])
progressive_window()
save("GuiProgressiveMockup.svg")

# ---- The dice, messages and player windows

draw_table(False, "rolling")
dice_window()
player_window()
messages(1200, 330, 560, 300, [
    [("Seven out", LOSE)],
    [MARCUS, (" won ", WHITE), ("$46", WIN), (", 1W, 0L", WHITE)],
    [("Dutch", SEATS[4][3]), (" lost ", WHITE), ("$200", LOSE),
     (", 0W, 2L", WHITE)],
    [LOLA, (" is the new shooter", WHITE)],
    [("Ivy", SEATS[0][3]), (" bets ", WHITE), ("$5", WIN),
     (" on Pass Line", WHITE)]] + LINES)
save("GuiWindowsMockup.svg")

# ---- The parts that change, in each of their states

out.append(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1640 350">'
           f'{DEFS}')
rect(0, 0, 1640, 350, RAIL)
for i, (state, label) in enumerate([
        ("ready", "Waiting for you to roll"),
        ("counting", "A buddy is about to roll"),
        ("paused", "Paused"), ("rolling", "Dice in the air")]):
    text(200 + i * 412, 26, label, 20)
    roll_button(17 + i * 412, 38, state)
for i, label in enumerate(["The point is on", "No point"]):
    text(440 + i * 760, 150, label, 20)
    point_panel(130 + i * 760, 162, i == 1)
for i, label in enumerate(["Progressive title", "With the mouse over it"]):
    text(440 + i * 760, 268, label, 20)
    progressive_title(130 + i * 760, 282, 620, i == 1)
pointer(1440, 306)
save("GuiStatesMockup.svg")

print(len(spots), "betting spots")
