"""Vorschau der flachen Halter-Variante: Seitenansicht (von oben) und Schrägansicht als SVG."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
import cadquery as cq
import halter

asm = halter.gehaeuse().union(halter.deckel())
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "docs")
opts = dict(width=700, height=500, marginLeft=20, marginTop=20, showAxes=False, strokeWidth=0.3,
            strokeColor=(40, 40, 40), hiddenColor=(180, 180, 180), showHidden=False)
cq.exporters.export(asm, os.path.join(out, "halter_flach_oben.svg"), opt=dict(opts, projectionDir=(0, 1, 0)))
cq.exporters.export(asm, os.path.join(out, "halter_flach_schraeg.svg"), opt=dict(opts, projectionDir=(-1, 0.6, -0.8)))
print("ok")
