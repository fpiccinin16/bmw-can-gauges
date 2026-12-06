"""
Halter für das Waveshare ESP32-S3-Touch-LCD-2.1 an einer Lüftungsdüse des BMW F20 – CadQuery.

VARIANTE = "flach" (Standard, 6.12.2026): nur Display + USB-C (Betrieb über MHD-WLAN), Gehäuse so flach wie
möglich, Lüftungsclip direkt am Deckel mit festem Winkel zum Fahrer (YAW). Display rechts vom Fahrer
(mittlere Düse) -> Display dreht sich nach links. Teile: gehaeuse_flach, deckel_flach.
VARIANTE = "gopro": frühere Bauform mit Platz für CAN-Modul/DC-DC, GoPro-Gelenk und separatem Clip.

Masse aus dem Waveshare-Massbild (Flat Touch Panel Version, Rückseite):
  Glas Ø 75,00 ± 0,1 · aktive Fläche Ø 53,28 · Platine Ø 66,00 (konzentrisch)
  4 Befestigungslöcher ΦM2 (Gewinde im Board): oben 20,36 mm und unten 61,06 mm unter der Platinenoberkante
  -> Abstand oben–unten 40,70 mm (aus Massbild). Seitliche Lage aus dem Bild abgeleitet (± 0,5 mm).
  Stecker am Platinenrand, Öffnung nach aussen: 12-pol. Stecker oben links, I2C + UART rechts,
  USB-C unten links und unten rechts (schräg), BOOT/RST/Schalter links.
Nicht im Massbild: Abstand Glasvorderseite – Platinenrückseite (PCB_BACK) -> nachmessen!

Teile:
  gehaeuse        Rundes Gehäuse mit Frontlippe, Sonnenblende, 3 Laschen aussen für die Deckelschrauben
                  und einer Tasche für den Stecker am 12-pol. Anschluss
  deckel          Rückdeckel: 4 Pfosten, an die das Board mit M2 geschraubt wird; Dome für die
                  Lochrasterplatine (DC/DC, Schutz, SN65HVD230), Kabelverschraubung M12 (PG7),
                  2 × M4-Einschmelzmutter für den Adapter
  gopro_adapter   Wird auf den Deckel geschraubt; 2 Finger nach GoPro-Mass (M5-Schraube)
  lueftungsclip   Klemmt auf eine Lamelle der Lüftungsdüse; 3 Finger nach GoPro-Mass
                  -> Display lässt sich um die Schraube neigen; Drehung zum Fahrer über YAW

Montage: Board an den Deckel schrauben, Stecker einstecken, Deckel mit Board von hinten ins Gehäuse.
Das Glas liegt über einem 1-mm-Moosgummiring an der Frontlippe.

Koordinaten: x nach rechts, y nach oben VON HINTEN gesehen (wie das Waveshare-Massbild der Rückseite),
Ursprung = Glasmitte, z = 0 ist die Front, das Gehäuse wächst nach hinten (+z).
Von vorne gesehen liegt der 12-pol. Stecker also oben rechts.

Bauen:  python halter.py   ->  export/*.stl und *.step
"""
import math
import os

import cadquery as cq

VARIANTE = "flach"    # "flach" oder "gopro" (siehe oben)

# ======================= Board (Waveshare-Massbild) =======================
BOARD_D = 75.0        # Glas
ACTIVE_D = 53.28      # aktive Fläche
PCB_D = 66.0
PCB_BACK = 10.8       # Glasvorderseite bis Oberkante der Messing-Gewindebuchse am Befestigungsloch (gemessen 3.12.2026: 10,78 mm)
COMP_H = 5.0          # höchstes Bauteil auf der Platinenrückseite (USB-C, Stecker, SD) – nachmessen
# Befestigungslöcher (x, y) relativ zur Glasmitte. y aus dem Massbild (Platinenoberkante bei +33,0),
# x aus dem Bild abgeleitet – Lochabstände vor dem Druck mit der Schieblehre prüfen.
HOLE_TOP_Y = 33.0 - 20.36
HOLE_BOT_Y = 33.0 - 61.06
HOLE_TOP_X = 29.95    # Abstand obere Löcher 59,9 mm (gemessen 3.12.2026, Schieblehre)
HOLE_BOT_X = 18.25    # Abstand untere Löcher 36,5 mm (gemessen 3.12.2026; seitlich gemessen 42,2 mm)
BOARD_HOLES = [(-HOLE_TOP_X, HOLE_TOP_Y), (HOLE_TOP_X, HOLE_TOP_Y), (-HOLE_BOT_X, HOLE_BOT_Y), (HOLE_BOT_X, HOLE_BOT_Y)]

# ======================= Gehäuse =======================
CLEAR = 0.4           # Spiel rundum
WALL = 2.5
LIP = 2.0             # Frontlippe
WINDOW_D = ACTIVE_D + 1.0
GASKET = 0.5          # Moosgummiring 1 mm zwischen Glas und Lippe, gedrückt auf 0,5 mm
BACK_SPACE = 6.5 if VARIANTE == "flach" else 17.2   # flach: höchstes Bauteil (COMP_H 5) + 1,5 mm Luft.
# Buchsen-Oberkante bis Deckel-Innenseite = Länge der Pfosten. 17,2 hält die Gehäusetiefe
                      # wie beim ersten Testdruck (30,5 mm) -> nur der Deckel muss neu gedruckt werden
HOOD = True           # Sonnenblende oben
HOOD_ANGLE, HOOD_DEPTH, HOOD_T = 150.0, 10.0, 2.0
# Deckelschrauben sitzen in 3 Laschen AUSSEN am Gehäuse, damit Board + Deckel von hinten hineinpassen
BOSS_ANGLES = (30.0, 195.0, 325.0)   # Grad, 0 = rechts, 90 = oben (215 -> 195, Platz für das USB-Fenster)
BOSS_D = 8.0
M25_SCREW_INSERT_D, M25_SCREW_INSERT_L = 3.5, 5.0
M25_CLEAR, M25_HEAD_D = 2.8, 5.2
LEAD = 0.5
# Taschen in der Wand für Stecker am Platinenrand: (Winkel, Breite). Der Stecker ragt über den
# Platinenrand hinaus; die Tasche läuft bis hinten durch, damit er beim Einschieben durchpasst.
#   139° = 12-pol. Stecker (GND, VBus 5 V, 3V3, TXD 43, RXD 44 – alles für Strom und CAN)
#   -5°  = UART-Stecker rechts (nur nötig, wenn er statt des 12-pol. Steckers benutzt wird)
POCKETS = []          # Tasche für den 12-pol. Stecker entfällt (Testdruck 3.12.2026: nicht nötig)
# Fenster in der Wand für den USB-C-Stecker (Buchse «USB» = nativer USB, zum Flashen und für 5 V beim Testen).
# Lage aus dem Foto abgeleitet (von hinten gesehen unten links, ca. 222°) – grosszügig, beim Probesitz prüfen.
USB_FENSTER = True
USB_ANGLE, USB_W = 222.0, 18.0   # 6.12.2026: 16 -> 18 mm       # Winkel der Buchse, Fensterbreite (USB-C-Stecker ca. 12,5 × 7 mm)
USB_Z0, USB_Z1 = 3.0, 16.0   # 6.12.2026: vorne 6 -> 3 mm (Stecker stand vorne an); hinten bis 2,2 mm vor den Deckel           # Fensterhöhe ab Glasvorderseite (Buchse sitzt hinter der Platine)
POCKET_DEPTH = 5.5    # wie weit die Tasche über die Bohrung hinausgeht

# ======================= Deckel =======================
LID_T = 3.0
POST_D = 7.0
M2_CLEAR, M2_HEAD_D, M2_GRIP = 2.4, 4.4, 6.0   # Schraube M2 × 8: Kopf versenkt im Pfosten, 6 mm Klemmlänge vorne
# Module direkt im Deckel (keine Lochrasterplatine): Schnapp-Halter, Stiftseite offen (zeigt nach unten zur
# Kabelverschraubung). Masse gemessen 3.12.2026: (Breite x entlang Stiftreihe, Länge y)
PERFBOARD = False
CAN_MOD = dict(w=15.8, l=14.1, c=(-10.5, 17.0), name="CAN WCMCU-230")      # SN65HVD230-Modul
DCDC_MOD = dict(w=13.7, l=21.3, c=(10.0, 16.5), name="DC/DC 5 V")         # 7805-Ersatz, liegend, eingeschnappt
MOD_PCB_T = 1.6       # Platinendicke der Module
MOD_RAIL_H = 2.5      # Auflageleisten (Platz für Lötstellen unten)
MOD_CLEAR = 0.3
SNAP_T, SNAP_LEN, SNAP_LIP = 1.6, 6.0, 0.6
ELKO_HALTER = False   # Sättel für den Elko C1 – nicht gewünscht (3.12.2026)
C1_D, C1_L, C1_C = 10.0, 16.0, (0.0, -8.0)   # Elko 470 µF liegend zwischen den M4-Domen
PERF_W, PERF_H = 40.0, 30.0          # Lochrasterplatine
PERF_HOLE_INSET = 2.5                # Lochmitte ab Platinenrand
PERF_CENTER = (0.0, 14.0)
PERF_BOSS_H = 5.0
M25_INSERT_D, M25_INSERT_L = 3.5, 5.0
GLAND_D, GLAND_Y = 12.5, -27.0       # Kabelverschraubung M12×1,5 (PG7), Kabel 3–6,5 mm
MOUNT_SPACING, MOUNT_Y = 30.0, -8.0  # Adapter-Verschraubung, Lochabstand wie beim E90-Kugelkopf
M4_INSERT_D, M4_INSERT_L, M4_PILOT_D = 5.6, 6.0, 4.4
M4_BOSS_D, M4_BOSS_H = 10.0, 6.0

# ======================= GoPro-Gelenk =======================
FINGER_T, FINGER_GAP = 3.0, 3.2      # GoPro-Mass
FINGER_W, FINGER_L = 15.0, 17.0      # Breite und Länge (Lochmitte = FINGER_L - FINGER_W / 2, 2 mm Luft zur Gegenseite)
PIVOT_D = 5.3                        # M5

# ======================= Lüftungsclip (F20 – an der eigenen Düse messen) =======================
SLAT_T = 2.5          # Dicke der Lamelle, auf die geklemmt wird
CLIP_L = 20.0         # wie tief die Klemme zwischen die Lamellen greift
CLIP_W = 14.0
JAW_T = 2.4
SUPPORT_L = 18.0      # Stütze nach unten gegen die Düse (0 = ohne)
YAW = -15.0           # Drehung zum Fahrer in Grad. Display rechts vom Fahrer -> nach links drehen (negativ).
                      # Falls falsch herum: Vorzeichen umdrehen.
CLIP_Y = 0.0          # Höhe des Clips am Deckel (0 = Displaymitte), flache Variante

# ======================= abgeleitet =======================
R_IN = (BOARD_D + 2 * CLEAR) / 2
R_OUT = R_IN + WALL
GLASS_Z = LIP + GASKET                         # Glasvorderseite
PCB_Z = GLASS_Z + PCB_BACK                     # Platinenrückseite = Vorderkante der Pfosten
DEPTH = PCB_Z + BACK_SPACE                     # Deckel-Innenseite
BOSS_R = R_IN + 3.2                            # Laschenachse ausserhalb der Bohrung
R_POCKET = R_IN + POCKET_DEPTH


def zcyl(r, z0, z1, x=0.0, y=0.0):
    return cq.Workplane("XY").workplane(offset=z0).center(x, y).circle(r).extrude(z1 - z0)


def boss_xy(a, r=None):
    r = BOSS_R if r is None else r
    return r * math.cos(math.radians(a)), r * math.sin(math.radians(a))


def radial_box(a, w, r0, r1, z0, z1, fillet=0.0):
    """Quader quer zur Achse, radial von r0 bis r1, Breite w, um Winkel a gedreht."""
    b = cq.Workplane("XY").workplane(offset=z0).center((r0 + r1) / 2, 0).rect(r1 - r0, w).extrude(z1 - z0)
    if fillet:
        b = b.edges("|Z").fillet(fillet)
    return b.rotate((0, 0, 0), (0, 0, 1), a)


def outline(z0, z1, pockets=True):
    """Kreis plus 3 Laschen (plus Ausbuchtungen für die Taschen)."""
    s = zcyl(R_OUT, z0, z1)
    for a in BOSS_ANGLES:
        x, y = boss_xy(a)
        s = s.union(zcyl(BOSS_D / 2, z0, z1, x, y))
        s = s.union(cq.Workplane("XY").workplane(offset=z0).polyline([
            boss_xy(a - 9, R_OUT - 0.5), boss_xy(a - 4.5, BOSS_R), boss_xy(a + 4.5, BOSS_R), boss_xy(a + 9, R_OUT - 0.5)]).close().extrude(z1 - z0))
    if pockets:
        for a, w in POCKETS:
            s = s.union(radial_box(a, w + 2 * WALL, R_IN, R_POCKET + WALL, z0, z1, fillet=3.0))
    return s


def zbox(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").workplane(offset=z0).center((x0 + x1) / 2, (y0 + y1) / 2).rect(x1 - x0, y1 - y0).extrude(z1 - z0)


def modul_halter(m):
    """Schnapp-Halter für ein Modul am Deckel. Wächst vom Deckel (z = DEPTH) nach vorne (-z).
    Zwei Auflageleisten, je eine Schnappzunge links und rechts, Anschlag hinten; Stiftseite (-y) offen."""
    cx, cy = m["c"]
    hw, hl = m["w"] / 2 + MOD_CLEAR, m["l"] / 2 + MOD_CLEAR
    z_mod = DEPTH - MOD_RAIL_H                       # Unterseite Modul
    z_top = z_mod - MOD_PCB_T - 0.15                 # Unterkante der Rastnase
    h = None
    # Auflageleisten an beiden Längsseiten (2 mm breit, unter dem Platinenrand)
    for sx in (-1, 1):
        x_in = cx + sx * (hw - 2.0)
        r = zbox(min(x_in, cx + sx * hw), max(x_in, cx + sx * hw), cy - hl, cy + hl, z_mod, DEPTH)
        h = r if h is None else h.union(r)
    # Anschlag hinten (+y), gleiche Höhe wie die Zungen
    h = h.union(zbox(cx - hw, cx + hw, cy + hl, cy + hl + SNAP_T, z_top - 1.0, DEPTH))
    # Schnappzungen links/rechts mit Rastnase und Einführschräge
    for sx in (-1, 1):
        xw0 = cx + sx * hw
        xw1 = xw0 + sx * SNAP_T
        h = h.union(zbox(min(xw0, xw1), max(xw0, xw1), cy - SNAP_LEN / 2, cy + SNAP_LEN / 2, z_top - 1.0, DEPTH))
        nase = (cq.Workplane("XZ").polyline([(xw0, z_top), (xw0 - sx * SNAP_LIP, z_top), (xw0, z_top - 1.0)]).close()
                .extrude(SNAP_LEN / 2, both=True).translate((0, cy, 0)))
        h = h.union(nase)
        # Schlitz hinter der Zunge im Deckelboden ist nicht nötig: die Zunge ist frei stehend (nur unten angebunden)
    return h


def elko_halter():
    """Zwei Schnapp-Sättel für den liegenden Elko C1 (Achse entlang x)."""
    cx, cy = C1_C
    r = C1_D / 2 + 0.2
    zc = DEPTH - 1.0 - r                             # Elko-Achse, 1 mm über dem Deckel
    h = None
    for sx in (-1, 1):
        x = cx + sx * (C1_L / 2 - 3.5)
        sattel = zbox(x - 1.5, x + 1.5, cy - r - 2.0, cy + r + 2.0, zc - 2.0, DEPTH)
        sattel = sattel.cut(cq.Workplane("YZ").workplane(offset=x - 2).center(cy, zc).circle(r).extrude(4))
        h = sattel if h is None else h.union(sattel)
    return h


# --------------------------------------------------------------------------- Gehäuse
def gehaeuse():
    body = zcyl(R_OUT, 0, DEPTH)
    try:
        body = body.faces("<Z").edges().fillet(1.0)
    except Exception:
        pass
    # Laschen und Ausbuchtungen erst hinter der Front, damit die Vorderansicht rund bleibt
    body = body.union(outline(2.0, DEPTH))
    body = body.cut(zcyl(R_IN, LIP, DEPTH))
    # Fenster mit Fase vorne
    body = body.cut(zcyl(WINDOW_D / 2, 0, LIP))
    body = body.cut(cq.Workplane("XY").add(cq.Solid.makeCone(WINDOW_D / 2 + 0.8, WINDOW_D / 2, 0.8, cq.Vector(0, 0, 0), cq.Vector(0, 0, 1))))
    # Taschen für Stecker: ab 1 mm vor der Platinenrückseite bis hinten offen
    for a, w in POCKETS:
        body = body.cut(radial_box(a, w, R_IN - 1, R_POCKET, PCB_Z - 1.0, DEPTH + 1, fillet=2.0))
    # Fenster für den USB-C-Stecker
    if USB_FENSTER:
        body = body.cut(radial_box(USB_ANGLE, USB_W, R_IN - 1.0, R_OUT + 3.0, GLASS_Z + USB_Z0, min(GLASS_Z + USB_Z1, DEPTH - 2.2), fillet=2.0))
    # Einschmelzmuttern M2,5 in den Laschen (von hinten)
    for a in BOSS_ANGLES:
        x, y = boss_xy(a)
        body = body.cut(zcyl(M25_SCREW_INSERT_D / 2, DEPTH - M25_SCREW_INSERT_L, DEPTH, x, y))
        body = body.cut(zcyl(2.1 / 2, DEPTH - M25_SCREW_INSERT_L - 4, DEPTH - M25_SCREW_INSERT_L, x, y))
        body = body.cut(cq.Workplane("XY").add(cq.Solid.makeCone(M25_SCREW_INSERT_D / 2, M25_SCREW_INSERT_D / 2 + LEAD, LEAD,
                                                                 cq.Vector(x, y, DEPTH - LEAD), cq.Vector(0, 0, 1))))
    # Sonnenblende oben
    if HOOD:
        a0 = 90 - HOOD_ANGLE / 2
        ring = zcyl(R_OUT, -HOOD_DEPTH, 0.5).cut(zcyl(R_OUT - HOOD_T, -HOOD_DEPTH, 0.5))
        wedge = (cq.Workplane("XY").workplane(offset=-HOOD_DEPTH)
                 .moveTo(0, 0)
                 .lineTo((R_OUT + 5) * math.cos(math.radians(a0)), (R_OUT + 5) * math.sin(math.radians(a0)))
                 .threePointArc((0, R_OUT + 5),
                                ((R_OUT + 5) * math.cos(math.radians(a0 + HOOD_ANGLE)), (R_OUT + 5) * math.sin(math.radians(a0 + HOOD_ANGLE))))
                 .close().extrude(HOOD_DEPTH + 0.5))
        body = body.union(ring.intersect(wedge))
    return body


# --------------------------------------------------------------------------- Deckel
def deckel():
    lid = outline(DEPTH, DEPTH + LID_T)
    try:
        lid = lid.faces(">Z").edges().fillet(0.8)
    except Exception:
        pass
    # Senkbohrungen M2,5 in den Laschen
    for a in BOSS_ANGLES:
        x, y = boss_xy(a)
        lid = lid.cut(zcyl(M25_CLEAR / 2, DEPTH, DEPTH + LID_T, x, y))
        lid = lid.cut(cq.Workplane("XY").add(cq.Solid.makeCone(M25_CLEAR / 2, M25_HEAD_D / 2, (M25_HEAD_D - M25_CLEAR) / 2,
                                                               cq.Vector(x, y, DEPTH + LID_T - (M25_HEAD_D - M25_CLEAR) / 2),
                                                               cq.Vector(0, 0, 1))))
    # Zentrierring, greift 2 mm ins Gehäuse (an den Taschen unterbrochen ist nicht nötig: Ring liegt innerhalb R_IN)
    lid = lid.union(zcyl(R_IN - 0.25, DEPTH - 2, DEPTH).cut(zcyl(R_IN - 2.0, DEPTH - 2, DEPTH)))
    # Pfosten für das Board: M2-Schraube von hinten, Kopf versenkt, 6 mm Klemmlänge vorne
    for x, y in BOARD_HOLES:
        # Das Loch direkt neben der USB-Buchse bekommt keinen Pfosten, sonst stösst der USB-Stecker daran.
        # Das Board hält mit den drei übrigen Schrauben.
        if USB_FENSTER and abs(((math.degrees(math.atan2(y, x)) - USB_ANGLE + 180) % 360) - 180) < 25:
            continue
        lid = lid.union(zcyl(POST_D / 2, PCB_Z, DEPTH, x, y))
        lid = lid.cut(zcyl(M2_CLEAR / 2, PCB_Z, DEPTH + LID_T, x, y))
        lid = lid.cut(zcyl(M2_HEAD_D / 2, PCB_Z + M2_GRIP, DEPTH + LID_T, x, y))
    if PERFBOARD:
        # Dome Lochrasterplatine (zeigen nach vorne, ins Gehäuse)
        px, py = PERF_CENTER
        for sx in (-1, 1):
            for sy in (-1, 1):
                x = px + sx * (PERF_W / 2 - PERF_HOLE_INSET)
                y = py + sy * (PERF_H / 2 - PERF_HOLE_INSET)
                lid = lid.union(zcyl(3.5, DEPTH - PERF_BOSS_H, DEPTH, x, y))
                lid = lid.cut(zcyl(M25_INSERT_D / 2, DEPTH - PERF_BOSS_H, DEPTH - PERF_BOSS_H + M25_INSERT_L, x, y))
    elif VARIANTE != "flach":
        # CAN-Modul und DC/DC je in einem Schnapp-Halter, Stiftseite zeigt nach -y (zur Kabelverschraubung)
        for m in (CAN_MOD, DCDC_MOD):
            lid = lid.union(modul_halter(m))
        if ELKO_HALTER:
            lid = lid.union(elko_halter())
    if VARIANTE == "flach":
        return lid.union(clip_direkt())   # kein Gelenk, keine Verschraubung: Kabel geht durchs USB-Fenster
    # Dome für den Adapter (M4-Einschmelzmuttern von hinten)
    for sx in (-1, 1):
        x = sx * MOUNT_SPACING / 2
        lid = lid.union(zcyl(M4_BOSS_D / 2, DEPTH - M4_BOSS_H, DEPTH, x, MOUNT_Y))
        lid = lid.cut(zcyl(M4_INSERT_D / 2, DEPTH + LID_T - M4_INSERT_L, DEPTH + LID_T, x, MOUNT_Y))
        lid = lid.cut(zcyl(M4_PILOT_D / 2, DEPTH - M4_BOSS_H + 1.0, DEPTH + LID_T - M4_INSERT_L, x, MOUNT_Y))
    # Kabelverschraubung
    lid = lid.cut(zcyl(GLAND_D / 2, DEPTH - 1, DEPTH + LID_T + 1, 0, GLAND_Y))
    return lid


# --------------------------------------------------------------------------- Gelenk
def fingers(n, axis_y=0.0):
    """n GoPro-Finger, Schraubenachse entlang x, Finger zeigen nach +z. Basis bei z = 0."""
    total = n * FINGER_T + (n - 1) * FINGER_GAP
    hole_z = FINGER_L - FINGER_W / 2
    out = None
    for i in range(n):
        x0 = -total / 2 + i * (FINGER_T + FINGER_GAP)
        prof = (cq.Workplane("YZ").workplane(offset=x0)
                .moveTo(axis_y - FINGER_W / 2, 0).lineTo(axis_y - FINGER_W / 2, hole_z)
                .threePointArc((axis_y, FINGER_L), (axis_y + FINGER_W / 2, hole_z))
                .lineTo(axis_y + FINGER_W / 2, 0).close().extrude(FINGER_T))
        prof = prof.cut(cq.Workplane("YZ").workplane(offset=x0 - 1).center(axis_y, hole_z).circle(PIVOT_D / 2).extrude(FINGER_T + 2))
        out = prof if out is None else out.union(prof)
    return out


def gopro_adapter():
    """Platte am Deckel (z = 0 liegt am Deckel), 2 Finger nach hinten."""
    plate = cq.Workplane("XY").rect(MOUNT_SPACING + 14, 16).extrude(4).edges("|Z").fillet(3)
    for sx in (-1, 1):
        x = sx * MOUNT_SPACING / 2
        plate = plate.cut(cq.Workplane("XY").center(x, 0).circle(4.4 / 2).extrude(4))
        plate = plate.cut(cq.Workplane("XY").workplane(offset=2.2).center(x, 0).circle(4.0).extrude(1.8))
    f = fingers(2).translate((0, 0, 3.99))
    return plate.union(f)


def lueftungsclip():
    """3 Finger nach vorne (zum Display), dahinter Klemme auf eine Lamelle. Lokales z: + = in die Düse."""
    block_w, block_h, block_d = 3 * FINGER_T + 2 * FINGER_GAP + 2.0, 18.0, 8.0
    block = cq.Workplane("XY").rect(block_w, block_h).extrude(block_d).edges("|Z").fillet(2)
    total = 3 * FINGER_T + 2 * FINGER_GAP
    root = cq.Workplane("XY").workplane(offset=-5).rect(total, FINGER_W).extrude(5.01)   # Fuss, ragt nach dem Drehen in den Block
    f = fingers(3).union(root).rotate((0, 0, 0), (1, 0, 0), 180)          # Finger zeigen nach -z (Richtung Display)
    f = f.rotate((0, 0, 0), (0, 1, 0), YAW)
    # Klemme: obere und untere Backe mit Spalt = Lamellendicke - 0,2 (leichte Pressung)
    gap = SLAT_T - 0.2
    jaws = None
    for sy in (1, -1):
        yc = sy * (gap / 2 + JAW_T / 2)
        jaw = cq.Workplane("XY").workplane(offset=block_d - 0.01).center(0, yc).rect(CLIP_W, JAW_T).extrude(CLIP_L)
        jaws = jaw if jaws is None else jaws.union(jaw)
    # kleine Rastnase an der unteren Backe, Einlaufschrägen an den Enden
    barb = (cq.Workplane("YZ").moveTo(-gap / 2, block_d + CLIP_L - 4).lineTo(-gap / 2 + 0.6, block_d + CLIP_L - 2.5)
            .lineTo(-gap / 2, block_d + CLIP_L - 1).close().extrude(CLIP_W).translate((-CLIP_W / 2, 0, 0)))
    clip = block.union(jaws).union(barb)
    for sy in (1, -1):
        cham = (cq.Workplane("YZ").moveTo(sy * gap / 2, block_d + CLIP_L + 0.01)
                .lineTo(sy * (gap / 2 + 1.2), block_d + CLIP_L + 0.01).lineTo(sy * gap / 2, block_d + CLIP_L - 1.5).close()
                .extrude(CLIP_W + 2).translate((-CLIP_W / 2 - 1, 0, 0)))
        clip = clip.cut(cham)
    if SUPPORT_L > 0:
        arm = cq.Workplane("XY").center(0, -block_h / 2 - SUPPORT_L / 2 + 2).rect(8, SUPPORT_L).extrude(4)
        pad = cq.Workplane("XY").center(0, -block_h / 2 - SUPPORT_L + 2).rect(14, 4).extrude(block_d).edges("|Z").fillet(1.5)
        clip = clip.union(arm).union(pad)
    return clip.union(f)


def clip_direkt():
    """Flache Variante: Klemme direkt hinten am Deckel, um YAW zum Fahrer gedreht. Ein Keil füllt den Spalt
    zwischen Deckel und schräger Klemmenbasis. Lokal: z = 0 an der Basis, + = in die Düse."""
    block_w, block_h, block_d = CLIP_W + 4.0, 18.0, 6.0
    block = cq.Workplane("XY").rect(block_w, block_h).extrude(block_d).edges("|Z").fillet(2)
    gap = SLAT_T - 0.2
    jaws = None
    for sy in (1, -1):
        yc = sy * (gap / 2 + JAW_T / 2)
        jaw = cq.Workplane("XY").workplane(offset=block_d - 0.01).center(0, yc).rect(CLIP_W, JAW_T).extrude(CLIP_L)
        jaws = jaw if jaws is None else jaws.union(jaw)
    barb = (cq.Workplane("YZ").moveTo(-gap / 2, block_d + CLIP_L - 4).lineTo(-gap / 2 + 0.6, block_d + CLIP_L - 2.5)
            .lineTo(-gap / 2, block_d + CLIP_L - 1).close().extrude(CLIP_W).translate((-CLIP_W / 2, 0, 0)))
    clip = block.union(jaws).union(barb)
    for sy in (1, -1):
        cham = (cq.Workplane("YZ").moveTo(sy * gap / 2, block_d + CLIP_L + 0.01)
                .lineTo(sy * (gap / 2 + 1.2), block_d + CLIP_L + 0.01).lineTo(sy * gap / 2, block_d + CLIP_L - 1.5).close()
                .extrude(CLIP_W + 2).translate((-CLIP_W / 2 - 1, 0, 0)))
        clip = clip.cut(cham)
    if SUPPORT_L > 0:   # Stütze nach unten gegen die Düse
        arm = cq.Workplane("XY").center(0, -block_h / 2 - SUPPORT_L / 2 + 2).rect(8, SUPPORT_L).extrude(4)
        pad = cq.Workplane("XY").center(0, -block_h / 2 - SUPPORT_L + 2).rect(14, 4).extrude(block_d).edges("|Z").fillet(1.5)
        clip = clip.union(arm).union(pad)
    # drehen und so weit nach hinten schieben, dass die tiefste Ecke der Basis gerade auf dem Deckel liegt
    a = math.radians(YAW)
    half = block_w / 2
    lift = half * abs(math.sin(a)) + 0.5
    clip = clip.rotate((0, 0, 0), (0, 1, 0), YAW).translate((0, CLIP_Y, DEPTH + LID_T + lift))
    # Keil: Viereck in der xz-Ebene von der Deckelfläche bis zur gedrehten Basis, über die Höhe des Blocks
    z0 = DEPTH + LID_T
    xr, zr = half * math.cos(a), z0 + lift - half * math.sin(a)
    xl, zl = -half * math.cos(a), z0 + lift + half * math.sin(a)
    keil = (cq.Workplane("XZ").polyline([(xl, z0 - 0.5), (xr, z0 - 0.5), (xr, zr + 0.3), (xl, zl + 0.3)]).close()
            .extrude(block_h / 2, both=True).translate((0, CLIP_Y, 0)))
    return keil.union(clip)


if __name__ == "__main__":
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "export")
    os.makedirs(out, exist_ok=True)
    if VARIANTE == "flach":
        parts = {"gehaeuse_flach": gehaeuse(), "deckel_flach": deckel()}
    else:
        parts = {"gehaeuse": gehaeuse(), "deckel": deckel(), "gopro_adapter": gopro_adapter(), "lueftungsclip": lueftungsclip()}
    for name, part in parts.items():
        cq.exporters.export(part, os.path.join(out, f"{name}.stl"), tolerance=0.02, angularTolerance=0.1)
        cq.exporters.export(part, os.path.join(out, f"{name}.step"))
        bb = part.val().BoundingBox()
        print(f"{name}: {bb.xlen:.1f} × {bb.ylen:.1f} × {bb.zlen:.1f} mm, gültig={part.val().isValid()}")
    print(f"Gehäuse aussen Ø {2 * R_OUT:.1f} mm, Tiefe {DEPTH:.1f} + Deckel {LID_T} mm")
