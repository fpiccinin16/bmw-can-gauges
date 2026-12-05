"""Ansicht auf das USB-Fenster im Gehäuse: python tools/usb_fenster.py -> docs/usb_fenster.png"""
import math
import os
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import trimesh

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, ".."))
import render as R  # noqa: E402

H = R.H
a = math.radians(H.USB_ANGLE)
geh = trimesh.load(os.path.join(R.EXP, "gehaeuse.stl"))
dec = trimesh.load(os.path.join(R.EXP, "deckel.stl"))
cam1 = (230 * math.cos(a), 230 * math.sin(a), 15)
cam2 = (200 * math.cos(a) - 80, 200 * math.sin(a), 140)
bilder = [("Gehäuse mit Deckel, Blick aufs USB-Fenster", R.render({"gehaeuse": geh, "deckel": dec}, cam1)),
          ("schräg von hinten", R.render({"gehaeuse": geh, "deckel": dec}, cam2))]
fig, ax = plt.subplots(1, 2, figsize=(13, 6))
for x, (t, im) in zip(ax, bilder):
    x.imshow(im); x.set_title(t); x.axis("off")
fig.suptitle(f"USB-C-Fenster {H.USB_W:.0f} × {H.USB_Z1 - H.USB_Z0:.0f} mm bei {H.USB_ANGLE:.0f}° (von hinten gesehen unten links)")
fig.savefig(os.path.join(R.OUT, "usb_fenster.png"), dpi=110, bbox_inches="tight")
print("ok")
