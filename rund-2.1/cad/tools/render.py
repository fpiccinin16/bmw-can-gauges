"""Vorschaubilder des Halters (VTK, offscreen): python tools/render.py -> docs/halter_vorschau.png"""
import math
import os
import sys

import numpy as np
import trimesh
import vtk
from vtk.util.numpy_support import vtk_to_numpy
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, ".."))
import halter as H  # noqa: E402

EXP = os.path.join(HERE, "..", "export")
OUT = os.path.join(HERE, "..", "..", "docs")
COL = {"gehaeuse": "#3c3c3c", "deckel": "#6a6a6a", "gopro_adapter": "#d85a00", "lueftungsclip": "#e8963a",
       "board": "#14324d", "glas": "#0b0f14"}


def load(name):
    return trimesh.load(os.path.join(EXP, name + ".stl"))


def assembly(explode=0.0):
    parts = {n: load(n) for n in ("gehaeuse", "deckel", "gopro_adapter", "lueftungsclip")}
    pcb_t = H.PCB_Z - H.GLASS_Z - 2
    board = trimesh.creation.cylinder(radius=H.PCB_D / 2, height=pcb_t, sections=128)
    board.apply_translation((0, 0, H.GLASS_Z + 2 + pcb_t / 2))
    glas = trimesh.creation.cylinder(radius=H.BOARD_D / 2, height=2, sections=128)
    glas.apply_translation((0, 0, H.GLASS_Z + 1))
    parts["board"], parts["glas"] = board, glas
    parts["deckel"].apply_translation((0, 0, explode * 1.0))
    ad_z = H.DEPTH + H.LID_T
    parts["gopro_adapter"].apply_translation((0, H.MOUNT_Y, ad_z + explode * 1.6))
    hz = H.FINGER_L - H.FINGER_W / 2
    pivot = np.array((0, H.MOUNT_Y, ad_z + 4 + hz + explode * 1.6))
    yaw = math.radians(H.YAW)
    local = np.array((-hz * math.sin(yaw), 0.0, -hz * math.cos(yaw)))
    c = parts["lueftungsclip"]
    c.apply_translation(-local)
    c.apply_transform(trimesh.transformations.rotation_matrix(-yaw, (0, 1, 0)))
    c.apply_translation(pivot + np.array((0, 0, explode * 1.0)))
    for k in ("board", "glas"):
        parts[k].apply_translation((0, 0, -explode * 1.4))
    return parts


def to_vtk(m):
    pts = vtk.vtkPoints()
    for v in m.vertices:
        pts.InsertNextPoint(*v)
    polys = vtk.vtkCellArray()
    for f in m.faces:
        polys.InsertNextCell(3)
        for i in f:
            polys.InsertCellPoint(int(i))
    pd = vtk.vtkPolyData()
    pd.SetPoints(pts)
    pd.SetPolys(polys)
    nrm = vtk.vtkPolyDataNormals()
    nrm.SetInputData(pd)
    nrm.SetFeatureAngle(35)
    nrm.Update()
    return nrm.GetOutput()


def render(parts, cam_pos, up=(0, 1, 0), size=(700, 620)):
    r = vtk.vtkRenderer()
    r.SetBackground(1, 1, 1)
    for name, m in parts.items():
        mp = vtk.vtkPolyDataMapper()
        mp.SetInputData(to_vtk(m))
        a = vtk.vtkActor()
        a.SetMapper(mp)
        a.GetProperty().SetColor(*matplotlib.colors.to_rgb(COL[name]))
        a.GetProperty().SetSpecular(0.25)
        a.GetProperty().SetSpecularPower(20)
        r.AddActor(a)
    cam = r.GetActiveCamera()
    cam.SetFocalPoint(0, -5, 25)
    cam.SetPosition(*cam_pos)
    cam.SetViewUp(*up)
    r.ResetCamera()
    cam.Zoom(1.15)
    rw = vtk.vtkRenderWindow()
    rw.SetOffScreenRendering(1)
    rw.AddRenderer(r)
    rw.SetSize(*size)
    rw.SetMultiSamples(8)
    rw.Render()
    w = vtk.vtkWindowToImageFilter()
    w.SetInput(rw)
    w.Update()
    img = w.GetOutput()
    x, y, _ = img.GetDimensions()
    arr = vtk_to_numpy(img.GetPointData().GetScalars()).reshape(y, x, -1)[::-1]
    return arr


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    views = [
        ("Von vorne (Fahrersicht)", assembly(), (-140, 60, -260)),
        ("Seite", assembly(), (-330, 0, 25)),
        ("Von hinten", assembly(), (180, 90, 300)),
        ("Explosion", assembly(22), (-260, 120, 260)),
    ]
    fig, axs = plt.subplots(1, 4, figsize=(18, 5.2), dpi=110)
    for ax, (title, parts, pos) in zip(axs, views):
        ax.imshow(render(parts, pos))
        ax.set_title(title, fontsize=11)
        ax.axis("off")
    fig.suptitle(f"Halter Waveshare 2.1\" · linke Lüftungsdüse F20 · Gehäuse Ø {2 * H.R_OUT:.1f} × {H.DEPTH + H.LID_T:.0f} mm · Entwurf",
                 fontsize=12)
    plt.tight_layout()
    p = os.path.join(OUT, "halter_vorschau.png")
    fig.savefig(p)
    print(p)
