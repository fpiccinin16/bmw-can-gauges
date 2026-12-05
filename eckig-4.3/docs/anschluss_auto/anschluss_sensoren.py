"""Farbiges Schema: welcher Sensor über welche Schaltung an welches ADS1115-Kabel kommt.

Gleiche Kabelfarben wie am Prototyp (A0 blau, A1 grün, A2 gelb, A3 orange). Inhalt aus
docs/stromlaufplan (Blatt 3 + 5) und src/sensors/sensor_config.h. Erzeugt anschluss_sensoren.png/.pdf.
"""
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch

HIER = os.path.dirname(os.path.abspath(__file__))
ZIEL = os.path.dirname(HIER)

F = {"blau": "#1f6fd1", "gruen": "#2e9e44", "gelb": "#f2c200", "orange": "#f28c28",
     "plus": "#d7263d", "masse": "#8b5a2b", "sig": "#222222"}

fig, ax = plt.subplots(figsize=(16.5, 11))
ax.set_xlim(0, 165)
ax.set_ylim(0, 110)
ax.axis("off")


def kasten(x, y, b, h, text="", farbe="#f4f4f4", rand="#333", ls="-", fs=10, fett=False, va="center"):
    ax.add_patch(FancyBboxPatch((x, y), b, h, boxstyle="round,pad=0.4", fc=farbe, ec=rand, lw=1.4, ls=ls))
    if text:
        ty = y + h / 2 if va == "center" else y + h - 1.0
        ax.text(x + b / 2, ty, text, ha="center", va=va, fontsize=fs, weight="bold" if fett else "normal")


def kabel(pkte, farbe, lw=3.0):
    xs, ys = zip(*pkte)
    ax.plot(xs, ys, color="#222", lw=lw + 1.5, solid_capstyle="round", zorder=2)
    ax.plot(xs, ys, color=farbe, lw=lw, solid_capstyle="round", zorder=3)


def netz(x, y, name, farbe):
    """Kurzer Stich mit Netzname (statt langer Leitung)."""
    ax.plot([x, x + 3], [y, y], color=farbe, lw=2.5, zorder=3)
    ax.text(x + 3.5, y, name, fontsize=8.5, va="center", color=farbe, weight="bold")


ax.text(82, 106, "E90 – Welcher Sensor an welches Kabel (ADS1115)", ha="center", fontsize=17, weight="bold")
ax.text(82, 102.3, "3 × Bosch PST-F 1 (0261.544.01F) · immer über die Sensorplatine A2, nie direkt an A0–A3",
        ha="center", fontsize=10.5, color="#c0392b", weight="bold")

# ---------------- Sensoren ----------------
ax.text(17, 96.5, "SENSOREN", ha="center", fontsize=13, weight="bold", color="#444")
PX = 30  # rechte Kante Sensorkästen
sensoren = [
    ("B1 Motoröl", "Ölfilterhaus, Adapter M10×1", 76, 16,
     [(2, "Druck", "sig", "P_OIL"), (3, "+5 V", "plus", None), (4, "Masse", "masse", None), (5, "Temp.", None, "frei (Öltemp. kommt über CAN)")]),
    ("B2 Differential-Kühlkreis", "T-Stück nach der Pumpe", 50, 16,
     [(2, "Druck", "sig", "P_DIFF"), (3, "+5 V", "plus", None), (4, "Masse", "masse", None), (5, "Temp.", "sig", "T_DIFF")]),
    ("B3 Getriebeöl", "Ablass-/Kontrollschraube, M10×1", 25, 15.5,
     [(2, "Druck", None, "frei"), (3, "+5 V", None, "frei"), (4, "Masse", "masse", None), (5, "Temp.", "sig", "T_GBX")]),
]
pin_y = {}
for titel, ort, y0, h, pins in sensoren:
    kasten(3, y0, PX - 3, h, farbe="#ffffff")
    ax.text(3.5, y0 + h - 1.2, titel, fontsize=10, weight="bold", va="top")
    ax.text(3.5, y0 + h - 4.0, ort, fontsize=7.8, va="top", color="#555")
    for i, (nr, name, art, sig) in enumerate(pins):
        y = y0 + h - 7.0 - i * 2.6
        aktiv = art is not None
        ax.text(PX - 0.8, y, f"Pin {nr}  {name}", fontsize=8.5, ha="right", va="center",
                color="#111" if aktiv else "#aaa")
        if art == "plus":
            netz(PX + 0.4, y, "+5V_S", F["plus"])
        elif art == "masse":
            netz(PX + 0.4, y, "GND_S", F["masse"])
        elif art == "sig":
            pin_y[sig] = y
        elif sig:
            ax.text(PX + 1, y, sig, fontsize=7.5, va="center", color="#aaa", style="italic")

# ---------------- Sensorplatine ----------------
BX0, BX1 = 60, 112
kasten(BX0, 27, BX1 - BX0, 67, farbe="#fbfbfb", rand="#555")
ax.text((BX0 + BX1) / 2, 92, "Sensorplatine A2", ha="center", fontsize=12, weight="bold", va="top")
ax.text((BX0 + BX1) / 2, 88.6, "(Stromlaufplan Blatt 3)", ha="center", fontsize=8.5, color="#555", va="top")

zeilen = {  # Signal: (y, Eingang, Text, Farbe ADS-Kabel, ADS-Pin)
    "P_OIL": (80, "A0", "Druck-Eingang\n10 kΩ längs · 20 kΩ nach GND\n1 kΩ + 100 nF   (4,5 V → 3,0 V)", "blau"),
    "T_DIFF": (68, "A1", "NTC-Eingang\nPull-up 1 kΩ an 3,3 V (VOUT)\n1 kΩ + 100 nF", "gruen"),
    "P_DIFF": (56, "A2", "Druck-Eingang\n10 kΩ längs · 20 kΩ nach GND\n1 kΩ + 100 nF   (4,5 V → 3,0 V)", "gelb"),
    "T_GBX": (44, "A3", "NTC-Eingang\nPull-up 1 kΩ an 3,3 V (VOUT)\n1 kΩ + 100 nF", "orange"),
}
x2 = {"P_OIL": "X2-3", "P_DIFF": "X2-4", "T_DIFF": "X2-5", "T_GBX": "X2-6"}
spalte = {"P_OIL": 42, "T_DIFF": 49, "P_DIFF": 46, "T_GBX": 52}
for sig, (y, ain, txt, farbe) in zeilen.items():
    kasten(BX0 + 5, y - 4, 38, 8, txt, farbe="#eef5ee", rand="#4a7f4a", fs=7.8)
    # Signal vom Sensor
    xs = spalte[sig]
    kabel([(PX + 0.4, pin_y[sig]), (xs, pin_y[sig]), (xs, y), (BX0 + 4.6, y)], F["sig"], lw=1.8)
    ax.text(54, y + 0.6, f"{x2[sig]} {sig}", fontsize=8, ha="center", va="bottom",
            bbox=dict(fc="white", ec="none", pad=0.4), zorder=5)
    # zum ADS
    kabel([(BX0 + 43.4, y), (136, y)], F[farbe], lw=3.2)

# Versorgung auf der Platine
ax.text(BX0 + 2, 33.2, "+5V_S  = DC/DC U2 OUT (5 V)  → Sensoren B1, B2\n"
        "GND_S  = Sammelmasse der Platine = ADS-GND\n"
        "3,3 V   = Board-Klemme 3 VOUT (für die Pull-ups)",
        fontsize=8.3, va="center", linespacing=1.5)

# ---------------- ADS1115 ----------------
AX = 136
kasten(AX, 31, 20, 57, "ADS1115\nHW-198", farbe="#d6e8fb", va="top", fett=True)
namen = {"blau": "blau", "gruen": "grün", "gelb": "gelb", "orange": "orange"}
for sig, (y, ain, _, farbe) in zeilen.items():
    ax.plot(AX, y, "o", color="#b8860b", ms=6, zorder=6)
    ax.text(AX + 1.2, y, ain, fontsize=10, va="center", weight="bold")
    ax.text(124, y + 0.9, namen[farbe], fontsize=8.5, ha="center", va="bottom")
ax.text(AX + 10, 35, "VDD · GND · SDA · SCL\n· ADDR wie im\nAnschlussschema", ha="center", fontsize=7.8, color="#444")

# ---------------- Tabelle unten ----------------
tab = (
    "ZUORDNUNG\n"
    "A0  blau     ←  B1 Motoröl, Pin 2 Druck      (Öldruck 0–10 bar)\n"
    "A1  grün     ←  B2 Differential, Pin 5 Temp.  (Diff-Öltemperatur)\n"
    "A2  gelb     ←  B2 Differential, Pin 2 Druck  (Druck Diff-Kühlkreis)\n"
    "A3  orange  ←  B3 Getriebeöl, Pin 5 Temp.    (Getriebeöltemperatur)"
)
ax.text(3, 20, tab, fontsize=9.5, va="top", family="DejaVu Sans Mono", linespacing=1.55,
        bbox=dict(fc="#eef4fb", ec="#1f6fd1", boxstyle="round,pad=0.8"))
warn = (
    "WICHTIG\n"
    "• Nie einen Sensor direkt an A0–A3: der Druckausgang geht bis 4,5 V,\n"
    "   der ADS1115 an 3,3 V verträgt höchstens ~3,6 V → Modul kaputt.\n"
    "   Der NTC liefert ohne Pull-up gar keinen Messwert.\n"
    "• Sensormassen (Pin 4) nur auf GND_S, nie an Karosserie oder Motor.\n"
    "• Schirme der Sensorkabel nur auf der Platine auflegen (X2-8).\n"
    "• Pinbelegung gilt für PST-F 1 mit Trapezstecker (0261.544.01F);\n"
    "   Pin-Nummern am Gegenstecker F02U.B00.751-01 ablesen.\n"
    "• Unbenutzte Eingänge bis dahin auf GND lassen."
)
ax.text(84, 20, warn, fontsize=9, va="top", linespacing=1.45,
        bbox=dict(fc="#fff1f0", ec="#c0392b", boxstyle="round,pad=0.8"))

for ext in ("png", "pdf"):
    fig.savefig(os.path.join(ZIEL, f"anschluss_sensoren.{ext}"), dpi=170, bbox_inches="tight")
print("ok")
