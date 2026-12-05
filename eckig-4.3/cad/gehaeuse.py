"""
Gehäuse für Waveshare ESP32-S3-Touch-LCD-4.3B (Board OHNE Original-Gehäuse) – CadQuery.

Masse aus den Waveshare-Massbildern:
  Glas/Modul 112,4 × 75,1 mm, Ecken R4, Gesamttiefe 18,0 ± 0,3 mm (inkl. Klemmenleiste)
  Glas + LCD-Modul bis Platine: 4,8 mm
  Aktive Fläche 95,54 × 54,36 mm, 8,43 mm vom linken und oberen Glasrand
  Platine 104 × 56 mm, mittig, ca. 3,1 mm unter der Glasoberkante
  Seitlich links: SD-Karte 17,45 / USB-C 33,5 / BOOT +11,1 / RESET +7,5 mm (ab Platinenoberkante)
  Klemmenleiste: erste Klemme 26,3 mm ab Platinenrand links, 16 Klemmen à 3,5 mm,
                 Kabeleinführung nach HINTEN, Schrauben von unten

Teile:
  gehaeuse   Rahmen mit Frontlippe, Blendschutz, Seitenfenster (SD/USB/BOOT/RESET),
             Kabelkanal unter der Klemmenleiste
  deckel     Rückdeckel: Niederhalter auf dem Modulrand, Kabelverschraubung, M4-Dome
  kugelkopf  17-mm-Kugel für Auto-Handyhalter

Koordinaten: x nach rechts, y nach oben (von vorne gesehen), Ursprung = Glasmitte,
z = 0 ist die Front, das Gehäuse wächst nach hinten (+z).

Bauen:  python gehaeuse.py   ->  export/*.stl und *.step
"""
import os

import cadquery as cq

# ======================= Board (Waveshare-Massbild) =======================
BOARD_W, BOARD_H, BOARD_R = 112.4, 75.1, 4.0
BOARD_D = 18.3             # 18,0 + Toleranz
MODULE_T = 4.8             # Glas + LCD bis Rückseite Modul (hier drücken die Niederhalter)
ACTIVE_W, ACTIVE_H = 95.54, 54.36
ACTIVE_LEFT, ACTIVE_TOP = 8.43, 8.43
PCB_W, PCB_H, PCB_TOP = 104.0, 56.0, 3.1
TERM_FIRST_FROM_PCB = 26.3  # Mitte erste Klemme ab Platinenrand links
TERM_PITCH, TERM_N = 3.5, 16

# ======================= Gehäuse =======================
CLEAR = 0.4                # Spiel rundum
WALL = 6.0                 # Wand links/rechts
WALL_TOP = 10.0            # Wand oben (Schrauben)
# Wo werden die Adern in die Klemmen gesteckt?
#   "hinten": Einführung nach hinten (Standard laut Board) -> Kabel direkt zur Verschraubung, kein Kanal
#   "unten":  Einführung nach unten -> 14-mm-Kabelkanal unter der Klemmenleiste
TERMINAL_ENTRY = "hinten"
CABLE_SPACE = 14.0 if TERMINAL_ENTRY == "unten" else 0.0
WALL_BOTTOM = CABLE_SPACE + (4.0 if CABLE_SPACE else 10.0)
LIP = 2.0                  # Frontlippe
WINDOW_MARGIN = 0.6        # Fenster etwas grösser als die aktive Fläche
BACK_SPACE = 20.0          # Platz hinter der Klemmenleiste: Adern, Biegeradius, Gegenmutter der Verschraubung
R_OUT = 8.0
HOOD, HOOD_DEPTH, HOOD_T = True, 16.0, 2.0

# Seitenfenster links für SD-Karte, USB-C, BOOT, RESET
SIDE_SLOT = True
SIDE_SLOT_Z = (MODULE_T + 0.4, MODULE_T + 7.0)   # ab Glasvorderseite (Bauteile auf der Platinenrückseite)

# Verschraubung Deckel -> Gehäuse: "einsatz" (M3-Einschmelzmutter) oder "schraube" (Kunststoff-Schneidschraube)
SCREW_MODE = "einsatz"
SCREW_X = 42.0
M3_INSERT_D, M3_INSERT_L = 4.0, 6.0
M3_PILOT_D, M3_PILOT_L = 3.2, 6.0
PILOT_D, PILOT_L = 2.5, 12.0
M3_CLEAR = 3.4
LEAD = 0.6

# Deckel
LID_T = 3.0
FOAM, PRESS = 1.5, 0.5      # Moosgummi auf den Niederhaltern, wird 0,5 mm gedrückt
M4_INSERT_D, M4_INSERT_L, M4_PILOT_D = 5.6, 6.0, 4.4
MOUNT_SPACING = 30.0
# Kabelverschraubung M20×1,5 mit Zweifach-Dichteinsatz: Hauptkabel (Strom/CAN) + Sensorkabel
GLAND_D = 20.5
GLAND_NUT = 26.0            # Schlüsselweite/Durchmesser der Gegenmutter innen (Platz einplanen)

# Innen am Deckel: ADS1115-Modul HW-198B (oben links) + Lochrasterplatine mit 5-V-Modul,
# Teilern und Filtern (oben rechts)
SENSOR_BOARD = True
# ADS1115-Modul HW-198B: 28,2 × 17,9 mm, 2 Löcher Ø 3 an der Längskante gegenüber der Stiftleiste.
# Lochlage aus Händlerfoto geschätzt – vor dem Druck mit Schieblehre nachmessen und hier eintragen!
MOD_W, MOD_H = 28.2, 17.9
MOD_HOLE_SPACING = 23.0     # Mitte–Mitte der 2 Löcher
MOD_HOLE_EDGE = 2.6         # Lochmitte bis Längskante (Seite ohne Stiftleiste)
MOD_CENTER = (-36.0, 22.0)  # Modulmitte (x, y); Stiftleiste zeigt nach unten (Richtung Verschraubung)
MOD_BOSS_H = 6.0            # Abstand Modul – Deckel (Platz für Lötstellen der Stiftleiste)
M2_INSERT_D, M2_INSERT_L = 3.2, 4.0     # M2-Einschmelzmutter: M2 im Ø-3-Loch gibt ±0,5 mm Spiel
# Lochrasterplatine für 5-V-Modul (DC/DC), Schutzbeschaltung, Teiler, Filter
SB_W, SB_H = 70.0, 28.0     # Grösse der Lochrasterplatine (27 × 11 Löcher, siehe docs/bestueckungsplan.pdf)
SB_HOLES = 60.0             # Abstand der 2 Befestigungslöcher (Mittellinie, je 5 mm vom Rand)
SB_CENTER = (16.0, 18.5)    # Platinenmitte – rechts neben dem ADS1115-Modul, frei von den Niederhaltern
SB_BOSS_H = 9.0             # Abstand Platine – Deckel: höher als die M4-Dome (8 mm), die Platine liegt darüber
M25_INSERT_D, M25_INSERT_L = 3.5, 5.0   # M2,5-Einschmelzmutter

# ======================= abgeleitete Grössen =======================
IN_W, IN_H = BOARD_W + 2 * CLEAR, BOARD_H + 2 * CLEAR
OUT_W = IN_W + 2 * WALL
OUT_H = IN_H + WALL_TOP + WALL_BOTTOM
CY = (WALL_BOTTOM - WALL_TOP) / 2      # Mitte Aussenkontur relativ zur Glasmitte (nach unten verschoben)
DEPTH = LIP + BOARD_D + BACK_SPACE
GL, GR, GT, GB = -BOARD_W / 2, BOARD_W / 2, BOARD_H / 2, -BOARD_H / 2   # Glaskanten

def from_left(mm):
    return GL + mm

def from_top(mm):
    return GT - mm

# Klemmenleiste (x-Bereich) und Kabelkanal
TERM_X0 = from_left((BOARD_W - PCB_W) / 2 + TERM_FIRST_FROM_PCB) - 3.0
TERM_X1 = TERM_X0 + 3.0 + (TERM_N - 1) * TERM_PITCH + 3.0
CH_X0, CH_X1 = TERM_X0 - 3.0, TERM_X1 + 3.0
CH_Y0, CH_Y1 = -IN_H / 2 - CABLE_SPACE, -IN_H / 2

SCREWS = [(sx * SCREW_X, IN_H / 2 + WALL_TOP / 2) for sx in (-1, 1)] + \
         [(sx * SCREW_X, -IN_H / 2 - WALL_BOTTOM / 2) for sx in (-1, 1)]


def rrect(w, h, r):
    return cq.Workplane("XY").rect(w, h).extrude(1).edges("|Z").fillet(r).faces("<Z").wires().toPending()


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def gehaeuse():
    body = cq.Workplane("XY").center(0, -CY).rect(OUT_W, OUT_H).extrude(DEPTH).edges("|Z").fillet(R_OUT)
    # Innenraum mit R4-Ecken wie das Glas
    cav = cq.Workplane("XY").workplane(offset=LIP).rect(IN_W, IN_H).extrude(DEPTH).edges("|Z").fillet(BOARD_R + CLEAR)
    body = body.cut(cav)
    # Sichtfenster = aktive Fläche + Rand
    win_cx = from_left(ACTIVE_LEFT + ACTIVE_W / 2)
    win_cy = from_top(ACTIVE_TOP + ACTIVE_H / 2)
    ww, wh = ACTIVE_W + 2 * WINDOW_MARGIN, ACTIVE_H + 2 * WINDOW_MARGIN
    win = cq.Workplane("XY").center(win_cx, win_cy).rect(ww, wh).extrude(LIP).edges("|Z").fillet(1.5)
    body = body.cut(win)
    body = body.faces("<Z").edges(cq.selectors.BoxSelector((win_cx - ww, win_cy - wh, -0.1), (win_cx + ww, win_cy + wh, 0.1))).chamfer(1.2)

    # Kabelkanal unter der Klemmenleiste (nur hinter dem Modul)
    if CABLE_SPACE > 0:
        body = body.cut(box(CH_X0, CH_X1, CH_Y0, CH_Y1 + 0.1, LIP + MODULE_T, DEPTH).edges("|Z").fillet(2.0))

    # Seitenfenster links: SD (17,45), USB (33,5), BOOT (+11,1), RESET (+7,5) ab Platinenoberkante
    if SIDE_SLOT:
        y_top = from_top(PCB_TOP + 17.45 - 7.5)
        y_bot = from_top(PCB_TOP + 33.5 + 11.1 + 7.5 + 4.0)
        z0, z1 = LIP + SIDE_SLOT_Z[0], LIP + SIDE_SLOT_Z[1]
        body = body.cut(box(-OUT_W / 2 - 1, -IN_W / 2 + 0.1, y_bot, y_top, z0, z1))

    # Schraublöcher hinten (mit Pilotloch und Einführfase)
    for x, y in SCREWS:
        if SCREW_MODE == "schraube":
            body = body.cut(cq.Workplane("XY").workplane(offset=DEPTH - PILOT_L).center(x, y).circle(PILOT_D / 2).extrude(PILOT_L))
            lead_d = PILOT_D
        else:
            body = body.cut(cq.Workplane("XY").workplane(offset=DEPTH - M3_INSERT_L).center(x, y).circle(M3_INSERT_D / 2).extrude(M3_INSERT_L))
            body = body.cut(cq.Workplane("XY").workplane(offset=DEPTH - M3_INSERT_L - M3_PILOT_L).center(x, y).circle(M3_PILOT_D / 2).extrude(M3_PILOT_L))
            lead_d = M3_INSERT_D
        body = body.cut(
            cq.Workplane("XY").workplane(offset=DEPTH - LEAD).center(x, y).circle(lead_d / 2).workplane(offset=LEAD).circle(lead_d / 2 + LEAD).loft()
        )

    # Blendschutz oben
    if HOOD:
        top_y = IN_H / 2 + WALL_TOP
        hood = (
            cq.Workplane("XZ").workplane(offset=-top_y)
            .polyline([(-OUT_W / 2 + R_OUT, 0), (OUT_W / 2 - R_OUT, 0), (OUT_W / 2 - R_OUT - 6, -HOOD_DEPTH), (-OUT_W / 2 + R_OUT + 6, -HOOD_DEPTH)])
            .close().extrude(HOOD_T)
        )
        body = body.union(hood)
    return body


def deckel():
    # z = 0 Innenseite (liegt am Gehäuse an), +z aussen. Drucken: Aussenseite unten.
    lid = cq.Workplane("XY").center(0, -CY).rect(OUT_W, OUT_H).extrude(LID_T).edges("|Z").fillet(R_OUT)
    lid = lid.faces(">Z").edges().fillet(1.0)

    # Niederhalter drücken auf die Modulrückseite – nur dort, wo keine Platine/Klemmen/Flexkabel sind
    z_end = -(DEPTH - (LIP + MODULE_T) - FOAM + PRESS)
    pcb_x0, pcb_x1 = -PCB_W / 2, PCB_W / 2
    pcb_y1 = from_top(PCB_TOP)
    pcb_y0 = pcb_y1 - PCB_H
    holders = [
        # obere Ecken: L-Winkel im 3,1-mm-Rand über der Platine und im 4,2-mm-Rand daneben
        box(GL + 0.6, pcb_x0 - 0.6, pcb_y1 - 10, GT - 0.4, z_end, 0),
        box(GL + 0.6, GL + 12, pcb_y1 + 0.4, GT - 0.4, z_end, 0),
        box(pcb_x1 + 0.6, GR - 0.6, pcb_y1 - 10, GT - 0.4, z_end, 0),
        box(GR - 12, GR - 0.6, pcb_y1 + 0.4, GT - 0.4, z_end, 0),
        # unten rechts: freie Fläche neben der Klemmenleiste
        box(TERM_X1 + 3.0, GR - 0.6, GB + 0.6, pcb_y0 - 0.6, z_end, 0),
        # unten links: schmaler Rand neben dem Touch-Flexkabel
        box(GL + 0.6, pcb_x0 - 0.6, GB + 0.6, pcb_y0 - 0.6, z_end, 0),
    ]
    for h in holders:
        lid = lid.union(h)

    # M4-Dome für den Kugelkopf (Mutter von innen, Pilotloch bis aussen)
    for sx in (-1, 1):
        x = sx * MOUNT_SPACING / 2
        lid = lid.union(cq.Workplane("XY").center(x, 0).circle(5.0).extrude(-8))
        lid = lid.cut(cq.Workplane("XY").workplane(offset=-8).center(x, 0).circle(M4_INSERT_D / 2).extrude(M4_INSERT_L))
        lid = lid.cut(cq.Workplane("XY").workplane(offset=-8 + M4_INSERT_L).center(x, 0).circle(M4_PILOT_D / 2).extrude(8 - M4_INSERT_L + LID_T))
        lid = lid.cut(cq.Workplane("XY").workplane(offset=-8).center(x, 0).circle(M4_INSERT_D / 2 + LEAD).workplane(offset=LEAD).circle(M4_INSERT_D / 2).loft())

    # Senkbohrungen M3
    for x, y in SCREWS:
        lid = lid.cut(cq.Workplane("XY").center(x, y).circle(M3_CLEAR / 2).extrude(LID_T))
        lid = lid.cut(cq.Workplane("XY").workplane(offset=LID_T - 1.8).center(x, y).circle(3.2).extrude(1.8))

    # Lüftungsschlitze
    for i in range(6):
        y = -12 + i * 6
        for x in (-33, 33):
            lid = lid.cut(cq.Workplane("XY").center(x, y).slot2D(20, 2.6).extrude(LID_T))

    # Kabelverschraubung M20 hinter der Klemmenleiste; so hoch, dass die Gegenmutter innen
    # nicht an die untere Gehäusewand stösst
    gx = (TERM_X0 + TERM_X1) / 2
    gy = (CH_Y0 + CH_Y1) / 2 if CABLE_SPACE > 0 else -IN_H / 2 + GLAND_NUT / 2 + 0.5
    lid = lid.cut(cq.Workplane("XY").center(gx, gy).circle(GLAND_D / 2).extrude(LID_T))

    if SENSOR_BOARD:
        # Dome für die Lochrasterplatine, M2,5-Einschmelzmuttern von innen
        cx, cy = SB_CENTER
        for sx in (-1, 1):
            x = cx + sx * SB_HOLES / 2
            lid = lid.union(cq.Workplane("XY").center(x, cy).circle(3.5).extrude(-SB_BOSS_H))
            lid = lid.cut(cq.Workplane("XY").workplane(offset=-SB_BOSS_H).center(x, cy).circle(M25_INSERT_D / 2).extrude(M25_INSERT_L))
        # Dome für das ADS1115-Modul, M2-Einschmelzmuttern; Löcher an der oberen Längskante
        mx, my = MOD_CENTER
        hy = my + MOD_H / 2 - MOD_HOLE_EDGE
        for sx in (-1, 1):
            x = mx + sx * MOD_HOLE_SPACING / 2
            lid = lid.union(cq.Workplane("XY").center(x, hy).circle(3.0).extrude(-MOD_BOSS_H))
            lid = lid.cut(cq.Workplane("XY").workplane(offset=-MOD_BOSS_H).center(x, hy).circle(M2_INSERT_D / 2).extrude(M2_INSERT_L))
            lid = lid.cut(cq.Workplane("XY").workplane(offset=-MOD_BOSS_H).center(x, hy)
                          .circle(M2_INSERT_D / 2 + LEAD).workplane(offset=LEAD).circle(M2_INSERT_D / 2).loft())
    return lid


def kugelkopf():
    plate = cq.Workplane("XY").rect(MOUNT_SPACING + 16, 16).extrude(4).edges("|Z").fillet(3)
    for sx in (-1, 1):
        plate = plate.cut(cq.Workplane("XY").center(sx * MOUNT_SPACING / 2, 0).circle(4.4 / 2).extrude(4))
        plate = plate.cut(cq.Workplane("XY").workplane(offset=2.2).center(sx * MOUNT_SPACING / 2, 0).circle(4.0).extrude(1.8))
    stem = cq.Workplane("XY").workplane(offset=4).circle(5).extrude(9)
    ball = cq.Workplane("XY").sphere(8.5).translate((0, 0, 4 + 9 + 7))
    return plate.union(stem).union(ball)


if __name__ == "__main__":
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "export")
    os.makedirs(out, exist_ok=True)
    for name, part in {"gehaeuse": gehaeuse(), "deckel": deckel(), "kugelkopf": kugelkopf()}.items():
        cq.exporters.export(part, os.path.join(out, f"{name}.stl"), tolerance=0.02, angularTolerance=0.1)
        cq.exporters.export(part, os.path.join(out, f"{name}.step"))
        bb = part.val().BoundingBox()
        print(f"{name}: {bb.xlen:.1f} × {bb.ylen:.1f} × {bb.zlen:.1f} mm")
    print(f"Klemmen x {TERM_X0:.1f}..{TERM_X1:.1f}")
