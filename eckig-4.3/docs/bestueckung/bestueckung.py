"""
Bestückungsplan der Sensorplatine A2 (Lochraster 70 × 28 mm, 27 × 11 Löcher, Raster 2,54 mm).
Erzeugt docs/bestueckungsplan.pdf und docs/bestueckungsplan.png.

Das Script prüft das Layout selbst:
  - kein Loch doppelt belegt, kein Bauteil in der Schraubenzone
  - jedes Netz hängt über benachbarte Löcher (Lötbrücken) zusammen
  - Bauteilbeine haben den richtigen Lochabstand
  - die Netzliste stimmt mit dem Stromlaufplan (Blatt 2 und 3) überein

Koordinaten: (Reihe, Spalte), Reihe 1 = oben, Spalte 1 = links, von der Bauteilseite gesehen.
"""
import os
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
from matplotlib.patches import Circle, FancyBboxPatch, Rectangle

ROWS, COLS, PITCH = 11, 27, 2.54
BOARD_W, BOARD_H = 70.0, 28.0
MX, MY = (BOARD_W - (COLS - 1) * PITCH) / 2, (BOARD_H - (ROWS - 1) * PITCH) / 2
MOUNT = [(5.0, BOARD_H / 2), (BOARD_W - 5.0, BOARD_H / 2)]      # Befestigungslöcher Ø 2,7 (M2,5)
MOUNT_ZONE = [(r, c) for r in (5, 6, 7) for c in (1, 2, 3, 25, 26, 27)]

NETCOL = {"IN12": "#b3261e", "VP": "#e2231a", "GND": "#1a1a1a", "V5": "#e08a00", "3V3": "#d4a800",
          "P0in": "#1f6feb", "P0n1": "#58a6ff", "A0": "#0b3d91",
          "P2in": "#8250df", "P2n1": "#b392f0", "A2": "#4c1d95",
          "T1in": "#1a7f37", "A1": "#0f5132", "T3in": "#0d9488", "A3": "#115e59"}
NETNAME = {"IN12": "+12 V vom Sicherungskasten", "VP": "+12 V geschützt", "GND": "Masse", "V5": "+5 V Sensoren",
           "3V3": "3,3 V (VOUT)", "P0in": "Öldruck Signal", "P0n1": "Öldruck Teilerknoten", "A0": "→ ADS A0",
           "P2in": "Diff-Druck Signal", "P2n1": "Diff-Druck Teilerknoten", "A2": "→ ADS A2",
           "T1in": "Diff-Temp. Signal", "A1": "→ ADS A1", "T3in": "Getriebe-Temp. Signal", "A3": "→ ADS A3"}

holes = {}      # (r, c) -> Netz
owner = {}      # (r, c) -> wer steckt im Loch ("" = nur Lötbrücke/Blankdraht)
parts = []      # (ref, wert, [(r, c, netz), ...], art)
pads = []       # (nr, (r, c), netz, text)
errors = []


def use(rc, net, who=""):
    if rc in holes and (holes[rc] != net or (who and owner[rc])):
        errors.append(f"Loch {rc} doppelt belegt: {owner[rc] or holes[rc]} / {who or net}")
    if rc in MOUNT_ZONE:
        errors.append(f"Loch {rc} liegt in der Schraubenzone ({who or net})")
    if not (1 <= rc[0] <= ROWS and 1 <= rc[1] <= COLS):
        errors.append(f"Loch {rc} ausserhalb der Platine")
    holes[rc] = net
    owner[rc] = who or owner.get(rc, "")


def part(ref, value, a, neta, b, netb, kind="R", pitch=1):
    dist = abs(a[0] - b[0]) + abs(a[1] - b[1])
    if dist != pitch or (a[0] != b[0] and a[1] != b[1]):
        errors.append(f"{ref}: Lochabstand {dist} statt {pitch}")
    use(a, neta, ref)
    use(b, netb, ref)
    parts.append((ref, value, [(a[0], a[1], neta), (b[0], b[1], netb)], kind))


def pad(rc, net, text):
    use(rc, net, f"Ader {len(pads) + 1}")
    pads.append((len(pads) + 1, rc, net, text))


def bus(net, cells):
    for rc in cells:
        use(rc, net)


# ------------------------------------------------------------------ Versorgung (links)
pad((1, 1), "IN12", "+12 V von F1 (Kabel W1)")
part("D1", "SB240", (2, 1), "IN12", (2, 2), "VP", "D")            # Ring (Kathode) an Spalte 2
pad((1, 2), "VP", "→ X1 VIN")
bus("VP", [(2, c) for c in range(2, 14)] + [(r, 13) for r in range(2, 9)])
part("D2", "P6KE18A", (2, 3), "VP", (4, 3), "GND", "D", pitch=2)  # Ring (Kathode) oben an Reihe 2
bus("GND", [(4, c) for c in range(3, 13)] + [(r, 12) for r in range(4, 10)])
part("C1", "470 µF", (2, 12), "VP", (4, 12), "GND", "ELKO", pitch=2)   # Plus oben, liegt nach links
part("C2", "100 nF", (5, 13), "VP", (5, 12), "GND", "C")
part("C3", "100 nF", (6, 13), "VP", (6, 12), "GND", "C")
# U2: DC/DC-Modul (7805-Ersatz), liegend, Stifte IN / GND / OUT
use((8, 13), "VP", "U2")
use((9, 13), "GND", "U2")
use((10, 13), "V5", "U2")
parts.append(("U2", "DC/DC 5 V", [(8, 13, "VP"), (9, 13, "GND"), (10, 13, "V5")], "U"))
bus("GND", [(9, c) for c in range(12, 25)])
part("C4", "100 nF", (10, 14), "V5", (9, 14), "GND", "C")
pad((11, 13), "V5", "+5 V → X2 Pin 1 (W2)")
pad((10, 17), "GND", "GND_S ← X2 Pin 2 (W2)")
pad((10, 18), "GND", "Schirm ← X2 Pin 8 (W2)")
pad((10, 20), "GND", "→ ADS-Modul GND")
pad((10, 21), "GND", "→ X1 GND (neben VOUT)")

# ------------------------------------------------------------------ Druckkanäle A0 / A2 (Masse-Spalte 16)
bus("GND", [(r, 16) for r in range(3, 10)])
pad((1, 14), "P0in", "P_OIL ← X2 Pin 3 (W2)")
part("R1", "10 kΩ", (2, 14), "P0in", (3, 14), "P0n1")
part("R2", "20 kΩ", (3, 15), "P0n1", (3, 16), "GND")
part("R3", "1 kΩ", (4, 14), "P0n1", (5, 14), "A0")
part("C5", "100 nF", (5, 15), "A0", (5, 16), "GND", "C")
pad((6, 14), "A0", "→ ADS-Modul A0")

pad((1, 18), "P2in", "P_DIFF ← X2 Pin 4 (W2)")
part("R4", "10 kΩ", (2, 18), "P2in", (3, 18), "P2n1")
part("R5", "20 kΩ", (4, 17), "P2n1", (4, 16), "GND")
part("R6", "1 kΩ", (4, 18), "P2n1", (5, 18), "A2")
part("C6", "100 nF", (6, 17), "A2", (6, 16), "GND", "C")
pad((6, 18), "A2", "→ ADS-Modul A2")

# ------------------------------------------------------------------ Temperaturkanäle A1 / A3 (Spalte 22)
pad((1, 22), "3V3", "3,3 V ← X1 VOUT")
pad((1, 23), "3V3", "3,3 V → ADS-Modul VDD")
bus("GND", [(r, 22) for r in range(5, 10)])        # (4,22) bleibt als Abstand zu 3,3 V frei

pad((1, 20), "T1in", "T_DIFF ← X2 Pin 5 (W2)")
part("R7", "1 kΩ", (2, 21), "T1in", (2, 22), "3V3")              # Pull-up
part("R8", "1 kΩ", (2, 20), "T1in", (3, 20), "A1")
bus("A1", [(4, 20)])
pad((5, 20), "A1", "→ ADS-Modul A1")
part("C7", "100 nF", (5, 21), "A1", (5, 22), "GND", "C")

pad((1, 24), "T3in", "T_GBX ← X2 Pin 6 (W2)")
bus("T3in", [(2, 24), (3, 24)])
part("R9", "1 kΩ", (3, 23), "T3in", (3, 22), "3V3")              # Pull-up
part("R10", "1 kΩ", (4, 24), "T3in", (5, 24), "A3")
pad((6, 24), "A3", "→ ADS-Modul A3")
part("C8", "100 nF", (6, 23), "A3", (6, 22), "GND", "C")

# liegende Bauteile decken diese Löcher ab (dort nur Blankdraht auf der Lötseite, keine Beine)
BODIES = {"C1": (1, 5, 5, 11), "U2": (7, 11, 5, 12)}     # r0, r1, c0, c1
for ref, (r0, r1, c0, c1) in BODIES.items():
    for rc, who in owner.items():
        if who and who != ref and r0 <= rc[0] <= r1 and c0 <= rc[1] <= c1:
            errors.append(f"{who} steckt unter dem liegenden {ref} bei {rc}")

# ------------------------------------------------------------------ Prüfungen
adj = lambda a, b: abs(a[0] - b[0]) + abs(a[1] - b[1]) == 1
bridges = sorted({(a, b) for a in holes for b in holes if a < b and adj(a, b) and holes[a] == holes[b]})
for net in sorted(set(holes.values())):
    cells = [rc for rc, n in holes.items() if n == net]
    seen, todo = {cells[0]}, [cells[0]]
    while todo:
        cur = todo.pop()
        for o in cells:
            if o not in seen and adj(cur, o):
                seen.add(o)
                todo.append(o)
    if len(seen) != len(cells):
        errors.append(f"Netz {net} hängt nicht zusammen: {sorted(set(cells) - seen)}")

# Netzliste gegen den Stromlaufplan: Bauteil -> Menge der Netze an seinen Beinen
EXPECT = {"D1": {"IN12", "VP"}, "D2": {"VP", "GND"}, "C1": {"VP", "GND"}, "C2": {"VP", "GND"}, "C3": {"VP", "GND"},
          "U2": {"VP", "GND", "V5"}, "C4": {"V5", "GND"},
          "R1": {"P0in", "P0n1"}, "R2": {"P0n1", "GND"}, "R3": {"P0n1", "A0"}, "C5": {"A0", "GND"},
          "R4": {"P2in", "P2n1"}, "R5": {"P2n1", "GND"}, "R6": {"P2n1", "A2"}, "C6": {"A2", "GND"},
          "R7": {"T1in", "3V3"}, "R8": {"T1in", "A1"}, "C7": {"A1", "GND"},
          "R9": {"T3in", "3V3"}, "R10": {"T3in", "A3"}, "C8": {"A3", "GND"}}
got = {ref: {n for _, _, n in pins} for ref, _, pins, _ in parts}
if got != EXPECT:
    for k in sorted(set(got) | set(EXPECT)):
        if got.get(k) != EXPECT.get(k):
            errors.append(f"Netzliste {k}: Plan {EXPECT.get(k)}, Layout {got.get(k)}")
VALUES = {"R1": "10 kΩ", "R4": "10 kΩ", "R2": "20 kΩ", "R5": "20 kΩ"}
for ref, val, _, _ in parts:
    if ref in VALUES and val != VALUES[ref]:
        errors.append(f"{ref}: Wert {val} statt {VALUES[ref]}")
PAD_NETS = {"IN12": 1, "VP": 1, "V5": 1, "GND": 4, "3V3": 2, "P0in": 1, "P2in": 1, "T1in": 1, "T3in": 1,
            "A0": 1, "A1": 1, "A2": 1, "A3": 1}
cnt = {}
for _, _, n, _ in pads:
    cnt[n] = cnt.get(n, 0) + 1
if cnt != PAD_NETS:
    errors.append(f"Adern je Netz: {cnt}")

if errors:
    print("FEHLER im Layout:")
    for e in errors:
        print("  -", e)
    sys.exit(1)
print(f"Layout geprüft: {len(parts)} Bauteile, {len(pads)} Adern, {len(holes)} von {ROWS * COLS} Löchern belegt, "
      f"{len(bridges)} Lötbrücken, keine Fehler")


# ------------------------------------------------------------------ Zeichnung
def xy(rc, mirror=False):
    x = MX + (rc[1] - 1) * PITCH
    return (BOARD_W - x if mirror else x), MY + (rc[0] - 1) * PITCH


def draw_board(ax, mirror, title):
    ax.set_xlim(-4, BOARD_W + 4)
    ax.set_ylim(BOARD_H + 5.5, -6)
    ax.set_aspect("equal")
    ax.axis("off")
    ax.text(-3, -4.6, title, fontsize=11, weight="bold", va="center")
    ax.add_patch(FancyBboxPatch((0, 0), BOARD_W, BOARD_H, boxstyle="round,pad=0,rounding_size=1.2",
                                fc="#e9dcb8", ec="#6b5b2a", lw=1.2))
    for c in range(1, COLS + 1):
        x, _ = xy((1, c), mirror)
        ax.text(x, -1.3, str(c), fontsize=5.5, ha="center", va="center", color="#555")
        ax.text(x, BOARD_H + 1.3, str(c), fontsize=5.5, ha="center", va="center", color="#555")
    for r in range(1, ROWS + 1):
        _, y = xy((r, 1))
        for xs in (-1.6, BOARD_W + 1.6):
            ax.text(xs, y, str(r), fontsize=5.5, ha="center", va="center", color="#555")
    for mx, my in MOUNT:
        x = BOARD_W - mx if mirror else mx
        ax.add_patch(Circle((x, my), 3.4, fc="#d9d2c0", ec="#888", lw=0.6, ls="--"))
        ax.add_patch(Circle((x, my), 1.35, fc="white", ec="#333", lw=0.8))
    for r in range(1, ROWS + 1):
        for c in range(1, COLS + 1):
            if (r, c) not in holes:
                ax.add_patch(Circle(xy((r, c), mirror), 0.42, fc="#c9b97f", ec="#a8975a", lw=0.3))
    for a, b in bridges:
        (x0, y0), (x1, y1) = xy(a, mirror), xy(b, mirror)
        ax.plot([x0, x1], [y0, y1], color=NETCOL[holes[a]], lw=3.4 if mirror else 1.6, solid_capstyle="round",
                alpha=1.0 if mirror else 0.55, zorder=2)
    for rc, net in holes.items():
        ax.add_patch(Circle(xy(rc, mirror), 0.62, fc=NETCOL[net], ec="white", lw=0.4, zorder=3))


def draw_parts(ax):
    # liegende Bauteile
    r0, r1, c0, c1 = BODIES["C1"]
    x0, y0 = xy((r0, c0))
    x1, y1 = xy((r1, c1))
    ax.add_patch(FancyBboxPatch((x1 + 0.9 - 16.0, (y0 + y1) / 2 - 5.0), 16.0, 10.0, boxstyle="round,pad=0,rounding_size=1.5",
                                fc="#2f3b52", ec="black", lw=0.8, alpha=0.88, zorder=4))
    ax.text(x1 + 0.9 - 8.0, (y0 + y1) / 2, "C1  470 µF / 35 V\nliegend, Ø 10 × 16 mm\nPlus an Reihe 2", fontsize=6.2, color="white",
            ha="center", va="center", zorder=5)
    ax.plot([xy((2, 12))[0], x1 + 0.9], [xy((2, 12))[1]] * 2, color="#888", lw=1.4, zorder=4)
    ax.plot([xy((4, 12))[0], x1 + 0.9], [xy((4, 12))[1]] * 2, color="#888", lw=1.4, zorder=4)
    ax.text(xy((2, 12))[0] - 1.0, xy((2, 12))[1] - 0.9, "+", fontsize=8, weight="bold", color="#e2231a", zorder=6, ha="center")
    r0, r1, c0, c1 = BODIES["U2"]
    x0, y0 = xy((r0, c0))
    x1, y1 = xy((r1, c1))
    ax.add_patch(FancyBboxPatch((x1 + 0.9 - 20.0, xy((9, 1))[1] - 5.5), 20.0, 11.0, boxstyle="round,pad=0,rounding_size=0.8",
                                fc="#1f7a3a", ec="black", lw=0.8, alpha=0.88, zorder=4))
    ax.text(x1 + 0.9 - 10.0, xy((9, 1))[1], "U2  DC/DC-Modul 5 V\nliegend (Stifte 90° gebogen)\nIsolierband darunter", fontsize=6.2,
            color="white", ha="center", va="center", zorder=5)
    for r, t in ((8, "IN"), (9, "GND"), (10, "OUT")):
        x, y = xy((r, 13))
        ax.plot([x1 + 0.9, x], [y, y], color="#888", lw=1.4, zorder=4)
        ax.text(x + 0.9, y - 0.75, t, fontsize=4.6, color="#111", zorder=6, ha="left", va="center")
    # stehende Bauteile
    for ref, val, pins, kind in parts:
        if ref in ("C1", "U2"):
            continue
        (xa, ya), (xb, yb) = xy(pins[0][:2]), xy(pins[1][:2])
        fc = {"R": "#d8b98a", "C": "#f2c94c", "D": "#444"}[kind]
        horiz = ya == yb
        cx, cy = (xa + xb) / 2, (ya + yb) / 2
        w, h = (abs(xb - xa) + 1.9, 1.9) if horiz else (1.9, abs(yb - ya) + 1.9)
        ax.add_patch(FancyBboxPatch((cx - w / 2, cy - h / 2), w, h, boxstyle="round,pad=0,rounding_size=0.7",
                                    fc=fc, ec="black", lw=0.6, alpha=0.9, zorder=4))
        if kind == "D":     # weisser Strich = Ring (Kathode) am VP-Bein
            kx, ky = xy(next(p[:2] for p in pins if p[2] == "VP"))
            ox, oy = xy(next(p[:2] for p in pins if p[2] != "VP"))
            bx, by = kx + (ox - kx) * 0.12, ky + (oy - ky) * 0.12
            if horiz:
                ax.plot([bx, bx], [by - 0.85, by + 0.85], color="white", lw=2.2, zorder=5)
            else:
                ax.plot([bx - 0.85, bx + 0.85], [by, by], color="white", lw=2.2, zorder=5)
            cx, cy = cx + (ox - kx) * 0.18, cy + (oy - ky) * 0.18
        ax.text(cx, cy, ref, fontsize=4.6, ha="center", va="center", zorder=6, color="white" if kind == "D" else "black",
                rotation=0 if horiz or kind == "D" else 90, weight="bold")
    for nr, rc, net, _ in pads:
        x, y = xy(rc)
        ax.add_patch(Rectangle((x - 0.95, y - 0.95), 1.9, 1.9, fc="white", ec=NETCOL[net], lw=1.5, zorder=5))
        ax.text(x, y, str(nr), fontsize=5.2, ha="center", va="center", zorder=6, weight="bold")


def table(ax, x, y, title, rows, colx, fs=7.2, dy=0.085):
    ax.text(x, y, title, fontsize=9.5, weight="bold", transform=ax.transAxes, va="top")
    y -= 0.10
    for row in rows:
        for cx, cell in zip(colx, row):
            col = cell[1] if isinstance(cell, tuple) else "black"
            txt = cell[0] if isinstance(cell, tuple) else cell
            ax.text(x + cx, y, txt, fontsize=fs, transform=ax.transAxes, va="top", color=col)
        y -= dy
    return y


out_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
with PdfPages(os.path.join(out_dir, "bestueckungsplan.pdf")) as pdf:
    # ---- Blatt 1: Bauteilseite + Aderliste ----
    fig = plt.figure(figsize=(11.69, 8.27))
    fig.text(0.03, 0.965, "BMW CAN-Display · Sensorplatine A2 · Bestückungsplan", fontsize=12, weight="bold", va="top")
    fig.text(0.97, 0.965, "Blatt 1/2 · Bauteilseite", fontsize=10, ha="right", va="top")
    ax = fig.add_axes([0.03, 0.37, 0.94, 0.57])
    draw_board(ax, False, "Bauteilseite – Lochraster 70 × 28 mm (27 × 11 Löcher), Massstab ca. 3,5 : 1")
    draw_parts(ax)
    ax2 = fig.add_axes([0.03, 0.09, 0.94, 0.29])
    ax2.axis("off")
    rows = [(str(nr), f"R{rc[0]} / S{rc[1]}", (NETNAME[net], NETCOL[net]), text) for nr, rc, net, text in pads]
    half = (len(rows) + 1) // 2
    table(ax2, 0.0, 1.0, "Adern (weisse Quadrate, Nummer im Quadrat)", [("Nr.", "Loch", "Netz", "Ader")] + rows[:half],
          [0, 0.03, 0.09, 0.25])
    table(ax2, 0.5, 1.0, " ", [("Nr.", "Loch", "Netz", "Ader")] + rows[half:], [0, 0.03, 0.09, 0.25])
    fig.text(0.03, 0.025,
             "R = Reihe (1 oben), S = Spalte (1 links). Bauteile stehend einlöten (ein Bein umbiegen), C1 und U2 liegend. "
             "Ring der Dioden (weisser Strich) = Kathode: D1 an Spalte 2, D2 an Reihe 2.\n"
             "Unter C1 und U2 stecken keine Bauteilbeine – dort laufen nur die Blankdrähte auf der Lötseite. "
             "Gestrichelte Kreise: Schraubenkopf M2,5, Bohrung Ø 2,7 mm, 5 mm vom Rand auf der Mittellinie.\n"
             "U2: Stifte wie beim 7805 angenommen (Reihe 8 = IN, 9 = GND, 10 = OUT). Aufdruck am Modul prüfen – ist die Reihenfolge anders, Modul nicht so einlöten.",
             fontsize=7.4, va="bottom")
    pdf.savefig(fig)
    fig.savefig(os.path.join(out_dir, "bestueckungsplan.png"), dpi=150)
    plt.close(fig)

    # ---- Blatt 2: Lötseite + Stückliste ----
    fig = plt.figure(figsize=(11.69, 8.27))
    fig.text(0.03, 0.965, "BMW CAN-Display · Sensorplatine A2 · Bestückungsplan", fontsize=12, weight="bold", va="top")
    fig.text(0.97, 0.965, "Blatt 2/2 · Lötseite", fontsize=10, ha="right", va="top")
    ax = fig.add_axes([0.03, 0.37, 0.94, 0.57])
    draw_board(ax, True, "Lötseite (gespiegelt, Spalte 1 ist rechts) – dicke Linien = Lötbrücke oder Blankdraht")
    ax2 = fig.add_axes([0.03, 0.09, 0.94, 0.29])
    ax2.axis("off")
    order = ["D1", "D2", "C1", "C2", "C3", "U2", "C4", "R1", "R2", "R3", "C5", "R4", "R5", "R6", "C6", "R7", "R8", "C7", "R9", "R10", "C8"]
    bom = []
    for ref in order:
        _, val, pins, _ = next(p for p in parts if p[0] == ref)
        bom.append((ref, val, "   ".join(f"R{r}/S{c} {NETNAME[n]}" for r, c, n in pins)))
    half = 11
    table(ax2, 0.0, 1.0, "Bauteile und ihre Löcher", [("Ref.", "Wert", "Beine (Loch und Netz)")] + bom[:half], [0, 0.04, 0.11], fs=6.6, dy=0.058)
    table(ax2, 0.5, 1.0, " ", [("Ref.", "Wert", "Beine (Loch und Netz)")] + bom[half:], [0, 0.04, 0.11], fs=6.6, dy=0.058)
    ax2.text(0.0, 0.20, "Farben der Netze", fontsize=9.5, weight="bold", transform=ax2.transAxes, va="top")
    for k, n in enumerate(NETCOL):
        ax2.text((k % 5) * 0.2, 0.11 - (k // 5) * 0.06, "● " + NETNAME[n], fontsize=6.6, color=NETCOL[n],
                 transform=ax2.transAxes, va="top")
    fig.text(0.03, 0.025,
             "Reihenfolge beim Löten: 1. Blankdrähte der langen Linien (Masse, +12 V geschützt) · 2. Widerstände und Kondensatoren · "
             "3. Dioden · 4. C1 und U2 · 5. Adern.\n"
             "Vor dem Anschliessen mit dem Multimeter prüfen: kein Durchgang zwischen +12 V geschützt, +5 V, 3,3 V und Masse. "
             "Das Loch R4/S22 bleibt frei (Abstand zwischen 3,3 V und Masse).",
             fontsize=7.4, va="bottom")
    pdf.savefig(fig)
    plt.close(fig)
print("geschrieben:", os.path.abspath(os.path.join(out_dir, "bestueckungsplan.pdf")))
