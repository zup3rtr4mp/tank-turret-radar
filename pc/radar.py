"""Radar screen on the PC.

python pc/radar.py COM5              live, from the board (needs pyserial)
./sim | python pc/radar.py - out.png picture of a simulated run
"""
import sys

import matplotlib
if len(sys.argv) > 2:
    matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

MODES = ["MANUAL", "SCAN", "LOCK", "SEARCH"]
GREEN, RED = "#39ff6a", "#ff4040"
VIEW_CM = 150


def parse(line):
    p = line.strip().split(",")
    if len(p) != 5 or p[0] != "R":
        return None
    try:
        return tuple(map(int, p[1:]))
    except ValueError:
        return None


fig = plt.figure(figsize=(8, 5), facecolor="black")
ax = fig.add_subplot(projection="polar", facecolor="#021006")
ax.set_thetamin(0); ax.set_thetamax(180); ax.set_ylim(0, VIEW_CM)
ax.tick_params(colors=GREEN); ax.grid(color=GREEN, alpha=0.25)
dots = ax.scatter([], [], s=28)
beam, = ax.plot([], [], color=GREEN, lw=2)
title = ax.set_title("", color=GREEN, family="monospace")
seen = {}     # pan angle -> latest distance


def update(pan, tilt, cm, mode):
    seen[pan] = cm
    pts = [(np.radians(a), d) for a, d in seen.items() if 0 < d <= VIEW_CM]
    dots.set_offsets(pts if pts else np.empty((0, 2)))
    dots.set_color([RED if d < 40 else GREEN for _, d in pts])
    beam.set_data([np.radians(pan)] * 2, [0, VIEW_CM])
    beam.set_color(RED if mode == 2 else GREEN)
    title.set_text(f"{MODES[mode]}   pan {pan:3d}  tilt {tilt:3d}  range {cm if cm else '---'} cm")


if len(sys.argv) > 2:                      # offline: draw the state while locked
    rows = [r for r in map(parse, sys.stdin) if r]
    last = max(i for i, r in enumerate(rows) if r[3] == 2)
    for row in rows[: last - 3]:
        update(*row)
    fig.savefig(sys.argv[2], dpi=120, facecolor="black")
else:
    import serial
    with serial.Serial(sys.argv[1], 115200, timeout=0.2) as port:
        plt.show(block=False)
        while plt.fignum_exists(fig.number):
            row = parse(port.readline().decode(errors="ignore"))
            if row:
                update(*row)
            plt.pause(0.001)
