#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The book's plates (app/dsp/plates.h): a moment of each of the other pictures, as a small print in four colours.
plates.py RENDERER OUT.h [SHEET.png]. RENDERER WORLD NTH SKIP FRAMES EVERY gives frames of a world, 240 x 240 x 3 bytes, 25 a second."""
import os, subprocess, sys
import numpy as np
from PIL import Image

NAMES = "LIDS TRAILS SAND MAZE RAIN WOOD SUNKEN ALOFT TILES WATCH RUSH MANSION TUBE VOID LIFT SHORE".split()
WHEN = [(1, 3), (1, 3), (4, 2), (1, 3), (4, 0), (1, 2), (1, 1), (4, 3), (4, 0), (1, 3), (1, 0), (1, 0), (1, 1), (4, 1), (1, 1), (4, 3)]   # which shell, which of its moments
SIZE = 240 * 240 * 3

def frame(tool, w, nth, k):
    raw = subprocess.run([tool, str(w), str(nth), "14", "1400", "350"], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, env=dict(os.environ, SHADE="0", NEAR="0")).stdout
    a = np.frombuffer(raw[k * SIZE:(k + 1) * SIZE], np.uint8).reshape(240, 240, 3).astype(float)
    return a.reshape(80, 3, 80, 3, 3).mean((1, 3))

def printed(a):
    top = np.percentile(a.max(2), 99.0)
    a = np.clip(a / max(top, 60.0), 0, 1) ** (0.72 if a.mean() < 60 else 0.92) * 236
    p = a.reshape(-1, 3)
    w = np.array([1.0, 1.3, 0.8])
    c = [p[p.sum(1).argmin()]]                       # as many as there are, each the least like the ones there are
    for _ in range(3):
        d = np.min([(((p - q) * w) ** 2).sum(1) for q in c], 0)
        c.append(p[np.argsort(d)[int(len(d) * 0.985)]])
    c = np.array(c)
    for _ in range(12):
        k = np.argmin([(((p - q) * w) ** 2).sum(1) for q in c], 0)
        c = np.array([p[k == i].mean(0) if (k == i).any() else c[i] for i in range(4)])
    c = np.clip(c + (c - c.mean(0)) * 0.22, 6, 246)     # (a little further apart: what is between is dots of both)
    e = a.copy()
    out = np.zeros((80, 80), int)
    for y in range(80):
        for x in range(80):
            k = int(np.argmin((((c - e[y, x]) * w) ** 2).sum(1)))
            out[y, x] = k
            r = (e[y, x] - c[k]) * 0.80
            for dx, dy, f in ((1, 0, 7), (-1, 1, 3), (0, 1, 5), (1, 1, 1)):
                if 0 <= x + dx < 80 and y + dy < 80:
                    e[y + dy, x + dx] += r * f / 16
    return out, c

def main():
    tool, path = sys.argv[1:3]
    text = ["/* SPDX-License-Identifier: MPL-2.0 */", "/* The book's plates: a moment of each of the other pictures, 80 x 80, four colours. Made by app/tools/plates.py */",
            "static const struct { uint16_t ink[4]; uint8_t dot[1600]; } PLATE[%d] = {" % len(NAMES)]
    sheet = []
    for w, (nth, k) in enumerate(WHEN):
        q, c = printed(frame(tool, w, nth, k))
        ink = [int(r / 255 * 31 + .5) << 11 | int(g / 255 * 63 + .5) << 5 | int(b / 255 * 31 + .5) for r, g, b in c]
        flat = q.reshape(-1, 4)
        data = flat[:, 0] | flat[:, 1] << 2 | flat[:, 2] << 4 | flat[:, 3] << 6
        text.append("    {{%s}, {                                            /* %s */" % (", ".join("%du" % i for i in ink), NAMES[w]))
        text += ["        " + ", ".join("%d" % v for v in data[i:i + 40]) + "," for i in range(0, 1600, 40)]
        text.append("    }},")
        sheet.append(c[q].astype(np.uint8))
    open(path, "w").write("\n".join(text + ["};", ""]))
    if len(sys.argv) > 3:
        Image.fromarray(np.concatenate([np.concatenate(sheet[i:i + 8], 1) for i in (0, 8)], 0)).resize((1920, 480), 0).save(sys.argv[3])

main()
