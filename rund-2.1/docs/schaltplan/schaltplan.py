"""
Schaltplan rundes CAN-Display F20 – Aufbau mit Waveshare ESP32-S3-Touch-LCD-2.1 im Halter (cad/).
Erzeugt docs/schaltplan.pdf:  Blatt 1 Schaltplan · Blatt 2 Stecker, Verdrahtung, Stückliste, Inbetriebnahme
Die früheren Varianten (Waveshare 2.8C, CrowPanel) stehen in schaltplan_varianten.py / .pdf.
"""
import os
import tempfile

import matplotlib

matplotlib.use("Agg")
import matplotlib.image as mpimg
import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
import schemdraw
import schemdraw.elements as elm

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "schaltplan.pdf")
A4 = (11.69, 8.27)
TITLE = "Rundes CAN-Display · BMW F20 M135i · Schaltplan"
ORANGE = "#d85a00"
BLUE = "#1f4f8a"
TMP = tempfile.mkdtemp()
N = 2


def new_sheet(sheet, name):
    fig = plt.figure(figsize=A4)
    fig.text(0.02, 0.975, TITLE, fontsize=11, weight="bold", va="top")
    fig.text(0.98, 0.975, f"Blatt {sheet}/{N} · {name}", fontsize=10, ha="right", va="top")
    fig.text(0.02, 0.015, "Stand 23.11.2026 · Waveshare ESP32-S3-Touch-LCD-2.1 (flach) im Halter an der linken Lüftungsdüse · "
             "nur PT-CAN, keine externen Sensoren · Firmware Listen-only", fontsize=7.5, color="#555")
    fig.add_artist(plt.Rectangle((0.01, 0.01), 0.98, 0.98, fill=False, lw=1.0, transform=fig.transFigure))
    ax = fig.add_axes([0.03, 0.05, 0.94, 0.88])
    ax.axis("off")
    return fig, ax


def place(ax, d, name):
    path = os.path.join(TMP, name + ".png")
    d.save(path, dpi=220)
    ax.imshow(mpimg.imread(path))
    ax.set_anchor("N")
    ax.axis("off")


# --------------------------------------------------------------------------- Blatt 1
def sheet_schematic(pdf):
    fig, ax = new_sheet(1, "Schaltplan")
    ax.set_position([0.03, 0.17, 0.94, 0.76])
    d = schemdraw.Drawing(show=False)
    d.config(fontsize=11, unit=3, margin=0.8)

    # ---- 12 V-Eingang mit Schutz
    d += elm.Dot(open=True).label("Kl. 15\nAdd-a-Fuse", loc="left")
    d += elm.Fuse().right().label("F1  1 A", loc="top")
    d += elm.Diode().right().label("D1 SB240", loc="top").label("Verpolschutz", loc="bottom", fontsize=9)
    n1 = d.add(elm.Dot())
    d += elm.Line().right(2.5)
    n2 = d.add(elm.Dot())
    d += elm.Line().right(2.5)
    n3 = d.add(elm.Dot())
    y12 = n1.center[1]
    yg = y12 - 4.5
    x0 = 0
    d += elm.Zener().down().at(n1.center).reverse().length(3).label("D2\nP6KE18A", loc="bottom")
    d += elm.Line().toy(yg)
    d += elm.Capacitor(polar=True).down().at(n2.center).length(3).label("C1\n470 µF\n35 V", loc="bottom")
    d += elm.Line().toy(yg)
    d += elm.Capacitor().down().at(n3.center).length(3).label("C2\n100 nF", loc="bottom")
    d += elm.Line().toy(yg)

    # ---- U1 DC/DC 5 V (7805-Ersatz, 3 Pins)
    u1 = d.add(elm.Ic(pins=[elm.IcPin(name="IN", side="left"), elm.IcPin(name="OUT", side="right"),
                            elm.IcPin(name="GND", side="bottom")], size=(5.6, 2.6), pinspacing=1,
                      label="U1  DC/DC 5 V\n5,5–32 V, 1 A\n(7805-Ersatz)").right().anchor("IN").at((n3.center[0] + 2.0, y12)))
    d += elm.Line().at(n3.center).to(u1.IN)
    d += elm.Line().at(u1.GND).toy(yg)
    d += elm.Dot()
    d += elm.Line().at(u1.OUT).right(1.5)
    n5 = d.add(elm.Dot())
    d += elm.Capacitor().down().at(n5.center).length(3).label("C3\n100 nF", loc="bottom")
    d += elm.Line().toy(yg)
    d += elm.Line().at(n5.center).right(3)
    d += elm.Dot().label("+5 V", loc="top", fontsize=10)

    # ---- A1 Display mit 12-pol. Stecker X2 (nur benutzte Pins gezeichnet)
    sp = 1.5
    # Datenpins liegen unterhalb der Massebahn, damit das CAN-Modul darunter Platz hat
    a1 = d.add(elm.Ic(pins=[elm.IcPin(name="2  VBus", side="left", slot="9/9"),
                            elm.IcPin(name="1  GND", side="left", slot="8/9"),
                            elm.IcPin(name="6  3V3", side="left", slot="4/9"),
                            elm.IcPin(name="9  TXD", side="left", slot="3/9"),
                            elm.IcPin(name="10  RXD", side="left", slot="2/9")],
                      size=(7.0, 9 * sp + 0.5), pinspacing=sp, edgepadH=0.5,
                      label="A1  Waveshare\nESP32-S3-Touch-LCD-2.1\n\nX2 = 12-pol. Stecker\nTXD = GPIO 43\nRXD = GPIO 44\n"
                            "Pins 3–5, 7, 8, 11, 12 frei",
                      ).right().anchor("2  VBus").at((n5.center[0] + 14.0, y12)))
    d += elm.Line().at((n5.center[0] + 3, y12)).to(a1["2  VBus"])

    # ---- Massebahn
    d += elm.Dot(open=True).at((x0, yg)).label("Karosserie-\nmasse", loc="left")
    xg_end = a1["1  GND"][0] - 2.0
    d += elm.Line().tox(xg_end)
    for n in (n1, n2, n3, n5):
        d += elm.Dot().at((n.center[0], yg))
    d += elm.Line().at(a1["1  GND"]).tox(xg_end)
    d += elm.Line().toy(yg)
    d += elm.Dot()

    # ---- U3 CAN-Modul: rechte Pins auf gleicher Höhe wie 3V3 / TXD / RXD am Display
    y3, yt, yr = a1["6  3V3"][1], a1["9  TXD"][1], a1["10  RXD"][1]
    xu = a1["6  3V3"][0] - 9.0
    u3 = d.add(elm.Ic(pins=[elm.IcPin(name="3V3", side="right", slot="3/3"), elm.IcPin(name="CTX", side="right", slot="2/3"),
                            elm.IcPin(name="CRX", side="right", slot="1/3"),
                            elm.IcPin(name="GND", side="top"),
                            elm.IcPin(name="CANH", side="left", slot="2/2"), elm.IcPin(name="CANL", side="left", slot="1/2")],
                      size=(5.0, 3 * sp + 1.0), pinspacing=sp, edgepadH=0.5,
                      label="U3\nSN65HVD230\n(120 Ω aus)").right().anchor("3V3").at((xu, y3)))
    d += elm.Line().at(u3["3V3"]).tox(a1["6  3V3"][0]).label("3,3 V vom Board", loc="top", fontsize=8.5)
    d += elm.Line().at(u3.CTX).tox(a1["9  TXD"][0])
    d += elm.Line().at(u3.CRX).tox(a1["10  RXD"][0])
    d += elm.Line().at(u3.GND).toy(yg)
    d += elm.Dot()

    # ---- CAN
    d += elm.Dot(open=True).at((x0, u3.CANH[1])).label("PT-CAN High", loc="left")
    d += elm.Line().tox(u3.CANH[0]).label("verdrillt · Stichleitung so kurz wie möglich (Richtwert 0,3 m)", loc="top", fontsize=9)
    d += elm.Dot(open=True).at((x0, u3.CANL[1])).label("PT-CAN Low", loc="left")
    d += elm.Line().tox(u3.CANL[0])

    place(ax, d, "s1")
    # Kontrolle: liegen die Datenleitungen waagrecht?
    for a, b in ((u3["3V3"], a1["6  3V3"]), (u3.CTX, a1["9  TXD"]), (u3.CRX, a1["10  RXD"])):
        assert abs(a[1] - b[1]) < 1e-6, (a, b)
    fig.text(0.04, 0.04,
             "F1 im Sicherungskasten (Add-a-Fuse an einer Sicherung, die nur bei Zündung Strom hat – mit Multimeter suchen) · "
             "D1 Ring Richtung U1 · D2 Ring an +12 V · C1 Plus an +12 V\n"
             "U1: Pinfolge am Aufdruck ablesen (meist IN–GND–OUT wie beim LM7805) und vor dem Anschliessen messen: 5,0 V · "
             "D1, D2, C1–C3, U1 auf der Lochrasterplatine im Deckel\n"
             "X2 Pin 2 (VBus) erst speisen, wenn geprüft: Board per USB am PC, Spannung Pin 1–2 = USB-Spannung (ca. 5,0 V) · "
             "USB-UART-Buchse am Board im Auto frei lassen (sonst sind GPIO 43/44 belegt)\n"
             "U3: 120-Ω-Abschlusswiderstand (SMD «121») auslöten – der PT-CAN ist im Auto schon abgeschlossen · "
             "U3 sendet nie: Firmware im Listen-only-Modus\n"
             "Aktiver Bus: CAN-H 2,5–3,5 V, CAN-L 1,5–2,5 V gegen Masse · Abgriffpunkt PT-CAN mit ISTA-Schaltplan bestätigen "
             "(laut AiM unter dem Schalthebel, an der Lenksäule oder im rechten Fussraum)",
             fontsize=7.6, va="bottom")
    pdf.savefig(fig)
    plt.close(fig)


# --------------------------------------------------------------------------- Blatt 2
def table(ax, x, y, title, header, rows, colw, fs=8.3, dy=0.027):
    ax.text(x, y, title, fontsize=10.5, weight="bold", transform=ax.transAxes, va="top")
    y -= 0.04
    cx = x
    for h, w in zip(header, colw):
        ax.text(cx, y, h, fontsize=8.5, weight="bold", transform=ax.transAxes, va="top")
        cx += w
    y -= 0.03
    for r in rows:
        cx = x
        lines = max(str(c).count("\n") + 1 for c in r)
        for c, w in zip(r, colw):
            ax.text(cx, y, c, fontsize=fs, transform=ax.transAxes, va="top")
            cx += w
        y -= dy * lines
    return y


def sheet_tables(pdf):
    fig, ax = new_sheet(2, "Stecker, Verdrahtung, Stückliste, Inbetriebnahme")
    x2 = [("1", "GND", "Masse (Lochraster GND)"), ("2", "VBus 5 V", "+5 V von U1 OUT"),
          ("3 / 4", "D− / D+ (GPIO 19/20)", "frei (USB)"), ("5", "GND", "frei"),
          ("6", "3V3 (Ausgang Board)", "U3 3V3"), ("7 / 8", "SCL / SDA", "frei (interner I2C)"),
          ("9", "TXD (GPIO 43)", "U3 CTX = TWAI TX"), ("10", "RXD (GPIO 44)", "U3 CRX = TWAI RX"),
          ("11 / 12", "NC / GPIO 0", "frei")]
    y = table(ax, 0.0, 1.0, "X2 – 12-pol. Stecker am Display (laut Waveshare-Wiki)", ["Pin", "Signal", "an"], x2,
              [0.06, 0.16, 0.22], fs=8.1)

    w = [("Auto Kl. 15 (Add-a-Fuse 1 A)", "Lochraster +12 → D1"),
         ("Auto Masse (Karosserie)", "Lochraster GND"),
         ("Auto PT-CAN High / Low", "U3 CANH / CANL"),
         ("Lochraster +5 V (U1 OUT)", "X2 Pin 2"),
         ("Lochraster GND", "X2 Pin 1 und U3 GND"),
         ("X2 Pin 6 (3V3)", "U3 3V3"),
         ("X2 Pin 9 (TXD)", "U3 CTX"),
         ("X2 Pin 10 (RXD)", "U3 CRX")]
    table(ax, 0.0, y - 0.04, "Verdrahtung", ["von", "nach"], w, [0.22, 0.25], fs=8.1)

    bom = [("A1", "Waveshare ESP32-S3-Touch-LCD-2.1 (flaches Glas), bestellt"),
           ("U1", "DC/DC-Synchron-Buck 5 V, 5,5–32 V, 1 A, 7805-Ersatz, bestellt – liegend einbauen"),
           ("U3", "SN65HVD230-CAN-Modul, vorhanden"),
           ("F1", "Add-a-Fuse (Grösse nach F20-Sicherungskasten) + 1 A"),
           ("D1", "SB240 Schottky 2 A / 40 V"),
           ("D2", "P6KE18A TVS-Diode"),
           ("C1", "470 µF / 35 V Elko, 105 °C, liegend"),
           ("C2, C3", "2 × 100 nF Keramik"),
           ("X2", "Gegenstecker zum 12-pol. Stecker, mit Litzen"),
           ("W1", "4 × 0,5 mm², ca. 2 m: Kl. 15, Masse, CAN-H, CAN-L"),
           ("–", "Lochraster 40 × 30 mm, Litzen 0,14–0,25 mm²"),
           ("–", "Halter: siehe cad/README.md (Schrauben, Muttern, PG7)")]
    table(ax, 0.52, 1.0, "Stückliste", ["Ref.", "Bauteil"], bom, [0.06, 0.42], fs=8.1)

    steps = [
        "1  Display am PC (USB) testen, Touch prüfen.",
        "2  X2 Pin 1–2 messen: gleich wie USB (ca. 5,0 V) → Speisung über Pin 2 ok.",
        "3  Lochraster aufbauen, an 12 V (Labornetzteil oder Batterie) U1-Ausgang messen: 5,0 V.",
        "4  U3: 120 Ω auslöten. U3 und X2-Litzen anlöten, Verdrahtung mit der Tabelle prüfen.",
        "5  Erst dann X2 aufs Display stecken, wieder an 12 V: Display startet.",
        "6  Im Auto: Zündung an, CAN-H/CAN-L messen (Werte Blatt 1), dann anklemmen.",
        "7  CAN-Mitschnitt + ENET-Referenzlog → Zuordnung der Werte für decoder_f20.",
    ]
    ax.text(0.52, 0.55, "Inbetriebnahme", fontsize=10.5, weight="bold", transform=ax.transAxes, va="top")
    for i, s in enumerate(steps):
        ax.text(0.52, 0.51 - i * 0.034, s, fontsize=8.2, transform=ax.transAxes, va="top")
    pdf.savefig(fig)
    plt.close(fig)


if __name__ == "__main__":
    with PdfPages(OUT) as pdf:
        sheet_schematic(pdf)
        sheet_tables(pdf)
    print("geschrieben:", os.path.abspath(OUT))
