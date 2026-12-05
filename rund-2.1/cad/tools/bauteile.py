"""Übersicht «Was kommt wo hin» für den Halter – erzeugt docs/bauteile_im_halter.png/.pdf
python tools/bauteile.py"""
import math
import os
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, Rectangle, FancyBboxPatch, Polygon

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, ".."))
import halter as H  # noqa: E402

OUT = os.path.join(HERE, "..", "..", "docs", "bauteile_im_halter")
OR, BLUE, GREY, DARK, GREEN, RED = "#d85a00", "#1f4f8a", "#9a9a9a", "#3a3a3a", "#2f7d32", "#b3261e"


def mx(x):
    """Blick auf die Deckel-Innenseite von vorne: x gespiegelt gegenüber dem Modell (Modell = von hinten)."""
    return -x


def label(ax, xy, txt, xytext, fs=8.5, color="black"):
    ax.annotate(txt, xy=xy, xytext=xytext, fontsize=fs, color=color, ha="left", va="center",
                arrowprops=dict(arrowstyle="-", lw=0.7, color="#555"))


def part(ax, cx, cy, w, h, txt, fc, tc="white", fs=7.5, round_=False):
    if round_:
        ax.add_patch(FancyBboxPatch((cx - w / 2, cy - h / 2), w, h, boxstyle="round,pad=0,rounding_size=%.1f" % (min(w, h) / 2),
                                    fc=fc, ec="black", lw=0.6))
    else:
        ax.add_patch(Rectangle((cx - w / 2, cy - h / 2), w, h, fc=fc, ec="black", lw=0.6))
    ax.text(cx, cy, txt, ha="center", va="center", fontsize=fs, color=tc, weight="bold")


def lid_view(ax):
    ax.set_title("Deckel innen – Blick von vorne in den Deckel (Board abgenommen)", fontsize=10.5, loc="left")
    # Umriss mit Laschen
    ax.add_patch(Circle((0, 0), H.R_OUT, fc="#ececec", ec="black", lw=1))
    for a in H.BOSS_ANGLES:
        x, y = H.boss_xy(a)
        ax.add_patch(Circle((mx(x), y), H.BOSS_D / 2, fc="#ececec", ec="black", lw=1))
        ax.add_patch(Circle((mx(x), y), H.M25_CLEAR / 2, fc="white", ec="black", lw=0.6))
    ax.add_patch(Circle((0, 0), H.R_IN - 0.25, fc="none", ec=GREY, lw=0.8, ls="--"))
    # Tasche 12-pol. Stecker (Richtung)
    a = 180 - H.POCKETS[0][0]
    ax.add_patch(Polygon([(H.R_IN * math.cos(math.radians(a - 12)), H.R_IN * math.sin(math.radians(a - 12))),
                          ((H.R_POCKET) * math.cos(math.radians(a - 12)), (H.R_POCKET) * math.sin(math.radians(a - 12))),
                          ((H.R_POCKET) * math.cos(math.radians(a + 12)), (H.R_POCKET) * math.sin(math.radians(a + 12))),
                          (H.R_IN * math.cos(math.radians(a + 12)), H.R_IN * math.sin(math.radians(a + 12)))],
                         fc="#f5e6c8", ec=OR, lw=0.8))
    tx, ty = (H.R_IN - 6) * math.cos(math.radians(a)), (H.R_IN - 6) * math.sin(math.radians(a))
    label(ax, (tx + 2, ty + 2), "Tasche: 12-pol. Stecker des Boards\n(sitzt hier, wenn das Board drin ist)", (40, 47), color=OR)
    # Pfosten
    for x, y in H.BOARD_HOLES:
        ax.add_patch(Circle((mx(x), y), H.POST_D / 2, fc="#bdbdbd", ec="black", lw=0.7))
        ax.add_patch(Circle((mx(x), y), H.M2_CLEAR / 2, fc="white", ec="black", lw=0.5))
    label(ax, (mx(H.BOARD_HOLES[0][0]) + 3, H.BOARD_HOLES[0][1]), "4 Pfosten: Board mit M2 × 8 anschrauben", (44, 20))
    # M4-Dome
    for sx in (-1, 1):
        ax.add_patch(Circle((sx * H.MOUNT_SPACING / 2, H.MOUNT_Y), H.M4_BOSS_D / 2, fc="#bdbdbd", ec="black", lw=0.7))
    label(ax, (H.MOUNT_SPACING / 2 + 5, H.MOUNT_Y), "M4-Dome: aussen sitzt der GoPro-Adapter", (44, -6))
    # Kabelverschraubung
    ax.add_patch(Circle((0, H.GLAND_Y), 9.5, fc="none", ec=GREY, lw=0.8, ls=":"))
    ax.add_patch(Circle((0, H.GLAND_Y), H.GLAND_D / 2, fc="white", ec="black", lw=0.8))
    ax.text(0, H.GLAND_Y, "Kabel\nrein", ha="center", va="center", fontsize=7.5)
    label(ax, (6, H.GLAND_Y - 3), "Kabelverschraubung M12: 4 Adern\n12 V (Kl. 15) · Masse · CAN-H · CAN-L", (44, -30))
    # CAN-Modul-Zone zwischen den M4-Domen
    part(ax, 0, -9.5, 18, 14, "U3\nSN65HVD230", BLUE, fs=7)
    label(ax, (-9, -14), "U3 CAN-Modul: mit Schaumklebeband\nauf den Deckel (max. ca. 19 × 15 mm)", (-92, -36), color=BLUE)
    # Lochrasterplatine
    px, py = H.PERF_CENTER
    ax.add_patch(Rectangle((mx(px) - H.PERF_W / 2, py - H.PERF_H / 2), H.PERF_W, H.PERF_H, fc="#d9c27a", ec="black", lw=0.9))
    for sx in (-1, 1):
        for sy in (-1, 1):
            ax.add_patch(Circle((mx(px) + sx * (H.PERF_W / 2 - H.PERF_HOLE_INSET), py + sy * (H.PERF_H / 2 - H.PERF_HOLE_INSET)), 1.4,
                                fc="white", ec="black", lw=0.5))
    x0, y0 = mx(px) - H.PERF_W / 2, py - H.PERF_H / 2
    # Bauteile auf der Lochrasterplatine (Lage relativ zur linken unteren Ecke)
    part(ax, x0 + 9, y0 + 6.5, 9, 3.6, "D1", DARK, fs=6.5, round_=True)          # SB240
    part(ax, x0 + 9, y0 + 13.0, 9, 3.6, "D2", RED, fs=6.5, round_=True)          # P6KE18A
    part(ax, x0 + 13, y0 + 22.5, 16, 10, "C1 470 µF", "#2b2b6b", fs=6.5, round_=True)
    part(ax, x0 + 19.5, y0 + 10, 3, 4, "", "#c9a227")                            # C2
    ax.text(x0 + 19.5, y0 + 13.6, "C2", fontsize=6.5, ha="center")
    part(ax, x0 + 30, y0 + 13, 12, 18, "U1\nDC/DC\n5 V\nliegend", "#1d6b2f", fs=6.5)
    part(ax, x0 + 23.5, y0 + 25.5, 3, 4, "", "#c9a227")                          # C3
    ax.text(x0 + 25.5, y0 + 25.5, "C3", fontsize=6.5, va="center")
    # Lötpunkte für Kabel
    for i, (t, c) in enumerate([("+12", RED), ("GND", "black")]):
        ax.add_patch(Circle((x0 + 3 + i * 7, y0 + 2.2), 1.1, fc=c, ec="black", lw=0.4))
        ax.text(x0 + 3 + i * 7, y0 - 1.8, t, fontsize=6.5, ha="center")
    for i, (t, c) in enumerate([("+5V", OR), ("GND", "black")]):
        ax.add_patch(Circle((x0 + 29 + i * 7, y0 + 27.6), 1.1, fc=c, ec="black", lw=0.4))
        ax.text(x0 + 29 + i * 7, y0 + 31.4, t, fontsize=6.5, ha="center")
    label(ax, (x0, py + 6), "Lochrasterplatine 40 × 30 mm\n(Bauteile zeigen nach vorne):\nD1 SB240 · D2 P6KE18A\nC1 470 µF liegend · C2/C3 100 nF\nU1 DC/DC 5 V (7805-Ersatz, liegend)\nLötpunkte: +12/GND vom Kabel,\n+5V/GND zum 12-pol. Stecker", (-95, 30))
    ax.set_xlim(-95, 105)
    ax.set_ylim(-50, 52)
    ax.set_aspect("equal")
    ax.axis("off")


def section(ax):
    ax.set_title("Schnitt von der Seite – vorne links, Lüftungsdüse rechts", fontsize=10.5, loc="left")
    R, Ri = H.R_OUT, H.R_IN
    # Gehäuse
    for s in (1, -1):
        ax.add_patch(Rectangle((0, s * Ri if s > 0 else -R), H.DEPTH, R - Ri, fc=DARK, ec="black", lw=0.6))
        ax.add_patch(Rectangle((0, s * H.WINDOW_D / 2 if s > 0 else -Ri), H.LIP, Ri - H.WINDOW_D / 2, fc=DARK, ec="black", lw=0.6))
    ax.add_patch(Rectangle((-H.HOOD_DEPTH, R - H.HOOD_T), H.HOOD_DEPTH, H.HOOD_T, fc=DARK, ec="black", lw=0.6))
    # Tasche oben (12-pol.)
    ax.add_patch(Rectangle((H.PCB_Z - 1, Ri), H.DEPTH - H.PCB_Z + 1, 4.5, fc="#f5e6c8", ec=OR, lw=0.6))
    # Moosgummi, Glas, Platine
    ax.add_patch(Rectangle((H.LIP, H.WINDOW_D / 2 + 0.5), H.GASKET, Ri - H.WINDOW_D / 2 - 0.9, fc="#7aa36f", ec="none"))
    ax.add_patch(Rectangle((H.LIP, -Ri + 0.4), H.GASKET, Ri - H.WINDOW_D / 2 - 0.9, fc="#7aa36f", ec="none"))
    ax.add_patch(Rectangle((H.GLASS_Z, -H.BOARD_D / 2), 2, H.BOARD_D, fc="#0b0f14", ec="black", lw=0.5))
    ax.add_patch(Rectangle((H.GLASS_Z + 2, -H.PCB_D / 2), H.PCB_BACK - 2, H.PCB_D, fc=BLUE, ec="black", lw=0.5))
    ax.add_patch(Rectangle((H.PCB_Z, -28), H.COMP_H, 50, fc="#7f9cc0", ec="none", alpha=0.45))
    ax.add_patch(Rectangle((H.PCB_Z, 22), 5, 15.5, fc="#e8e2c8", ec="black", lw=0.5))
    # Pfosten
    for y in (H.HOLE_TOP_Y, H.HOLE_BOT_Y):
        ax.add_patch(Rectangle((H.PCB_Z, y - H.POST_D / 2), H.DEPTH - H.PCB_Z, H.POST_D, fc="#bdbdbd", ec="black", lw=0.5))
    # Lochraster + Bauteile
    pz = H.DEPTH - H.PERF_BOSS_H - 1.6
    py = H.PERF_CENTER[1]
    ax.add_patch(Rectangle((pz, py - H.PERF_H / 2), 1.6, H.PERF_H, fc="#d9c27a", ec="black", lw=0.5))
    ax.add_patch(Rectangle((pz - 10, py - 1), 10, 10, fc="#2b2b6b", ec="black", lw=0.5))
    ax.add_patch(Rectangle((pz - 10, py - 12), 10, 9, fc="#202020", ec="black", lw=0.5))
    # CAN-Modul
    ax.add_patch(Rectangle((H.DEPTH - 3.5, -16.5), 3.5, 14, fc=BLUE, ec="black", lw=0.5))
    # Deckel, Verschraubung, Adapter, Clip
    ax.add_patch(Rectangle((H.DEPTH, -R), H.LID_T, 2 * R, fc="#6a6a6a", ec="black", lw=0.6))
    ax.add_patch(Rectangle((H.DEPTH + H.LID_T, H.GLAND_Y - 7.5), 13, 15, fc="#333", ec="black", lw=0.5))
    ax.add_patch(Rectangle((H.DEPTH + H.LID_T, H.MOUNT_Y - 8), 4, 16, fc=OR, ec="black", lw=0.5))
    ax.add_patch(Rectangle((H.DEPTH + H.LID_T + 4, H.MOUNT_Y - 7.5), 13, 15, fc=OR, ec="black", lw=0.5))
    piv = H.DEPTH + H.LID_T + 4 + H.FINGER_L - H.FINGER_W / 2
    ax.add_patch(Rectangle((piv - 2, H.MOUNT_Y - 9), 26, 18, fc="#e8963a", ec="black", lw=0.5))
    ax.add_patch(Rectangle((piv + 24, H.MOUNT_Y - 3), 20, 6, fc="#e8963a", ec="black", lw=0.5))
    ax.add_patch(Circle((piv, H.MOUNT_Y), 2.6, fc="white", ec="black", lw=0.5))
    L = [((H.LIP + 0.2, 33), "Moosgummiring 1 mm", (-60, 48)),
         ((H.GLASS_Z + 1, 0), "Glas + Anzeige", (-60, 8)),
         ((H.GLASS_Z + 4, -20), "Board (Platine)", (-60, -16)),
         ((H.PCB_Z + 2.5, 32), "12-pol. Stecker in der Tasche", (-10, 56)),
         ((H.PCB_Z + 10, H.HOLE_BOT_Y), "Pfosten (Board festgeschraubt)", (-60, -40)),
         ((pz - 5, py + 6), "Lochraster: C1, D1, D2, U1 …", (24, 52)),
         ((H.DEPTH - 2, -10), "U3 CAN-Modul", (40, -52)),
         ((H.DEPTH + 1.5, 30), "Deckel", (52, 40)),
         ((H.DEPTH + 9, H.GLAND_Y), "Kabelverschraubung", (64, -40)),
         ((H.DEPTH + 6, H.MOUNT_Y + 6), "GoPro-Adapter", (64, 20)),
         ((piv + 34, H.MOUNT_Y + 2), "Clip → Lamelle der Düse", (86, 8))]
    for xy, t, xt in L:
        label(ax, xy, t, xt, fs=8)
    ax.set_xlim(-62, 130)
    ax.set_ylim(-58, 62)
    ax.set_aspect("equal")
    ax.axis("off")


def wiring(ax):
    ax.axis("off")
    ax.set_title("Verdrahtung", fontsize=10.5, loc="left")
    rows = [
        ("Kabel vom Auto (4 Adern)", "", True),
        ("12 V Kl. 15 (über Add-a-Fuse 1 A)", "→ Lochraster «+12» → D1 → C1/C2/D2 → U1 IN", False),
        ("Masse", "→ Lochraster «GND» (gemeinsame Masse für alles)", False),
        ("CAN-H / CAN-L (verdrillt)", "→ direkt an U3 CANH / CANL", False),
        ("", "", False),
        ("Zum 12-pol. Stecker des Boards (5 Litzen)", "", True),
        ("Pin 1 GND", "← Lochraster «GND»", False),
        ("Pin 2 VBus 5 V", "← Lochraster «+5V» (U1 OUT, C3)", False),
        ("Pin 6 3V3", "→ U3 3V3 (Board versorgt das CAN-Modul)", False),
        ("Pin 9 TXD (GPIO 43)", "→ U3 CTX", False),
        ("Pin 10 RXD (GPIO 44)", "← U3 CRX", False),
        ("", "", False),
        ("U3 GND", "← Lochraster «GND»", False),
        ("Vorher", "Pin 2 bei USB-Betrieb messen (ca. 5,0 V = direkt speisbar)", True),
        ("", "U3: 120-Ω-Widerstand auslöten · Litzen 0,14–0,25 mm²", False),
    ]
    y = 0.95
    for a, b, bold in rows:
        ax.text(0.0, y, a, fontsize=8.6, weight="bold" if bold else "normal", transform=ax.transAxes, va="top")
        ax.text(0.30, y, b, fontsize=8.6, transform=ax.transAxes, va="top")
        y -= 0.06


if __name__ == "__main__":
    fig = plt.figure(figsize=(16.5, 11.7))
    fig.suptitle("Was kommt wo hin – Halter Waveshare 2.1\" (F20, linke Lüftungsdüse)", fontsize=13, weight="bold", x=0.02, ha="left")
    ax1 = fig.add_axes([0.01, 0.40, 0.52, 0.55])
    ax2 = fig.add_axes([0.52, 0.40, 0.47, 0.55])
    ax3 = fig.add_axes([0.04, 0.02, 0.92, 0.36])
    lid_view(ax1)
    section(ax2)
    wiring(ax3)
    fig.text(0.98, 0.012, "Lage der Bauteile auf der Lochrasterplatine als Vorschlag; Grösse von U1 (7805-Ersatz) und U3 am eigenen Modul prüfen.",
             fontsize=8, color="#555", ha="right")
    fig.savefig(OUT + ".png", dpi=110)
    fig.savefig(OUT + ".pdf")
    print(OUT + ".png")
