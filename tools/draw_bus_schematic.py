#!/usr/bin/env python3
"""Draw the Aldones bus schematic (typical devices) as a PDF.
Design source: Signals.md / Signals.h, Andrew Fine, 2026-12-16."""
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch

INK = "#1a1a2e"
BUS = "#14477e"
AIR = "#8a6d1a"
OPEN = "#a33327"
FAINT = "#9aa3ad"

fig, ax = plt.subplots(figsize=(11, 8.5), dpi=200)
ax.set_xlim(0, 110); ax.set_ylim(0, 85); ax.axis("off")

def box(x, y, w, h, title, lines, fc="white", ec=INK, lw=1.4, tc=INK):
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.25",
                                fc=fc, ec=ec, lw=lw, mutation_scale=1.0))
    ax.text(x + w/2, y + h - 2.6, title, ha="center", va="center",
            fontsize=10.5, fontweight="bold", color=tc)
    for i, s in enumerate(lines):
        ax.text(x + w/2, y + h - 6.1 - 3.2*i, s, ha="center", va="center",
                fontsize=8.3, color=tc)

def hline(x1, x2, y, c=INK, lw=1.1, ls="-"):
    ax.plot([x1, x2], [y, y], color=c, lw=lw, ls=ls, solid_capstyle="round")

def vline(x, y1, y2, c=INK, lw=1.1, ls="-"):
    ax.plot([x, x], [y1, y2], color=c, lw=lw, ls=ls, solid_capstyle="round")

def bus_h(x1, x2, y, label, lx):
    ax.plot([x1, x2], [y, y], color=BUS, lw=3.2, solid_capstyle="butt")
    ax.plot([x1 + 2.2, x1 + 5.4], [y - 1.5, y + 1.5], color=BUS, lw=1.6)
    ax.text(lx, y + 1.5, label, ha="center", va="bottom",
            fontsize=8.6, color=BUS, fontweight="bold")

def dot(x, y, c=INK):
    ax.plot([x], [y], marker="o", ms=4.5, color=c)

# ---------------------------------------------------------------- title
ax.text(55, 83.4, "ALDONES — BUS SCHEMATIC (TYPICAL DEVICES)", ha="center",
        fontsize=15, fontweight="bold", color=INK)
ax.text(55, 80.7, "Shared buses, internal decode at every receiver, one engaged talker at a time — per Signals.md / Signals.h",
        ha="center", fontsize=9.3, color="#444444")

# ---------------------------------------------------------------- Keeper
box(4, 62, 30, 13.5, "KEEPER", ["the loader: Keller (XIAO C6) fills the role",
                                "10 of 11 edge lines used",
                                "tile upload by UDP (air)"])
for yy, lab in [(72.5, "ADDR 5"), (69.3, "OE"), (66.1, "COMMO")]:
    hline(34, 38, yy, lw=1.4)
    ax.text(33.2, yy, lab, ha="right", va="center", fontsize=8.2, fontweight="bold")

# ---------------------------------------------------------------- tier 1 buses
bus_h(38, 104, 72.5, "ADDRESS 5 — frame (high 3) + channel (low 2), shared by all frame stones", lx=72)
hline(38, 104, 69.3, lw=1.4)
ax.text(72, 70.5, "OUTPUT ENABLE — lines rest quiet while low", ha="center",
        fontsize=8.6, color=INK, fontweight="bold")
hline(38, 104, 66.1, lw=1.6)
ax.annotate("", xy=(74, 66.1), xytext=(68, 66.1),
            arrowprops=dict(arrowstyle="<->", color=INK, lw=1.4))
ax.text(79, 64.0, "COMMO 1 — bidirectional, open-drain: strobe down, pulse-count report back",
        ha="center", fontsize=8.6, fontweight="bold", color=INK)

# UDP air hop: Keeper top, arcing over the buses to frame stone 1's top edge
ax.add_patch(FancyArrowPatch((24, 75.6), (52, 61.2),
             connectionstyle="arc3,rad=-0.22", arrowstyle="-|>",
             mutation_scale=16, color=AIR, lw=1.6, linestyle=(0, (5, 3))))
ax.text(6, 77.6, "UDP tile upload — the air hop, no pin", ha="left",
        fontsize=8.8, color=AIR, fontweight="bold")

# ---------------------------------------------------------------- frame stones
box(44, 49.5, 24, 11, "FRAME STONE 1", ["decodes ADDR internally",
                                        "10 lines, tally below"])
box(76, 49.5, 24, 11, "FRAME STONES 2–8", ["same shared lines",
                                           "engage on their number"],
    fc="#f2f4f6", ec=FAINT, tc="#5a636d")
for fx in (56, 88):  # stubs up to the three tier-1 lines
    for yy in (72.5, 69.3, 66.1):
        vline(fx, 60.5, yy)
        dot(fx, yy)
vline(50, 60.5, 66.1, lw=1.6)  # commo into frame stone 1's bidirectional pin
dot(50, 66.1)

# ---------------------------------------------------------------- tier 2 buses
bus_h(18, 100, 44.5, "ADDRESS / COUNT 4 — shared by the chain; the Gray sweep: load address and check slot in one", lx=60)
vline(52, 44.5, 49.5, c=BUS, lw=2.0)          # frame stone 1 drives the addr bus
hline(18, 100, 41.3, lw=1.6)                   # commo bus for the chain
vline(50, 41.3, 49.5, lw=1.6)                  # commo out of frame stone 1's bottom
ax.text(60, 39.3, "COMMO 1 (continued) — the frame stone's one bidirectional pin serves both hops",
        ha="center", fontsize=8.6, fontweight="bold")

# ---------------------------------------------------------------- data stones
for i, dx in enumerate((20, 46, 72)):
    if i == 2:
        box(dx, 18, 24, 10, "DATA STONE 16", ["… stones 3–15 as drawn …",
                                              "8 signal lines"],
            fc="#f2f4f6", ec=FAINT, tc="#5a636d")
    else:
        box(dx, 18, 24, 10, f"DATA STONE {i+1}", ["ADDR 4 in · COMMO · PHASE 3 below",
                                                  "8 signal lines"])
    cx = dx + 12
    vline(cx - 3, 28, 44.5, c=BUS, lw=1.6); dot(cx - 3, 44.5)
    vline(cx + 3, 28, 41.3, lw=1.3);        dot(cx + 3, 41.3)
    vline(cx, 15, 18, c=INK, lw=1.4);       dot(cx, 15)

# ---------------------------------------------------------------- run phase
# The Keeper's 3 lines, down the left margin and along the bottom,
# wired in parallel to every data stone.
hline(2.2, 4, 64, lw=1.8)
vline(2.2, 15, 64, lw=1.8)
hline(2.2, 100, 15, lw=1.8)
ax.plot([4.5, 7.7], [13.5, 16.5], color=INK, lw=1.6)
ax.text(59, 16.4, "RUN PHASE 3 — the Keeper's lines, in parallel to all data stones (Phase.h)",
        ha="center", fontsize=8.6, fontweight="bold")

# ---------------------------------------------------------------- notes
notes = [
    "Reports (Status.h):  5 pulses = success · 3 = failure · silence = no report · any other count = garbled.",
    "Anything not exactly success resets the whole machine; the rate is then adjusted as a design change.",
    "Machine-wide commons are power, ground, and RF only — not drawn.  No three-line handshaking anywhere: data moves by multihop UDP; the wires carry control only.",
    "Tallies:  Keeper 10 / 11 · Frame stone 10 / 11 · Data stone 8.   Andrew Fine · Aldones · drawn 2026-12-16.",
]
for i, s in enumerate(notes):
    ax.text(4, 11.5 - 3.0*i, s, fontsize=8.8, color="#333333", va="center")

plt.tight_layout()
out = "/home/hatch/workspace/Aldones/Bus-Schematic.pdf"
fig.savefig(out)
fig.savefig("/tmp/bus-schematic.png")
print("wrote", out)
