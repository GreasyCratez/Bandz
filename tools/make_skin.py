#!/usr/bin/env python3
"""Bandz skin: only the page's SPEC; the Lab set's shared kit (tools/lab_*.py) paints, bakes and writes everything.

    XY pad:                  |  Center       Spread       LFO Rate     Wander
    Center across,           |  Width        Reso         LFO Depth    Glide
    Width up and down        |  Slope        Drive        LFO Shape    Mix
                             |  Mode         Smooth       Flip         Level

Usage:  make_skin.py <build/params.json> <out skins dir> [--preview <dir>]
"""
from PIL import ImageDraw

import lab_skin


def pad_art(im, colours):
    """Spectrum rows: the lit blocks are what gets through. Narrow at the bottom of the pad, wide at the top."""
    d = ImageDraw.Draw(im, "RGBA")
    w, h = im.size
    rows, bars = 7, 17
    x0, step = 96, (w - 96 - 30) / 17
    for r in range(rows):
        t = 1 - r / (rows - 1)                              # 1 = the top row, the widest band
        y = 100 + r * (h - 260) / (rows - 1)
        col = lab_skin.grad(colours, 1 - t)
        half = 0.4 + 7.4 * t
        for b in range(bars):
            away = abs(b - bars // 2) - half
            up = 1.0 if away <= 0 else max(0.0, 1 - away / 1.6)
            tall = 5 + 34 * up
            x = x0 + b * step
            d.rounded_rectangle([x, y - tall, x + step - 7, y + tall], 6, fill=col + (int(60 + 150 * up),))


def icon(d, colours):
    """a lit band of bars; what lies outside it is cut down to dots"""
    a, b, c = colours
    for k, (col, half) in enumerate(((c, 20), (c, 20), (a, 105), (b, 150), (a, 105), (c, 20), (c, 20))):
        x = 240 + (k - 3) * 56
        d.rounded_rectangle([x - 20, 210 - half, x + 20, 210 + half], 20, fill=col)


SPEC = {
    "name": "Bandz",
    "type": "Filter",
    "colours": [(104, 152, 226), (236, 180, 70), (236, 140, 172)],
    "tagline": "steep band filter",
    "columns": [["Center", "Width", "Slope", "Mode"],
                ["Spread", "Reso", "Drive", "Smooth"],
                ["LFO Rate", "LFO Depth", "LFO Shape", "Flip"]],
    "bipolar": {"Spread"},
    "tabs": ["Band", "Shape", "LFO"],
    "pad_title": "Center / Width",
    "pad": {"x": "Center", "y": "Width", "x_label": "Center", "y_label": "Width"},
    "pad_art": pad_art,
    "icon": icon,
}

if __name__ == "__main__":
    lab_skin.run(SPEC)
