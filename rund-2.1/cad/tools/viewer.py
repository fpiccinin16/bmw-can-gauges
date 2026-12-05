"""Erzeugt docs/halter_3d.html: interaktive 3D-Ansicht (three.js), Teile eingebettet. python tools/viewer.py"""
import base64
import json
import math
import os
import sys

import numpy as np
import cadquery as cq

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, ".."))
import halter as H  # noqa: E402

OUT = os.path.join(HERE, "..", "..", "docs", "halter_3d.html")


def mesh(wp, tol=0.08, ang=0.25):
    verts, tris = [], []
    for solid in wp.solids().vals():
        v, t = solid.tessellate(tol, ang)
        off = len(verts)
        verts += [(p.x, p.y, p.z) for p in v]
        tris += [(a + off, b + off, c + off) for a, b, c in t]
    return np.array(verts, np.float32), np.array(tris, np.uint32)


def rot_y(v, deg, about):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    p = v - about
    return np.c_[c * p[:, 0] + s * p[:, 2], p[:, 1], -s * p[:, 0] + c * p[:, 2]] + about


def b64(a):
    return base64.b64encode(np.ascontiguousarray(a).tobytes()).decode()


parts = []


def add(name, label, color, wp, explode, pivot_group=False, opacity=1.0, transform=None):
    v, t = mesh(wp)
    if transform is not None:
        v = transform(v).astype(np.float32)
    parts.append(dict(name=name, label=label, color=color, pos=b64(v), idx=b64(t), ex=list(explode),
                      tilt=pivot_group, opacity=opacity))
    print(f"{name}: {len(v)} Punkte, {len(t)} Dreiecke")


ad_z = H.DEPTH + H.LID_T
hz = H.FINGER_L - H.FINGER_W / 2
pivot = np.array((0.0, H.MOUNT_Y, ad_z + 4 + hz), np.float32)
yaw = H.YAW

glass = H.zcyl(H.BOARD_D / 2, H.GLASS_Z, H.GLASS_Z + 2)
active = H.zcyl(H.ACTIVE_D / 2, H.GLASS_Z - 0.05, H.GLASS_Z + 0.2)
pcb = H.zcyl(H.PCB_D / 2, H.GLASS_Z + 2, H.PCB_Z)
for x, y in H.BOARD_HOLES:
    pcb = pcb.cut(H.zcyl(1.0, H.GLASS_Z + 2, H.PCB_Z, x, y))
plug = H.radial_box(139, 12, 27, H.R_IN + 4.0, H.PCB_Z, H.PCB_Z + 5)

add("gehaeuse", "Gehäuse", "#3a3a3a", H.gehaeuse(), (0, 0, 0), True)
add("glas", "Glas", "#0b0f14", glass, (0, 0, -40), True)
add("anzeige", "Anzeige (aktiv)", "#d85a00", active, (0, 0, -40), True)
add("platine", "Platine", "#1f4f8a", pcb, (0, 0, -40), True)
add("stecker", "12-pol. Stecker", "#e8e2c8", plug, (0, 0, -40), True)
add("deckel", "Deckel", "#6a6a6a", H.deckel(), (0, 0, 25), True)
add("adapter", "GoPro-Adapter", "#d85a00", H.gopro_adapter().translate((0, H.MOUNT_Y, ad_z)), (0, 0, 40), True)
# Clip: Gelenkachse auf den Drehpunkt legen, YAW zurückdrehen (Clip steht dann schräg zum Display)
local = np.array((-hz * math.sin(math.radians(yaw)), 0.0, -hz * math.cos(math.radians(yaw))), np.float32)
add("clip", "Lüftungsclip", "#e8963a", H.lueftungsclip(), (0, 0, 60), False,
    transform=lambda v: rot_y(v - local, -yaw, np.zeros(3, np.float32)) + pivot)

meta = dict(pivot=pivot.tolist(), title=f"Halter Waveshare 2.1\" · Ø {2 * H.R_OUT:.1f} × {H.DEPTH + H.LID_T:.0f} mm")
html = open(os.path.join(HERE, "viewer_template.html"), encoding="utf-8").read()
html = html.replace("/*DATA*/", "const PARTS = " + json.dumps(parts) + ";\nconst META = " + json.dumps(meta) + ";")
with open(OUT, "w", encoding="utf-8") as f:
    f.write(html)
print(OUT, round(os.path.getsize(OUT) / 1e6, 2), "MB")
