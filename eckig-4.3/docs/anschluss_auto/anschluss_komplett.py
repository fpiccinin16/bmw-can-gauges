"""Gesamtschema E90: Stromversorgung, CAN, Sensorplatine, ADS1115 und Sensoren auf einem Blatt.

Kabelfarben wie am Prototyp (Fotos 27.11.). Inhalt aus docs/stromlaufplan (Blatt 2, 3, 5) und
src/sensors/sensor_config.h. Erzeugt anschluss_komplett.png/.pdf in docs/.
"""
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, Rectangle

HIER = os.path.dirname(os.path.abspath(__file__))
ZIEL = os.path.dirname(HIER)

F = {
    "rot": "#d7263d", "braun": "#8b5a2b", "schwarz": "#111111", "dunkelbraun": "#4b2a17",
    "orange": "#f28c28", "rot2": "#e03131", "violett": "#8e44ad", "grau": "#9a9a9a",
    "gelb": "#f2c200", "blau": "#1f6fd1", "gruen": "#2e9e44", "sig": "#222222",
}

fig, ax = plt.subplots(figsize=(20, 16.5))
ax.set_xlim(0, 200)
ax.set_ylim(0, 166)
ax.axis("off")


def kasten(x, y, b, h, text="", farbe="#f4f4f4", rand="#333", ls="-", fs=10, fett=False, va="center"):
    ax.add_patch(FancyBboxPatch((x, y), b, h, boxstyle="round,pad=0.4", fc=farbe, ec=rand, lw=1.4, ls=ls))
    if text:
        ty = y + h / 2 if va == "center" else y + h - 1.0
        ax.text(x + b / 2, ty, text, ha="center", va=va, fontsize=fs, weight="bold" if fett else "normal")


def kabel(pkte, farbe, name=None, at=None, lw=3.5):
    xs, ys = zip(*pkte)
    ax.plot(xs, ys, color="#222", lw=lw + 1.5, solid_capstyle="round", zorder=2)
    ax.plot(xs, ys, color=farbe, lw=lw, solid_capstyle="round", zorder=3)
    if name and at:
        ax.text(at[0], at[1] + 0.8, name, fontsize=8.5, ha="center", va="bottom", color="#222",
                bbox=dict(fc="white", ec="none", pad=0.5), zorder=4)


def netz(x, y, name, farbe):
    ax.plot([x, x + 3], [y, y], color=farbe, lw=2.5, zorder=3)
    ax.text(x + 3.5, y, name, fontsize=8.5, va="center", color=farbe, weight="bold")


def punkt(x, y):
    ax.plot(x, y, "o", color="#222", ms=5, zorder=7)


ax.text(100, 163, "E90 330i – Gesamtschema: Versorgung, CAN und Sensoren",
        ha="center", fontsize=19, weight="bold")
ax.text(100, 159.5, "Waveshare ESP32-S3-Touch-LCD-4.3B · Kabelfarben wie am Prototyp · nur mitlesen (Listen-only) · Stand 27.11.2026",
        ha="center", fontsize=10.5, color="#555")

# ======================= Board-Klemmleiste (rechts) =======================
TX0, TX1 = 150, 165
ty = {i: 128 - 4.5 * (i - 1) for i in range(1, 17)}
NAMEN = ["VIN", "GND", "VOUT 3,3 V", "GND", "SDA", "SCL", "L (CAN)", "H (CAN)", "B", "A", "DO0", "DO1",
         "DI COM", "GND", "DI0", "DI1"]
BENUTZT = {1, 2, 3, 4, 5, 6, 7, 8, 14}
ax.add_patch(Rectangle((TX0, ty[16] - 3), TX1 - TX0, ty[1] - ty[16] + 6, fc="#7ccf6b", ec="#2f6b28", lw=1.6, zorder=1))
ax.text((TX0 + TX1) / 2, ty[1] + 4.5, "Board-Klemmleiste", ha="center", fontsize=11, weight="bold")
for i, n in enumerate(NAMEN, start=1):
    y = ty[i]
    on = i in BENUTZT
    ax.add_patch(Rectangle((TX0 + 0.6, y - 1.8), TX1 - TX0 - 1.2, 3.6,
                           fc="white" if on else "#d9eed4", ec="#2f6b28", lw=0.8, zorder=2))
    ax.text(TX0 + 2, y, f"{i}", fontsize=8.5, va="center", weight="bold", zorder=3)
    ax.text(TX0 + 4.6, y, n, fontsize=8.5, va="center", zorder=3, color="#111" if on else "#888")
ax.text((TX0 + TX1) / 2, ty[16] - 5.5, "9–13, 15, 16 frei\nDIP «120R» AUS ✓\nBattery Switch OFF ✓",
        ha="center", va="top", fontsize=8.5, color="#333")

# ======================= Auto (links oben) =======================
kasten(3, 146, 27, 11, "PT-CAN-Abgriff, Fahrerfussraum\n(Adern laut ISTA-Schaltplan)\nH 2,5–3,5 V · L 1,5–2,5 V",
       farbe="#f1e9f7", fs=8.5)
kasten(3, 135, 27, 9, "Sicherungskasten\nKlemme 15 · Add-a-Fuse 2 A", farbe="#fff4e0", fs=9)
kasten(3, 122, 27, 8, "Karosserie-Massepunkt", farbe="#efe7df", fs=9)
Y_H, Y_L, Y_12, Y_M = 154, 150, 140, 126

# CAN oben herum, von rechts an die Klemmen 7/8 (ohne Kreuzung)
kabel([(30.4, Y_H), (174, Y_H), (174, ty[8]), (TX1, ty[8])], F["grau"], "grau · CAN-H", at=(100, Y_H))
kabel([(30.4, Y_L), (170, Y_L), (170, ty[7]), (TX1, ty[7])], F["violett"], "violett · CAN-L", at=(100, Y_L))
ax.text(176, 125, "verdrillt,\nso kurz\nwie möglich", fontsize=8, style="italic", va="center")

# ======================= Sensorplatine =======================
BX0, BX1 = 58, 138
kasten(BX0, 55, BX1 - BX0, 92, farbe="#fbfbfb", rand="#555")
ax.text(BX0 + 1.5, 145.5, "Sensorplatine A2  (Stromlaufplan Blatt 2 + 3)", fontsize=11, weight="bold", va="top")

# +12 V mit D1
kabel([(30.4, Y_12), (64, Y_12)], F["rot"])
ax.add_patch(Rectangle((64, Y_12 - 1.4), 6, 2.8, fc="white", ec="#222", lw=1.4, zorder=5))
ax.plot([68.6, 68.6], [Y_12 - 1.4, Y_12 + 1.4], color="#222", lw=3, zorder=6)
ax.text(67, Y_12 - 2.2, "D1 SB240\nRing → Board", ha="center", va="top", fontsize=7.8)
kabel([(70, Y_12), (145, Y_12), (145, ty[1]), (TX0, ty[1])], F["rot"], "rot · +12 V geschützt", at=(128, Y_12))
# Masse-Schiene
kabel([(30.4, Y_M), (142, Y_M), (142, ty[2]), (TX0, ty[2])], F["braun"], "braun · Masse = GND_S", at=(128, Y_M))
# D2, C1
for x, txt in ((76, "D2\nP6KE18A\nRing an +"), (85, "C1\n470 µF 35 V\n+ an +12 V")):
    ax.plot([x, x], [Y_12, Y_M], color="#222", lw=1.6, zorder=2)
    punkt(x, Y_12)
    punkt(x, Y_M)
    ax.add_patch(Rectangle((x - 1.2, 130.7), 2.4, 4.6, fc="white", ec="#222", lw=1.4, zorder=5))
    ax.text(x + 1.8, 133, txt, fontsize=7.3, va="center")
# DC/DC U2
ax.plot([100, 100], [Y_12, 135.5], color="#222", lw=1.6, zorder=2)
punkt(100, Y_12)
ax.plot([100, 100], [129, Y_M], color="#222", lw=1.6, zorder=2)
punkt(100, Y_M)
kasten(96, 129.5, 12, 6, "U2 DC/DC 5 V\nIN · GND · OUT", farbe="#fff", fs=7.5)
ax.plot([108.4, 112], [132.5, 132.5], color=F["rot"], lw=2.5, zorder=3)
ax.text(112.5, 132.5, "+5V_S\n→ Sensoren B1, B2 Pin 3", fontsize=8, va="center", color=F["rot"], weight="bold")

# Kanäle A0–A3
ZEILEN = [  # Signal, y, ADS-Eingang, Text, Kabelfarbe
    ("P_OIL", 107, "A0", "Druck-Eingang\n10 kΩ längs · 20 kΩ nach GND\n1 kΩ + 100 nF  (4,5 V → 3,0 V)", "blau"),
    ("T_DIFF", 95, "A1", "NTC-Eingang\nPull-up 1 kΩ an 3,3 V (VOUT)\n1 kΩ + 100 nF", "gruen"),
    ("P_DIFF", 83, "A2", "Druck-Eingang\n10 kΩ längs · 20 kΩ nach GND\n1 kΩ + 100 nF  (4,5 V → 3,0 V)", "gelb"),
    ("T_GBX", 71, "A3", "NTC-Eingang\nPull-up 1 kΩ an 3,3 V (VOUT)\n1 kΩ + 100 nF", "orange"),
]
X2 = {"P_OIL": "X2-3", "P_DIFF": "X2-4", "T_DIFF": "X2-5", "T_GBX": "X2-6"}

# ADS1115 auf der Sensorplatine
AX0, AX1 = 118, 134
kasten(AX0, 60, AX1 - AX0, 61, farbe="#d6e8fb")
ax.text((AX0 + AX1) / 2, 89, "ADS1115\nHW-198\n0x48", ha="center", fontsize=9.5, weight="bold", va="center")
for sig, y, ain, txt, farbe in ZEILEN:
    kasten(BX0 + 7, y - 4, 34, 8, txt, farbe="#eef5ee", rand="#4a7f4a", fs=7.6)
    kabel([(BX0 + 41.4, y), (AX0, y)], F[farbe], lw=3)
    ax.text(110, y + 0.8, {"blau": "blau", "gruen": "grün", "gelb": "gelb", "orange": "orange"}[farbe],
            fontsize=8, ha="center", va="bottom")
    ax.plot(AX0, y, "o", color="#b8860b", ms=6, zorder=6)
    ax.text(AX0 + 1.2, y, ain, fontsize=9.5, va="center", weight="bold")
# ADS rechts -> Klemmen
rechts = [("VDD", 3, "schwarz", "schwarz"), ("GND", 4, "dunkelbraun", "dunkelbraun"),
          ("SDA", 5, "orange", "orange"), ("SCL", 6, "rot2", "rot"), ("ADDR", 14, "gelb", "gelb")]
for pin, k, farbe, name in rechts:
    y = ty[k]
    ax.plot(AX1, y, "o", color="#b8860b", ms=6, zorder=6)
    ax.text(AX1 - 1.2, y, pin, fontsize=8.5, va="center", ha="right")
    kabel([(AX1, y), (TX0, y)], F[farbe], lw=2.8)
    ax.text(142, y + 0.7, name, fontsize=7.8, ha="center", va="bottom",
            bbox=dict(fc="white", ec="none", pad=0.3), zorder=4)

# ======================= Sensoren (links unten) =======================
ax.text(16.5, 118, "SENSOREN  (3 × Bosch PST-F 1)", ha="center", fontsize=11, weight="bold", color="#444")
PX = 30
SENSOREN = [
    ("B1 Motoröl", "Ölfilterhaus, Adapter M10×1", 98, 16,
     [(2, "Druck", "sig", "P_OIL"), (3, "+5 V", "plus", None), (4, "Masse", "masse", None),
      (5, "Temp.", None, "frei (Öltemp. über CAN)")]),
    ("B2 Diff.-Kühlkreis", "T-Stück nach der Pumpe", 74, 16,
     [(2, "Druck", "sig", "P_DIFF"), (3, "+5 V", "plus", None), (4, "Masse", "masse", None), (5, "Temp.", "sig", "T_DIFF")]),
    ("B3 Getriebeöl", "Ablass-/Kontrollschraube, M10×1", 50, 16,
     [(2, "Druck", None, "frei"), (3, "+5 V", None, "frei"), (4, "Masse", "masse", None), (5, "Temp.", "sig", "T_GBX")]),
]
pin_y = {}
for titel, ort, y0, h, pins in SENSOREN:
    kasten(3, y0, PX - 3, h, farbe="#ffffff")
    ax.text(3.5, y0 + h - 1.0, titel, fontsize=9.5, weight="bold", va="top")
    ax.text(3.5, y0 + h - 3.8, ort, fontsize=7.5, va="top", color="#555")
    for i, (nr, name, art, sig) in enumerate(pins):
        y = y0 + h - 7.0 - i * 2.6
        aktiv = art is not None
        ax.text(PX - 0.8, y, f"Pin {nr}  {name}", fontsize=8.3, ha="right", va="center",
                color="#111" if aktiv else "#aaa")
        if art == "plus":
            netz(PX + 0.4, y, "+5V_S", F["rot"])
        elif art == "masse":
            netz(PX + 0.4, y, "GND_S", F["braun"])
        elif art == "sig":
            pin_y[sig] = y
        elif sig:
            ax.text(PX + 1, y, sig, fontsize=7.3, va="center", color="#aaa", style="italic")

spalte = {"P_OIL": 42, "P_DIFF": 46, "T_DIFF": 49, "T_GBX": 52}
for sig, y, ain, txt, farbe in ZEILEN:
    xs = spalte[sig]
    kabel([(PX + 0.4, pin_y[sig]), (xs, pin_y[sig]), (xs, y), (BX0 + 6.6, y)], F["sig"], lw=1.8)
    ax.text(BX0 + 0.2, y + 0.6, f"{X2[sig]}\n{sig}", fontsize=7.3, ha="right", va="bottom",
            bbox=dict(fc="white", ec="none", pad=0.3), zorder=5)

# ======================= Hinweise unten =======================
tab = (
    "ZUORDNUNG SENSOREN\n"
    "A0 blau    ← B1 Motoröl  Pin 2 (Öldruck)\n"
    "A1 grün    ← B2 Diff.    Pin 5 (Diff-Öltemp.)\n"
    "A2 gelb    ← B2 Diff.    Pin 2 (Diff-Kreis-Druck)\n"
    "A3 orange  ← B3 Getriebe Pin 5 (Getriebeöltemp.)\n"
    "Pin 3 +5 V an +5V_S · Pin 4 Masse an GND_S"
)
ax.text(3, 42, tab, fontsize=8.8, va="top", family="DejaVu Sans Mono", linespacing=1.55,
        bbox=dict(fc="#eef4fb", ec="#1f6fd1", boxstyle="round,pad=0.8"))
warn = (
    "WICHTIG\n"
    "• Sensoren nie direkt an A0–A3: Druckausgang bis 4,5 V,\n"
    "   ADS1115 an 3,3 V verträgt höchstens ~3,6 V.\n"
    "• Sensormassen nur auf GND_S, nie an Karosserie/Motor.\n"
    "• Schirme der Sensorkabel nur auf der Platine (X2-8).\n"
    "• Ohne Sensoren: A0–A3 vorläufig auf GND.\n"
    "• PST-F 1 mit Trapezstecker (0261.544.01F):\n"
    "   Pin-Nr. am Gegenstecker F02U.B00.751-01 ablesen.\n"
    "• Gelb ummantelte Leitungen (Airbag) nicht anfassen."
)
ax.text(70, 42, warn, fontsize=8.8, va="top", linespacing=1.45,
        bbox=dict(fc="#fff1f0", ec="#c0392b", boxstyle="round,pad=0.8"))
ablauf = (
    "EINBAU – REIHENFOLGE\n"
    "1. Zündung aus, ISTA-Fehlerspeicher sichern\n"
    "2. Masse anklemmen\n"
    "3. CAN-Adern messen (Zündung an), dann\n"
    "    grau → Klemme 8 H, violett → Klemme 7 L\n"
    "4. Sicherung 2 A zuletzt stecken\n"
    "5. Zündung an → «Bus-Diagnose»: CAN aktiv\n"
    "6. ISTA-Fehlerspeicher prüfen: nichts Neues\n"
    "Im Auto: Litze 0,5 mm² mit Aderendhülsen"
)
ax.text(137, 42, ablauf, fontsize=8.8, va="top", linespacing=1.45,
        bbox=dict(fc="#fffbe6", ec="#d4b106", boxstyle="round,pad=0.8"))

for ext in ("png", "pdf"):
    fig.savefig(os.path.join(ZIEL, f"anschluss_komplett.{ext}"), dpi=150, bbox_inches="tight")
print("ok")
