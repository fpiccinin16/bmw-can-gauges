"""Farbiges Anschlussschema E90: was im Auto an das Waveshare 4.3B kommt.

Farben = Kabelfarben am Prototyp (Fotos vom 27.11.). Erzeugt anschluss_auto.png/.pdf in docs/.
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
    "gelb": "#f2c200", "blau": "#1f6fd1", "gruen": "#2e9e44",
}

fig, ax = plt.subplots(figsize=(16.5, 11))
ax.set_xlim(0, 165)
ax.set_ylim(0, 110)
ax.axis("off")


def kasten(x, y, b, h, text, farbe="#f4f4f4", rand="#333", ls="-", fs=10, fett=False, va="center"):
    ax.add_patch(FancyBboxPatch((x, y), b, h, boxstyle="round,pad=0.4", fc=farbe, ec=rand, lw=1.4, ls=ls))
    ty = y + h / 2 if va == "center" else y + h - 1.2
    ax.text(x + b / 2, ty, text, ha="center", va=va, fontsize=fs, weight="bold" if fett else "normal")


def kabel(pkte, farbe, name=None, at=None, lw=4.0):
    xs, ys = zip(*pkte)
    ax.plot(xs, ys, color="#222", lw=lw + 1.6, solid_capstyle="round", zorder=2)
    ax.plot(xs, ys, color=farbe, lw=lw, solid_capstyle="round", zorder=3)
    if name and at:
        ax.text(at[0], at[1] + 0.9, name, fontsize=8.5, ha="center", va="bottom", color="#222",
                bbox=dict(fc="white", ec="none", pad=0.6), zorder=4)


def masse(x, y):
    ax.plot([x, x], [y, y - 1.5], color="#222", lw=1.6)
    for i, b in enumerate((2.4, 1.6, 0.8)):
        ax.plot([x - b / 2, x + b / 2], [y - 1.5 - i * 0.7] * 2, color="#222", lw=1.6)


ax.text(82, 106, "E90 330i – Anschluss im Auto (Waveshare ESP32-S3-Touch-LCD-4.3B)",
        ha="center", fontsize=17, weight="bold")
ax.text(82, 102.3, "Kabelfarben wie am Prototyp · nur mitlesen (Listen-only) · Stand 27.11.2026",
        ha="center", fontsize=10.5, color="#555")

# ---------------- Auto (links) ----------------
ax.text(17, 95, "AUTO", ha="center", fontsize=13, weight="bold", color="#444")
kasten(3, 81, 28, 10, "Sicherungskasten\nKlemme 15 (Zündung)\nAdd-a-Fuse  2 A", farbe="#fff4e0")
kasten(3, 66.5, 28, 7, "Karosserie-Massepunkt\n(blanke Schraube)", farbe="#efe7df")
kasten(3, 44, 28, 20, "PT-CAN-Abgriff\nFahrerfussraum\n(Ader laut ISTA-Schaltplan)", farbe="#f1e9f7", va="top")
ax.text(17, 46.3, "500 kbit/s, Zündung an:\nH 2,5–3,5 V · L 1,5–2,5 V", ha="center", fontsize=8.5, color="#444")

# ---------------- Schutz (Mitte) ----------------
kasten(40, 66, 38, 27.5, "", farbe="#fbfbfb", rand="#c0392b", ls="--")
ax.text(59, 92, "Schutzbeschaltung (Stromlaufplan Blatt 2)", ha="center", fontsize=9, weight="bold",
        color="#c0392b")
ax.text(59, 67, "dringend empfohlen – Bordnetzspitzen", ha="center", fontsize=8, color="#c0392b")

TERM_X0, TERM_X1 = 98, 113
ty = {i: 86 - 4 * (i - 1) for i in range(1, 17)}  # Klemme -> y

# VIN-Leitung mit D1
kabel([(31.4, 86), (47, 86)], F["rot"])
ax.add_patch(Rectangle((47, 84.6), 6, 2.8, fc="white", ec="#222", lw=1.4, zorder=5))
ax.plot([51.6, 51.6], [84.6, 87.4], color="#222", lw=3, zorder=6)  # Ring
ax.text(50, 88.2, "D1 SB240\n(Ring → Board)", ha="center", va="bottom", fontsize=8)
kabel([(53, 86), (TERM_X0, 86)], F["rot"], "rot · +12 V", at=(88, 86))
# Masse-Leitung
kabel([(31.4, 70), (92, 70), (92, ty[2]), (TERM_X0, ty[2])], F["braun"], "braun · Masse", at=(85, 70))
# D2 und C1 zwischen + und Masse
for x, txt in ((58, "D2\nP6KE18A\nRing an +"), (68.5, "C1\n470 µF 35 V\n+ an +12 V")):
    ax.plot([x, x], [86, 70], color="#222", lw=1.6, zorder=2)
    ax.plot(x, 86, "o", color="#222", ms=5, zorder=6)
    ax.plot(x, 70, "o", color="#222", ms=5, zorder=6)
    ax.add_patch(Rectangle((x - 1.3, 75.7), 2.6, 4.5, fc="white", ec="#222", lw=1.4, zorder=5))
    ax.text(x + 1.8, 77.9, txt, fontsize=7.5, va="center")

# CAN
kabel([(31.4, ty[7]), (TERM_X0, ty[7])], F["violett"], "violett · CAN-L", at=(66, ty[7]))
kabel([(31.4, ty[8]), (TERM_X0, ty[8])], F["grau"], "grau · CAN-H", at=(66, ty[8]))
ax.text(66, 54.2, "verdrillen, Stichleitung so kurz wie möglich", ha="center", fontsize=8.5, style="italic")

# ---------------- Klemmleiste ----------------
NAMEN = ["VIN", "GND", "VOUT 3,3 V", "GND", "SDA", "SCL", "L (CAN)", "H (CAN)", "B", "A", "DO0", "DO1",
         "DI COM", "GND", "DI0", "DI1"]
BENUTZT = {1, 2, 3, 4, 5, 6, 7, 8, 14}
ax.add_patch(Rectangle((TERM_X0, 21), TERM_X1 - TERM_X0, 67, fc="#7ccf6b", ec="#2f6b28", lw=1.6, zorder=1))
ax.text((TERM_X0 + TERM_X1) / 2, 90.5, "Board-Klemmleiste", ha="center", fontsize=10.5, weight="bold")
for i, n in enumerate(NAMEN, start=1):
    y = ty[i]
    on = i in BENUTZT
    ax.add_patch(Rectangle((TERM_X0 + 0.6, y - 1.6), TERM_X1 - TERM_X0 - 1.2, 3.2,
                           fc="white" if on else "#d9eed4", ec="#2f6b28", lw=0.8, zorder=2))
    ax.text(TERM_X0 + 2, y, f"{i}", fontsize=8.5, va="center", weight="bold", zorder=3)
    ax.text(TERM_X0 + 4.6, y, n, fontsize=8.5, va="center", zorder=3, color="#111" if on else "#888")
ax.text((TERM_X0 + TERM_X1) / 2, 18.5, "9–13, 15, 16 frei", ha="center", fontsize=8.5, color="#555")

# ---------------- ADS1115 ----------------
AX = 136
kasten(AX, 40, 20, 52, "ADS1115\nHW-198\n(Adresse 0x48)", farbe="#d6e8fb", va="top", fett=True)
pins = {"VDD": 80, "GND": 76, "SCL": 72, "SDA": 68, "ADDR": 64, "ALRT": 60, "A0": 56, "A1": 52, "A2": 48, "A3": 44}
for n, y in pins.items():
    ax.plot(AX, y, "o", color="#b8860b", ms=6, zorder=6)
    ax.text(AX + 1.2, y, n, fontsize=8.5, va="center", color="#888" if n == "ALRT" else "#111")

kabel([(TERM_X1, ty[3]), (116, ty[3]), (116, 80), (AX, 80)], F["schwarz"], "schwarz", at=(127, 80), lw=3)
kabel([(TERM_X1, ty[4]), (119, ty[4]), (119, 76), (AX, 76)], F["dunkelbraun"], "dunkelbraun", at=(127.5, 76), lw=3)
kabel([(TERM_X1, ty[6]), (122, ty[6]), (122, 72), (AX, 72)], F["rot2"], "rot", at=(129, 72), lw=3)
kabel([(TERM_X1, ty[5]), (125, ty[5]), (125, 68), (AX, 68)], F["orange"], "orange", at=(130.5, 68), lw=3)
kabel([(TERM_X1, ty[14]), (128, ty[14]), (128, 64), (AX, 64)], F["gelb"], "gelb", at=(132, 64), lw=3)

# A0–A3 vorläufig auf GND
for n, c in (("A0", "blau"), ("A1", "gruen"), ("A2", "gelb"), ("A3", "orange")):
    kabel([(131.5, pins[n]), (AX, pins[n])], F[c], lw=2.5)
ax.plot([131.5, 131.5], [56, 41], color="#222", lw=1.8, ls="--", zorder=3)
masse(131.5, 41)
ax.text(146, 36.5, "A0 blau · A1 grün · A2 gelb · A3 orange\nvorläufig alle auf GND brücken,\n"
        "bis Sensoren dran sind\n(sonst Fantasiewerte statt «--»)",
        ha="center", va="top", fontsize=8.5, color="#333")

# ---------------- Hinweise ----------------
hin = (
    "VOR DEM EINBAU\n"
    "✓ DIP «120R» (CAN) AUS – gemessen: mehrere kΩ zwischen grau und violett\n"
    "✓ Battery Switch auf OFF (kein Akku)\n"
    "• Im Auto Litze 0,5 mm² mit Aderendhülsen statt Dupont-Stecker\n"
    "• Aderfarben der Auto-Leitungen im ISTA-Schaltplan nachsehen – nie nach Farbe raten\n"
    "• Gelb ummantelte Leitungen (Airbag) nicht anfassen\n\n"
    "REIHENFOLGE\n"
    "1. Zündung aus, ISTA-Fehlerspeicher sichern   2. Masse   3. CAN messen, dann L/H anklemmen\n"
    "4. Sicherung 2 A zuletzt stecken   5. Zündung an → «Bus-Diagnose»: CAN aktiv, Frames zählen\n"
    "6. Danach ISTA-Fehlerspeicher prüfen: keine neuen Einträge"
)
ax.text(3, 37, hin, fontsize=9.2, va="top", family="DejaVu Sans", linespacing=1.45,
        bbox=dict(fc="#fffbe6", ec="#d4b106", boxstyle="round,pad=0.8"))

for ext in ("png", "pdf"):
    fig.savefig(os.path.join(ZIEL, f"anschluss_auto.{ext}"), dpi=170, bbox_inches="tight")
print("ok")
