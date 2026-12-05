"""
Stromlaufplan BMW CAN-Display (E90 330i, 2005) – erzeugt docs/stromlaufplan.pdf
Blatt 1 Übersicht · Blatt 2 Versorgung + CAN · Blatt 3 Sensorplatine · Blatt 4 Stecker + Stückliste
"""
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
import schemdraw
import schemdraw.elements as elm
from schemdraw import flow

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "stromlaufplan.pdf")
A4 = (11.69, 8.27)
TITLE = "BMW CAN-Display · E90 330i (2005) · Stromlaufplan"
ORANGE = "#d85a00"


def frame(fig, sheet, name):
    fig.text(0.02, 0.975, TITLE, fontsize=11, weight="bold", va="top")
    fig.text(0.98, 0.975, f"Blatt {sheet}/5 · {name}", fontsize=10, ha="right", va="top")
    fig.text(0.02, 0.015, "Stand 16.11.2026 · passt zur Firmware (src/sensors/sensor_config.h) · Sensoren: Bosch Motorsport PST-F 1, 0261.544.01F",
             fontsize=7.5, color="#555")
    fig.add_artist(plt.Rectangle((0.01, 0.01), 0.98, 0.98, fill=False, lw=1.0, transform=fig.transFigure))


def new_sheet(sheet, name):
    fig = plt.figure(figsize=A4)
    frame(fig, sheet, name)
    ax = fig.add_axes([0.03, 0.05, 0.94, 0.88])
    ax.axis("off")
    return fig, ax


# --------------------------------------------------------------------------- Hilfen
import tempfile

import matplotlib.image as mpimg

TMP = tempfile.mkdtemp()


def place(ax, d, name):
    """schemdraw-Zeichnung als Bild in die Achse setzen (proportional, zentriert)."""
    path = os.path.join(TMP, name + ".png")
    d.save(path, dpi=220)
    img = mpimg.imread(path)
    ax.imshow(img)
    ax.set_anchor("N")
    ax.axis("off")


def box(ax, x, y, w, h, text, fc="white", ec="black", ls="-", fs=9, bold=False):
    ax.add_patch(plt.Rectangle((x, y), w, h, fc=fc, ec=ec, lw=1.3, ls=ls))
    ax.text(x + w / 2, y + h / 2, text, ha="center", va="center", fontsize=fs,
            weight="bold" if bold else "normal")


def wire(ax, pts, label=None, lpos=0, dx=0.0, dy=0.8, ls="-", lw=1.5, color="black", ha="center", fs=8):
    xs, ys = zip(*pts)
    ax.plot(xs, ys, color=color, lw=lw, ls=ls, solid_capstyle="round")
    if label:
        (x0, y0), (x1, y1) = pts[lpos], pts[lpos + 1]
        ax.text((x0 + x1) / 2 + dx, (y0 + y1) / 2 + dy, label, ha=ha, va="bottom", fontsize=fs, color=color)


# --------------------------------------------------------------------------- Blatt 1
def sheet_overview(pdf):
    fig, ax = new_sheet(1, "Übersicht")
    ax.set_xlim(0, 100)
    ax.set_ylim(0, 67)
    ax.set_aspect("auto")
    # Gehäuse-Rahmen
    ax.add_patch(plt.Rectangle((37, 27), 34, 37.5, fc="#fff4ec", ec=ORANGE, lw=1.2, ls="--"))
    ax.text(37.6, 63.6, "Display-Gehäuse (Armaturenbrett)", color=ORANGE, fontsize=8.5, va="top")
    # Fahrzeug
    ax.text(1, 63, "Fahrzeug", fontsize=9, weight="bold", va="top")
    box(ax, 1, 52, 14, 7, "Sicherungskasten\nKlemme 15 (Zündung)")
    box(ax, 1, 41, 14, 7, "Karosserie-\nMassepunkt")
    box(ax, 1, 30, 14, 7, "PT-CAN\nH / L")
    box(ax, 20, 51, 13, 9, "F1\nAdd-a-Fuse 2 A\n(im Sicherungs-\nkasten)", fs=8)
    wire(ax, [(15, 55.5), (20, 55.5)], "+12 V")
    # Display
    box(ax, 40, 31, 13, 30, "A1\nWaveshare\nESP32-S3-\nTouch-LCD\n4.3B", bold=True)
    wire(ax, [(15, 44.5), (40, 44.5)], "GND")
    wire(ax, [(15, 34.5), (40, 34.5)], "CAN-H / CAN-L  verdrillt")
    wire(ax, [(15, 32.5), (40, 32.5)])
    # Sensorplatine
    box(ax, 57, 41, 12, 18, "A2 + U1\nSensorplatine und\nADS1115-Modul\n(am Deckel)\nSchutz D1·D2·C1\nDC/DC 5 V\nTeiler · Filter\n(Blatt 2 + 3)", fs=8)
    wire(ax, [(57, 56), (53, 56)], "VIN", dy=0.5)
    wire(ax, [(53, 50), (57, 50)], "I²C", dy=0.5)
    wire(ax, [(53, 47), (57, 47)], "3,3 V", dy=0.5)
    wire(ax, [(26.5, 60), (26.5, 65.5), (63, 65.5), (63, 59)], "W1: +12 V (Kl. 15) → Schutzbeschaltung auf A2", lpos=1, dy=0.3)
    # W1 / W2 Einführung
    ax.text(38, 28, "Kabeleinführung M20: W1 + W2", fontsize=7.5, color=ORANGE)
    # Verteiler
    box(ax, 57, 18, 12, 7, "X2 Verteiler\nDeutsch DT 8-pol.\nunter Mittelkonsole", fs=8)
    wire(ax, [(63, 41), (63, 25)], "W2  8 × 0,25\ngeschirmt", dx=0.8, dy=0.5, ha="left")
    # Sensoren
    ax.text(40, 13.5, "Sensoren", fontsize=9, weight="bold")
    box(ax, 40, 2, 15, 9, "B1 Motoröl · PST-F1\nDruck A0\n(Temp. über CAN)", fs=8)
    box(ax, 58, 2, 16, 9, "B2 Diff.-Kühlkreis · PST-F1\nnach Pumpe\nDruck A2 · Temp. A1", fs=8)
    box(ax, 77, 2, 15, 9, "B3 Getriebeöl · PST-F1\nnur Temp. A3", fs=8)
    wire(ax, [(60, 18), (60, 14.5), (47.5, 14.5), (47.5, 11)], "W3", lpos=1, dy=0.3)
    wire(ax, [(66, 18), (66, 11)], "W4", dx=0.8, dy=-3.2, ha="left")
    wire(ax, [(68, 18), (68, 14.5), (84.5, 14.5), (84.5, 11)], "W5", lpos=1, dy=0.3)
    # Optionen
    # Legende
    ax.text(74, 63, "Legende", fontsize=9, weight="bold", va="top")
    ax.text(74, 60.5, "A0–A3  Eingänge ADS1115\nW1–W5  Kabel (Blatt 4)\nX1  Klemmenleiste Board\nX2  Sensor-Verteiler\nB1–B3  Sensoren (Blatt 5)",
            fontsize=8, va="top", linespacing=1.5)
    ax.text(74, 38, "Firmware-Stand:\n• CAN Listen-only (PT-CAN 500 kbit/s)\n• A0–A3 werden gemessen und geloggt\n• A0, A1 als Kachel, A2, A3 auf der\n   Seite Bus-Diagnose und im WLAN",
            fontsize=8, va="top", linespacing=1.5)
    pdf.savefig(fig)
    plt.close(fig)


# --------------------------------------------------------------------------- Blatt 2
def sheet_power(pdf):
    fig, ax = new_sheet(2, "Versorgung und CAN")
    ax.set_position([0.03, 0.13, 0.94, 0.80])
    d = schemdraw.Drawing(show=False)
    d.config(fontsize=11, unit=3, margin=0.8)
    d += elm.Dot(open=True).label("Kl. 15\nAdd-a-Fuse", loc="left")
    d += elm.Fuse().right().label("F1  2 A", loc="top")
    d += elm.Diode().right().label("D1 SB240", loc="top").label("Verpolschutz", loc="bottom", fontsize=9)
    n1 = d.add(elm.Dot())
    d += elm.Line().right(2.5)
    n2 = d.add(elm.Dot())
    d += elm.Line().right(2.5)
    n3 = d.add(elm.Dot())
    d += elm.Line().right(5)
    vin = d.add(elm.Dot(open=True).label("X1: VIN", loc="right"))
    y12 = n1.center[1]
    # Bauteile gegen Masse
    d += elm.Zener().down().at(n1.center).reverse().length(3).label("D2\nP6KE18A", loc="bottom")
    g1 = d.add(elm.Line().down(1.5))
    d += elm.Capacitor(polar=True).down().at(n2.center).length(3).label("C1\n470 µF\n35 V", loc="bottom")
    d += elm.Line().down(1.5)
    d += elm.Capacitor().down().at(n3.center).length(3).label("C2\n100 nF", loc="bottom")
    d += elm.Line().down(1.5)
    yg = y12 - 4.5
    x0 = 0
    d += elm.Dot(open=True).at((x0, yg)).label("Karosserie-\nmasse", loc="left")
    d += elm.Line().right(vin.center[0] - x0)
    d += elm.Dot(open=True).label("X1: GND", loc="right")
    for n in (n1, n2, n3):
        d += elm.Dot().at((n.center[0], yg))

    # DC/DC-Modul 5 V (7805-Ersatz) Sensorversorgung (über D1 abgegriffen)
    d += elm.Line().at(n3.center).up(5)
    d += elm.Line().right(1.5)
    nin = d.add(elm.Dot())
    reg = d.add(elm.Ic(pins=[elm.IcPin(name="IN", side="left"), elm.IcPin(name="OUT", side="right"),
                             elm.IcPin(name="GND", side="bottom")], size=(6.5, 3.6), pinspacing=1,
                       label="U2  DC/DC 5 V\n7805-Ersatz\n5,5–32 V, 1 A").anchor("IN").at((nin.center[0] + 1.5, nin.center[1])))
    d += elm.Line().at(nin.center).to(reg.IN)
    d += elm.Capacitor().at(nin.center).down().length(2).label("C3 100 nF", loc="bottom", fontsize=9)
    d += elm.Ground()
    d += elm.Line().at(reg.OUT).right(1.5)
    n5 = d.add(elm.Dot())
    d += elm.Line().right(3)
    d += elm.Dot(open=True).label("+5V_S  → X2 Pin 1\n(Speisung B1, B2)", loc="right")
    d += elm.Capacitor().at(n5.center).down().length(2).label("C4 100 nF", loc="bottom", fontsize=9)
    d += elm.Ground()
    d += elm.Line().at(reg.GND).down(0.6)
    d += elm.Ground().label("GND", loc="right", fontsize=9)

    # CAN
    yc = yg - 3.5
    d += elm.Dot(open=True).at((x0, yc)).label("PT-CAN High", loc="left")
    d += elm.Line().right(vin.center[0] - x0).label("verdrillt · Stichleitung so kurz wie möglich (Richtwert 0,3 m, bis ca. 1 m meist unkritisch)", loc="top")
    d += elm.Dot(open=True).label("X1: H", loc="right")
    d += elm.Dot(open=True).at((x0, yc - 1.5)).label("PT-CAN Low", loc="left")
    d += elm.Line().right(vin.center[0] - x0)
    d += elm.Dot(open=True).label("X1: L", loc="right")

    place(ax, d, "sheet2")
    fig.text(0.04, 0.035,
             "F1 sitzt im Sicherungskasten; D1, D2, C1–C4 und U2 auf der Sensorplatine A2.  "
             "D1 Ring Richtung Board · D2 Ring an +12 V · C1 Plus an +12 V · U2: Pinfolge IN/GND/OUT am Modul prüfen  ·  "
             "Board-DIP „CAN 120R“: AUS\nD1: SB240 passt in die Lochrasterlöcher; ein 1N5822 hat 1,3-mm-Beine und braucht aufgebohrte Löcher.  CAN-Belegung (Abgriffpunkt) aus ISTA/Schaltplan ermitteln · aktiver Bus: CAN-H 2,5–3,5 V, CAN-L 1,5–2,5 V · "
             "Firmware Listen-only (sendet nur in e90_diag während einer Fehlerspeicher-Abfrage)",
             fontsize=7.8, va="bottom")
    pdf.savefig(fig)
    plt.close(fig)


# --------------------------------------------------------------------------- Blatt 3
def sheet_sensors(pdf):
    fig, ax = new_sheet(3, "Sensorplatine A2 (ADS1115)")
    ax.set_position([0.03, 0.14, 0.94, 0.79])
    d = schemdraw.Drawing(show=False)
    d.config(fontsize=11, unit=2.5, margin=0.8)
    ads = d.add(elm.Ic(
        pins=[elm.IcPin(name="A0", side="left", slot="5/5"), elm.IcPin(name="A1", side="left", slot="4/5"),
              elm.IcPin(name="A2", side="left", slot="3/5"), elm.IcPin(name="A3", side="left", slot="2/5"),
              elm.IcPin(name="VDD", side="right", slot="5/5"), elm.IcPin(name="SDA", side="right", slot="4/5"),
              elm.IcPin(name="SCL", side="right", slot="3/5"), elm.IcPin(name="GND", side="right", slot="2/5"),
              elm.IcPin(name="ADDR", side="bottom", slot="1/2"), elm.IcPin(name="ALRT", side="bottom", slot="2/2")],
        size=(4, 24), label="U1\nADS1115-Modul\nHW-198B\nI²C 0x48").at((0, 0)))

    def series(pin):
        p = getattr(ads, pin)
        d.add(elm.Line().at(p).left(1.0))
        n2 = d.add(elm.Dot())
        d.add(elm.Resistor().left().length(2.5).label("1 kΩ", loc="top"))
        n1 = d.add(elm.Dot())
        d.add(elm.Capacitor().at(n2.center).down().length(2).label("100 nF", loc="bottom", fontsize=9))
        d.add(elm.Ground())
        return n1

    def pressure(pin, term, sens):
        n1 = series(pin)
        d.add(elm.Resistor().at(n1.center).left().length(3).label("10 kΩ", loc="top"))
        t = d.add(elm.Dot(open=True).label(term, loc="left"))
        d.add(elm.Resistor().at(n1.center).down().length(2).label("20 kΩ", loc="bottom", fontsize=9))
        d.add(elm.Ground())
        d.add(elm.Label().at((t.center[0] - 0.3, t.center[1] - 1.1)).label(sens, fontsize=9, color=ORANGE, halign="right"))

    def ntc(pin, term, sens):
        n1 = series(pin)
        d.add(elm.Line().at(n1.center).left(3))
        t = d.add(elm.Dot(open=True).label(term, loc="left"))
        d.add(elm.Resistor().at(n1.center).up().length(2).label("R pu\n1 kΩ", loc="bottom", fontsize=9))
        d.add(elm.Vdd().label("3,3 V", fontsize=9))
        d.add(elm.Label().at((t.center[0] - 0.3, t.center[1] - 1.1)).label(sens, fontsize=9, color=ORANGE, halign="right"))

    pressure("A0", "X2-3  P_OIL", "B1 Öldruck Motor 0,5–4,5 V")
    ntc("A1", "X2-5  T_DIFF", "B2 Temperatur (NTC gegen GND_S)")
    pressure("A2", "X2-4  P_DIFF", "B2 Druck Diff.-Kreis 0,5–4,5 V")
    ntc("A3", "X2-6  T_GBX", "B3 Temperatur (NTC gegen GND_S)")

    # rechte Seite
    d.add(elm.Line().at(ads.VDD).right(2))
    nv = d.add(elm.Dot())
    d.add(elm.Line().right(3))
    d.add(elm.Dot(open=True).label("X1: VOUT 3,3 V", loc="right"))
    d.add(elm.Capacitor().at(nv.center).down().length(1.8).label("100 nF\n(auf Modul)", loc="bottom", fontsize=9))
    d.add(elm.Ground())
    for pin, txt in (("SDA", "X1: SDA"), ("SCL", "X1: SCL")):
        d.add(elm.Line().at(getattr(ads, pin)).right(5))
        d.add(elm.Dot(open=True).label(txt, loc="right"))
    d.add(elm.Line().at(ads.GND).right(5))
    ngnd = d.add(elm.Dot(open=True).label("X1: GND (neben VOUT)", loc="right"))
    d.add(elm.Line().at(ads.GND).right(2.0))
    d.add(elm.Dot())
    d.add(elm.Line().down(2.5))
    d.add(elm.Line().right(3))
    d.add(elm.Dot(open=True).label("X2-2  GND_S  +  X2-8  Schirm", loc="right"))
    d.add(elm.Line().at(ads.ADDR).down(1))
    d.add(elm.Ground().label("ADDR → GND (0x48)", loc="right", fontsize=9))
    d.add(elm.Line().at(ads.ALRT).down(0.8))
    d.add(elm.Label().label("n.c.", fontsize=9, loc="bottom"))

    # weitere I²C-Teilnehmer
    d.add(elm.Label().at((ads.SDA[0] + 1.5, (ads.SDA[1] + ads.SCL[1]) / 2 + 1.6)).label(
        "am selben I²C-Bus (SDA/SCL, 3,3 V):\n  MPU6050 IMU  0x68  (Firmware aktiv)\n  u-blox GPS  0x42  (Firmware aktiv)\n"
        "  Board intern: GT911, CH422G, RTC", fontsize=9.5, halign="left", valign="top"))
    place(ax, d, "sheet3")
    fig.text(0.04, 0.035,
             "Masse-Symbole = GND des ADS1115 (eine Sammelmasse auf A2, verbunden mit X1-GND). Sensor-Massen und Kabelschirm nur hier auflegen, nicht an Karosserie.\n"
             "Druck: 0,5–4,5 V → Teiler 10k/20k → max. 3,0 V am ADC (Faktor 1,5 in sensor_config.h). Temperatur: NTC zwischen X2-Signal und GND_S, Pull-up an 3,3 V.\n"
             "HW-198B: Pins VDD·GND·SCL·SDA·ADDR·ALRT·A0–A3 = AIN0–AIN3; I²C-Pull-ups und VDD-Kondensator sind schon auf dem Modul. Nur mit 3,3 V (VOUT) speisen!\n"
             "Pull-up 1 kΩ passt zum NTC des PST-F1 (beste Auflösung bei 80–150 °C). Die Firmware rechnet mit der Bosch-Tabelle; bei anderem Widerstand sensor_config.h anpassen.",
             fontsize=7.8, va="bottom")
    pdf.savefig(fig)
    plt.close(fig)


# --------------------------------------------------------------------------- Blatt 4
def table(ax, x, y, title, header, rows, colw):
    ax.text(x, y, title, fontsize=10.5, weight="bold", transform=ax.transAxes, va="top")
    y -= 0.035
    cx = x
    for h, w in zip(header, colw):
        ax.text(cx, y, h, fontsize=8.5, weight="bold", transform=ax.transAxes, va="top")
        cx += w
    y -= 0.028
    for r in rows:
        cx = x
        for c, w in zip(r, colw):
            ax.text(cx, y, c, fontsize=8.3, transform=ax.transAxes, va="top")
            cx += w
        y -= 0.026
    return y


def sheet_connectors(pdf):
    fig, ax = new_sheet(4, "Steckerbelegung und Stückliste")
    x1 = [("VIN", "+12 V geschützt (A2, Ader 2)"), ("GND", "Masse (W1)"), ("VOUT", "3,3 V → A2 (Ader 12)"), ("GND", "→ A2 (Ader 7)"),
          ("SDA", "→ U1 SDA"), ("SCL", "→ U1 SCL"), ("L", "PT-CAN Low (W1)"), ("H", "PT-CAN High (W1)"),
          ("B / A", "frei (RS485)"), ("DO0", "frei"), ("DO1", "frei"),
          ("DI COM", "frei"), ("GND", "–"), ("DI0", "frei"), ("DI1", "frei")]
    y = table(ax, 0.0, 1.0, "X1 Klemmenleiste Board (links → rechts)", ["Klemme", "Anschluss"], x1, [0.08, 0.27])
    x2 = [("1", "+5V_S", "Versorgung B1, B2"), ("2", "GND_S", "Sensor-Masse (Sammel)"), ("3", "P_OIL", "B1 Drucksignal"),
          ("4", "P_DIFF", "B2 Drucksignal"), ("5", "T_DIFF", "B2 Temperatur (NTC)"), ("6", "T_GBX", "B3 NTC"),
          ("7", "Reserve", "frei"), ("8", "Schirm", "nur auf A2-Seite auflegen")]
    table(ax, 0.38, 1.0, "X2 Verteiler (z. B. Deutsch DT 8-polig)", ["Pin", "Signal", "Funktion"], x2, [0.04, 0.09, 0.2])
    w = [("W1", "4 × 0,5 mm²", "Kl. 15 → A2 · Masse, CAN → X1", "CAN-Adern verdrillt"),
         ("W2", "8 × 0,25 mm² geschirmt", "X2 → A2", "LiYCY o. ä."),
         ("W3", "3 × 0,25 mm² geschirmt", "B1 → X2", "Motorraum → Spritzwand"),
         ("W4", "4 × 0,25 mm² geschirmt", "B2 → X2", "unter Teppich, ca. 4–5 m"),
         ("W5", "2 × 0,25 mm² geschirmt", "B3 → X2", "Mitteltunnel, ca. 2 m")]
    hw = [("VDD", "A2 3,3 V (Ader 13)"), ("GND", "A2 Masse (Ader 6)"), ("SCL", "X1 SCL"), ("SDA", "X1 SDA"), ("ADDR", "Brücke zu GND → 0x48"),
          ("ALRT", "frei"), ("A0", "Öldruck Motor"), ("A1", "Diff.-Temp."), ("A2", "Diff.-Druck"), ("A3", "Getriebeöl-Temp.")]
    table(ax, 0.5, 0.50, "U1 HW-198B Stiftleiste (Reihenfolge auf dem Modul)", ["Pin", "Anschluss"],
          [(a_, b_) for a_, b_ in hw], [0.06, 0.2])
    table(ax, 0.38, 0.72, "Kabel", ["Kabel", "Querschnitt", "Weg", "Hinweis"], w, [0.05, 0.15, 0.17, 0.2])
    bom = [("A1", "Waveshare ESP32-S3-Touch-LCD-4.3B"), ("A2", "Lochraster 70 × 28 mm, 27 × 11 Löcher (Bestückungsplan)"),
           ("U1", "ADS1115-Modul HW-198B, 28,2 × 17,9 mm, auf Stiftleiste"), ("U2", "DC/DC-Modul 5 V fest, 7805-Ersatz, Eingang 5,5–32 V"), ("F1", "Add-a-Fuse + 2 A Flachsicherung"),
           ("D1", "SB240 Schottky 2 A/40 V (DO-15)"), ("D2", "P6KE18A TVS (bedrahtet)"), ("C1", "470 µF / 35 V Elko, 105 °C, Ø 10 × 16 mm"),
           ("C2–C4", "3 × 100 nF Keramik"), ("C5–C8", "4 × 100 nF Keramik (ADC-Filter)"),
           ("R", "2 × 10 kΩ, 2 × 20 kΩ, 6 × 1 kΩ (Metallfilm 1 %)"), ("B1–B3", "3 × Bosch PST-F1 0261.544.01F, 0–10 bar, M10×1"),
           ("X3–X5", "3 × Gegenstecker Bosch F02U.B00.751-01"),
           ("X2", "Steckverbinder 8-polig (Deutsch DT)"), ("S1–S3", "Lötverbinder/Doppelcrimp für +5 V, GND, Schirm")]
    table(ax, 0.0, 0.52, "Stückliste", ["Ref.", "Bauteil"], bom, [0.07, 0.4])
    pdf.savefig(fig)
    plt.close(fig)



# --------------------------------------------------------------------------- Blatt 5
def sheet_sensor_pins(pdf):
    fig, ax = new_sheet(5, "Anschluss der Sensoren (Bosch PST-F1)")
    ax.set_xlim(0, 100)
    ax.set_ylim(0, 66)
    ax.set_aspect("auto")
    X2X = 60                      # linke Kante X2
    x2y = {k: 55 - (k - 1) * 4.6 for k in range(1, 9)}
    x2n = {1: "+5V_S", 2: "GND_S", 3: "P_OIL", 4: "P_DIFF", 5: "T_DIFF", 6: "T_GBX", 7: "Reserve", 8: "Schirm"}
    ax.add_patch(plt.Rectangle((X2X, x2y[8] - 2.6), 9, x2y[1] - x2y[8] + 5.2, fc="#f2f2f2", ec="black", lw=1.3))
    ax.text(X2X + 4.5, x2y[1] + 3.6, "X2 Verteiler\nDeutsch DT 8-pol.", ha="center", fontsize=8.5, weight="bold")
    for k, y in x2y.items():
        ax.text(X2X + 1, y, f"{k}", fontsize=8.5, va="center", weight="bold")
        ax.text(X2X + 3, y, x2n[k], fontsize=7.8, va="center")
    # Weiterführung zu A2
    dest = {1: "U2 OUT (+5 V)", 2: "GND A2 (Sammelmasse)", 3: "Teiler 10k/20k → A0", 4: "Teiler 10k/20k → A2",
            5: "Pull-up 1 kΩ → A1", 6: "Pull-up 1 kΩ → A3", 7: "frei", 8: "GND A2 (nur hier auflegen)"}
    for k, y in x2y.items():
        ax.plot([X2X + 9, X2X + 14], [y, y], color="black", lw=1.2, ls="-" if k != 7 else ":")
        ax.text(X2X + 14.6, y, dest[k], fontsize=8, va="center")
    ax.text(X2X + 14.6, x2y[1] + 3.6, "W2 → Sensorplatine A2 (Blatt 3)", fontsize=8.5, weight="bold")

    # Sensoren mit Steckerpins
    pin_name = {1: "–", 2: "Druck", 3: "+5 V", 4: "Masse", 5: "Temp."}
    sensors = [
        ("B1 Motoröl  ·  X3", "Ölfilterhaus, Adapter M10×1", 62, {2: 3, 3: 1, 4: 2}, "W3  3 × 0,25 geschirmt"),
        ("B2 Diff.-Kühlkreis  ·  X4", "T-Stück nach der Pumpe", 39, {2: 4, 3: 1, 4: 2, 5: 5}, "W4  4 × 0,25 geschirmt"),
        ("B3 Getriebeöl  ·  X5", "Ablass-/Kontrollschraube, Adapter M10×1", 16, {4: 2, 5: 6}, "W5  2 × 0,25 geschirmt"),
    ]
    sig_x = {1: 40, 2: 43, 3: 32, 4: 34, 5: 36, 6: 38}   # senkrechte Leiterbahn je X2-Pin
    joins = {1: [], 2: []}
    for title, where, yt, conn, cable in sensors:
        h = 14
        ax.add_patch(plt.Rectangle((2, yt - h), 18, h, fc="white", ec="black", lw=1.3))
        ax.text(2, yt + 0.8, title, fontsize=8.8, weight="bold")
        ax.text(2.6, yt - 1.6, "Bosch PST-F1\nTrapez-Stecker", fontsize=7.3, va="top", color="#444")
        ax.text(2, yt - h - 2.9, where, fontsize=7.3, color="#444")
        for i in range(1, 6):
            y = yt - 5.0 - (i - 1) * 2.1
            used = i in conn
            ax.text(13.2, y, f"{i}  {pin_name[i]}", fontsize=7.8, va="center", color="black" if used else "#999")
            if not used:
                note = ""
                if i == 5 and title.startswith("B1"):
                    note = "n.c. (Öltemp. über CAN)"
                elif i == 2 and title.startswith("B3"):
                    note = "n.c. (kein Öldruck im Getriebe)"
                elif i == 3 and title.startswith("B3"):
                    note = "n.c. (NTC braucht keine Speisung)"
                if note:
                    ax.text(20.6, y, note, fontsize=6.8, va="center", color="#999")
                continue
            k = conn[i]
            xb = sig_x[k]
            ty = x2y[k]
            ax.plot([20, xb, xb, X2X], [y, y, ty, ty], color=ORANGE if k in (1, 2) else "black", lw=1.3)
            ax.plot([20], [y], marker="o", ms=3, color="black")
            if k in (1, 2):
                joins[k].append((xb, y))
        ax.text(22, yt - h - 2.9, cable + " (Schirm gestrichelt)", fontsize=7.3, color="#444")
        ax.plot([20, 48], [yt - h - 0.7, yt - h - 0.7], color="#666", lw=1.1, ls="--")
    # Spleisspunkte +5 V und GND
    for k, pts in joins.items():
        for (x, y) in pts:
            ax.plot([x], [y], marker="o", ms=4.5, color=ORANGE)
        top = max(p[1] for p in pts)
        ax.plot([sig_x[k]], [x2y[k]], marker="o", ms=4.5, color=ORANGE)
    ax.text(31, 64.2, "S1 (+5 V) und S2 (GND): Spleiss/Doppelcrimp vor X2", fontsize=7.5, color=ORANGE)
    # Schirm
    ax.plot([48, 48, X2X], [3.0, x2y[8], x2y[8]], color="#666", lw=1.1, ls="--")
    ax.text(48.8, 10, "S3 Schirme W3–W5\n→ X2-8, sensorseitig\nnicht auflegen", fontsize=7.2, color="#666")

    ax.text(60, 14.5,
            "Pinbelegung gilt für PST-F 1 mit Trapez-Stecker, Bosch 0261.544.01F:\n"
            "2 Druck · 3 Versorgung · 4 Masse · 5 Temperatur · 1 frei\n"
            "ACHTUNG: Die ältere Ausführung 0 261 230 340 (4-poliger Kompakt-\n"
            "stecker) ist anders belegt – dann nach deren Datenblatt anschliessen.\n"
            "Pin-Nummern am Gegenstecker F02U.B00.751-01 ablesen.\n"
            "NTC: 2480 Ω/20 °C · 186,6 Ω/100 °C · 58,1 Ω/150 °C\n"
            "Sensormassen nie an Karosserie oder Motor –\n"
            "nur über X2-2 auf GND der Sensorplatine.",
            fontsize=7.4, va="top", linespacing=1.4)
    pdf.savefig(fig)
    plt.close(fig)

if __name__ == "__main__":
    with PdfPages(OUT) as pdf:
        sheet_overview(pdf)
        sheet_power(pdf)
        sheet_sensors(pdf)
        sheet_connectors(pdf)
        sheet_sensor_pins(pdf)
    print("geschrieben:", os.path.abspath(OUT))
