"""Makes the old photograph on the wall of the Comet out of a picture of the game:
blender -b -P Art/unreal/crew_photo.py -- <picture> <left> <top> <width> <height>"""
import os
import sys
import bpy
import numpy as np
A = sys.argv[sys.argv.index("--") + 1:]; p = bpy.data.images.load(os.path.abspath(A[0])); p.colorspace_settings.name = "Non-Color"; x, y, w, h = map(int, A[1:5]); W, H = 1024, 744
a = np.empty(len(p.pixels), np.float32); p.pixels.foreach_get(a); a = a.reshape(p.size[1], p.size[0], -1)[::-1, :, :3][y:y + h, x:x + w] @ np.array((.45, .40, .15), np.float32)  # film of the time saw red lighter
v, u = np.mgrid[0:H, 0:W]; fy, fx = (v + .5) / H * h - .5, (u + .5) / W * w - .5; j, i = np.clip(fy.astype(int), 0, h - 2), np.clip(fx.astype(int), 0, w - 2); q, r = np.clip(fy - j, 0, 1), np.clip(fx - i, 0, 1)
g = (a[j, i] * (1 - r) + a[j, i + 1] * r) * (1 - q) + (a[j + 1, i] * (1 - r) + a[j + 1, i + 1] * r) * q
for ax in (0, 1): g = .25 * np.roll(g, 1, ax) + .5 * g + .25 * np.roll(g, -1, ax)      # a soft old lens
lo, hi = np.percentile(g, (1, 99)); g = .06 + .86 * np.clip((g - lo) / (hi - lo), 0, 1) ** .85
d = np.hypot((u / W - .5) * 1.15, v / H - .5); g *= 1 - .55 * np.clip(d - .32, 0, 1) ** 1.3      # darker towards the corners
g += np.random.default_rng(52).normal(0, .018, g.shape); g = np.clip(g, 0, 1); c = np.stack([g ** e * k for e, k in ((.92, .98), (1.0, .88), (1.16, .70))] + [np.ones_like(g)], -1)[::-1]
o = bpy.data.images.new("crew", W, H); o.colorspace_settings.name = "Non-Color"; o.pixels.foreach_set(c.astype(np.float32).ravel()); o.filepath_raw = os.path.join(os.path.dirname(os.path.abspath(__file__)), "town", "T_Crew.png"); o.file_format = "PNG"; o.save(); print("CREW PHOTO OK")
