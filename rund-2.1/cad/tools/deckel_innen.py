"""Deckel von innen (Modulhalter): python tools/deckel_innen.py -> docs/deckel_innen.png"""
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

m = trimesh.load(os.path.join(R.EXP, "deckel.stl"))
z = R.H.DEPTH
# Ausschnitt um die Modulhalter (mit CadQuery geschnitten)
import cadquery as cq  # noqa: E402
H = R.H
teil = H.deckel().intersect(H.zbox(-24, 24, 2, 31, z - 12, z + H.LID_T))
tmp = os.path.join(R.EXP, "_ausschnitt.stl")
cq.exporters.export(teil, tmp, tolerance=0.02, angularTolerance=0.1)
aus = trimesh.load(tmp)
os.remove(tmp)
bilder = [
    ("Deckel von innen", R.render({"deckel": m}, (0, 0, z - 220))),
    ("Modulhalter, schräg von unten (Stiftseite)", R.render({"deckel": aus}, (-30, -120, z - 110))),
    ("Modulhalter, fast frontal", R.render({"deckel": aus}, (25, -40, z - 150))),
]
fig, ax = plt.subplots(1, 3, figsize=(18, 6.4))
for a, (t, im) in zip(ax, bilder):
    a.imshow(im)
    a.set_title(t)
    a.axis("off")
fig.suptitle("Deckel: Schnapp-Halter für CAN-Modul (WCMCU-230) und DC/DC – Stiftseite offen, zeigt zur Kabelverschraubung")
fig.savefig(os.path.join(R.OUT, "deckel_innen.png"), dpi=110, bbox_inches="tight")
print("ok")
