"""
Schaltplan rundes CAN-Display F20 (Elecrow CrowPanel 2.1" Rotary) – erzeugt docs/schaltplan.pdf
Blatt 1 Versorgung und CAN · Blatt 2 Stecker, Stückliste, Inbetriebnahme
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
OUT = os.path.join(HERE, "..", "schaltplan_varianten.pdf")
A4 = (11.69, 8.27)
TITLE = "Rundes CAN-Display · BMW F20 M135i · Schaltplan"
ORANGE = "#d85a00"
TMP = tempfile.mkdtemp()


def new_sheet(sheet, name):
    fig = plt.figure(figsize=A4)
    fig.text(0.02, 0.975, TITLE, fontsize=11, weight="bold", va="top")
    fig.text(0.98, 0.975, f"Blatt {sheet}/3 · {name}", fontsize=10, ha="right", va="top")
    fig.text(0.02, 0.015, "Stand 23.11.2026 · Variante A Waveshare ESP32-S3-Touch-LCD-2.8C · Variante B Elecrow CrowPanel 2.1\" Rotary · "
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
def sheet_schematic(pdf, crow):
    """crow=False: Variante A Waveshare 2.8\" · crow=True: Variante B CrowPanel 2.1\" mit Drehregler."""
    if crow:
        fig, ax = new_sheet(2, "Variante B · CrowPanel 2.1\" mit Drehregler")
    else:
        fig, ax = new_sheet(1, "Variante A · Waveshare 2.8C / 2.1\" rund")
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

    # ---- U1 DC/DC 5 V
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
    n6 = d.add(elm.Dot().label("+5 V", loc="top", fontsize=10))
    d += elm.Line().right(3)

    # ---- X1 USB-C-Stecker mit Klemmen
    x1 = d.add(elm.Ic(pins=[elm.IcPin(name="VBUS", side="left", slot="2/2"), elm.IcPin(name="GND", side="left", slot="1/2")],
                      size=(3.4, 3.0), pinspacing=1.5, edgepadW=0.5,
                      label="X1  USB-C-\nStecker mit\nKlemmen").right().anchor("VBUS").at((n6.center[0] + 3.0, y12)))
    d += elm.Line().at(x1.VBUS).left(0.01)
    d += elm.Line().at(x1.GND).left(1.0)
    d += elm.Line().toy(yg)
    d += elm.Dot()

    if crow:
        a1 = d.add(elm.Ic(pins=[elm.IcPin(name="USB-C", side="left", slot="3/3"),
                                elm.IcPin(name="TX", side="bottom", slot="1/2"),
                                elm.IcPin(name="RX", side="bottom", slot="2/2")],
                          size=(5.2, 5.0), pinspacing=1.8, edgepadW=0.8,
                          label="A1\nCrowPanel 2.1\" Rotary\nESP32-S3\nX2 = UART-Stecker").right().anchor("USB-C").at((x1.VBUS[0] + 14.0, y12)))
    else:
        a1 = d.add(elm.Ic(pins=[elm.IcPin(name="USB-C", side="left", slot="3/3"),
                                elm.IcPin(name="GND", side="bottom", slot="1/4"),
                                elm.IcPin(name="3V3", side="bottom", slot="2/4"),
                                elm.IcPin(name="TXD", side="bottom", slot="3/4"),
                                elm.IcPin(name="RXD", side="bottom", slot="4/4")],
                          size=(6.4, 5.0), pinspacing=1.4, edgepadW=0.5,
                          label="A1\nWaveshare ESP32-S3-\nTouch-LCD-2.8C\nX2 = UART-Stecker\nTXD = GPIO 43 · RXD = GPIO 44").right().anchor("USB-C").at((x1.VBUS[0] + 7.0, y12)))
    d += elm.Line().at((x1.VBUS[0] + 3.4, y12)).to(a1["USB-C"]).color(ORANGE).label("USB-C-Kabel", loc="top", fontsize=9, color=ORANGE)

    # ---- Massebahn
    yb = yg
    d += elm.Dot(open=True).at((x0, yb)).label("Karosserie-\nmasse", loc="left")
    xr = a1.TX[0] - 5.5 if crow else x1.GND[0] - 1.0
    d += elm.Line().tox(xr)
    for n in (n1, n2, n3, n5):
        d += elm.Dot().at((n.center[0], yb))

    if crow:
        # ---- U2 3,3 V und U3 Transceiver (untere Reihe)
        yr = yg - 3.0
        u2 = d.add(elm.Ic(pins=[elm.IcPin(name="IN", side="left"), elm.IcPin(name="OUT", side="right"),
                                elm.IcPin(name="GND", side="top")], size=(4.0, 2.2), pinspacing=1,
                          label="U2  3,3 V\nAMS1117-3.3").right().anchor("IN").at((n6.center[0] + 2.5, yr - 1.0)))
        n7 = d.add(elm.Dot().at((n6.center[0] + 1.5, y12)))
        d += elm.Line().at(n7.center).toy(u2.IN[1])
        d += elm.Line().to(u2.IN)
        d += elm.Line().at(u2.GND).toy(yb)
        d += elm.Dot()
        u3 = d.add(elm.Ic(pins=[elm.IcPin(name="3V3", side="left", slot="4/4"), elm.IcPin(name="GND", side="top", slot="1/1"),
                                elm.IcPin(name="CANH", side="left", slot="2/4"), elm.IcPin(name="CANL", side="left", slot="1/4"),
                                elm.IcPin(name="CTX", side="right", slot="4/4"), elm.IcPin(name="CRX", side="right", slot="3/4")],
                          size=(5.2, 5.0), pinspacing=1.1, edgepadW=0.5,
                          label="U3\nSN65HVD230\n(120 Ω aus)").right().anchor("3V3").at((u2.OUT[0] + 2.5, u2.OUT[1])))
        d += elm.Line().at(u2.OUT).to(u3["3V3"]).label("3,3 V", loc="top", fontsize=9)
        d += elm.Line().at(u3.GND).toy(yb)
        if u3.GND[0] > xr:
            d += elm.Line().at((xr, yb)).tox(u3.GND[0])
        d += elm.Line().at(u3.CTX).tox(a1.TX[0])
        d += elm.Line().toy(a1.TX[1])
        d += elm.Line().at(u3.CRX).tox(a1.RX[0])
        d += elm.Line().toy(a1.RX[1])
        d += elm.Label().at((a1.RX[0] + 0.6, u3.CRX[1] + 1.2)).label("X2 am Display:\nCTX → TX\nCRX → RX\nPins per Pin-Check\n(Blatt 3)", fontsize=9, halign="left")
    else:
        # ---- U3 hängt 1:1 am UART-Stecker des Displays (3,3 V kommt vom Board)
        u3 = d.add(elm.Ic(pins=[elm.IcPin(name="GND", side="top", slot="1/4"), elm.IcPin(name="3V3", side="top", slot="2/4"),
                                elm.IcPin(name="CTX", side="top", slot="3/4"), elm.IcPin(name="CRX", side="top", slot="4/4"),
                                elm.IcPin(name="CANH", side="left", slot="2/2"), elm.IcPin(name="CANL", side="left", slot="1/2")],
                          size=(6.4, 3.6), pinspacing=1.4, edgepadW=0.5,
                          label="U3  SN65HVD230-Modul\n120 Ω auslöten").right().anchor("GND").at((a1.GND[0], yg - 3.5)))
        for a_, b_ in (("GND", "GND"), ("3V3", "3V3"), ("TXD", "CTX"), ("RXD", "CRX")):
            d += elm.Line().at(a1[a_]).to(u3[b_])
        d += elm.Label().at((a1.RXD[0] + 1.0, (a1.RXD[1] + u3.CRX[1]) / 2)).label("4 Litzen\n1:1", fontsize=9, halign="left")

    # ---- CAN
    d += elm.Dot(open=True).at((x0, u3.CANH[1])).label("PT-CAN High", loc="left")
    d += elm.Line().tox(u3.CANH[0]).label("verdrillt · Stichleitung so kurz wie möglich (Richtwert 0,3 m)", loc="top", fontsize=9)
    d += elm.Dot(open=True).at((x0, u3.CANL[1])).label("PT-CAN Low", loc="left")
    d += elm.Line().tox(u3.CANL[0])
    place(ax, d, "s%d" % (2 if crow else 1))
    fig.text(0.04, 0.04,
             "F1 im Sicherungskasten (Add-a-Fuse an einer Sicherung, die nur bei Zündung Strom hat – mit Multimeter suchen) · "
             "D1 Ring Richtung U1 · D2 Ring an +12 V · C1 Plus an +12 V\n"
             "U1: Synchron-Buck 7805-Ersatz, 3 Pins – Pinfolge am Aufdruck ablesen (meist IN–GND–OUT wie beim LM7805), Ausgang vor dem Anschliessen messen · U3: den 120-Ω-Abschlusswiderstand auf dem Modul "
             "(SMD-Aufdruck «121») auslöten – der PT-CAN ist im Auto schon abgeschlossen\n"
             + ("Display wird über ein USB-C-Kabel versorgt, weil Elecrow nur diesen Eingang dokumentiert (5 V / 1 A) · " if crow else
                "USB-C-Kabel an den USB-Anschluss des ESP32-S3; der zweite Anschluss (USB-UART, CH343P) bleibt im Auto frei, sonst ist der UART-Stecker belegt\n"
                "Waveshare 2.1\" im Halter (cad/): gleiche Schaltung, aber alles über den 12-pol. Stecker – Pin 1 GND, 2 VBus 5 V (statt USB-C), 6 3V3, 9 TXD = GPIO 43, 10 RXD = GPIO 44\n")
             +              "U3 sendet nie: Firmware im Listen-only-Modus, der CAN-Controller kann keine Bits auf den Bus legen\n"
             "Aktiver Bus: CAN-H 2,5–3,5 V, CAN-L 1,5–2,5 V gegen Masse · Abgriffpunkt PT-CAN mit ISTA-Schaltplan bestätigen "
             "(laut AiM unter dem Schalthebel, an der Lenksäule oder im rechten Fussraum)",
             fontsize=7.6, va="bottom")
    pdf.savefig(fig)
    plt.close(fig)


# --------------------------------------------------------------------------- Blatt 2
def table(ax, x, y, title, header, rows, colw, fs=8.3):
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
        y -= 0.027 * lines
    return y


def sheet_tables(pdf):
    fig, ax = new_sheet(3, "Stückliste, Stecker, Inbetriebnahme")
    bom = [("A1", "A", "Waveshare ESP32-S3-Touch-LCD-2.8C (mit Touch), Ø ca. 96 mm"),
           ("A1", "B", "Elecrow CrowPanel 2.1\" HMI ESP32 Rotary, 79 × 79 mm"),
           ("U1", "A+B", "DC/DC-Synchron-Buck 5 V fest, 5,5–32 V ein, 1 A, 7805-Ersatz (bestellt)"),
           ("U2", "B", "AMS1117-3.3-Modul (3,3 V für U3)"),
           ("U3", "A+B", "SN65HVD230-CAN-Modul (schon vorhanden)"),
           ("F1", "A+B", "Add-a-Fuse (Grösse passend zum Sicherungskasten) + 1 A"),
           ("D1", "A+B", "SB240 Schottky 2 A / 40 V"),
           ("D2", "A+B", "P6KE18A TVS-Diode"),
           ("C1", "A+B", "470 µF / 35 V Elko, 105 °C"),
           ("C2, C3", "A+B", "2 × 100 nF Keramik"),
           ("X1", "A+B", "USB-C-Stecker (male) mit Schraubklemmen + kurzes USB-C-Kabel"),
           ("X2", "A+B", "Gegenstecker zum UART-Stecker des Displays, mit Litzen"),
           ("W1", "A+B", "4 × 0,5 mm²: Kl. 15, Masse, CAN-H, CAN-L (CAN verdrillt)"),
           ("–", "A+B", "Lochraster ca. 5 × 7 cm, Gehäuse (3D-Druck)")]
    y = table(ax, 0.0, 1.0, "Stückliste", ["Ref.", "Var.", "Bauteil"], bom, [0.06, 0.05, 0.4])

    xa = [("GND", "U3 GND"), ("3V3", "U3 3V3 (Board-Regler, max. 800 mA)"),
          ("TXD · GPIO 43", "U3 CTX (= TWAI TX)"), ("RXD · GPIO 44", "U3 CRX (= TWAI RX)")]
    table(ax, 0.0, y - 0.04, "X2 Variante A · UART-Stecker Waveshare (laut Waveshare-Wiki)", ["Pin", "an"], xa, [0.12, 0.35])

    xb = [("TWAI TX", "Pin mit 3 Impulsen beim Pin-Check (vermutlich GPIO 43)"),
          ("TWAI RX", "zweiter Datenpin desselben Steckers (vermutlich GPIO 44)"),
          ("GND", "Durchgang zum USB-C-Gehäuse"),
          ("5 V / 3,3 V", "nicht anschliessen, U3 bekommt 3,3 V von U2")]
    table(ax, 0.55, 1.0, "X2 Variante B · UART-Stecker CrowPanel", ["Signal", "Pin"], xb, [0.1, 0.35], fs=8.0)

    steps = [
        ("Beide", "Display am PC mit der Demo-Firmware testen (folgt), Touch prüfen."),
        ("B", "Pin-Check aufspielen (pincheck_aufspielen.bat). Stecker-Pins gegen GND messen:"),
        ("", "1 Impuls = GPIO 19 · 2 = GPIO 20 · 3 = GPIO 43 · konstant 3,3/5 V = Versorgung."),
        ("", "Ergebnis melden: die GPIOs kommen als CAN_TX_PIN / CAN_RX_PIN in die Firmware."),
        ("Beide", "U3 anschliessen (120 Ω vorher auslöten), Platine mit U1, D1, D2, C1–C3 aufbauen."),
        ("A", "Im Auto nur den ESP32-USB-Anschluss belegen, den USB-UART-Anschluss frei lassen."),
        ("Beide", "Zündung an, CAN-H/CAN-L mit Multimeter prüfen (Werte Blatt 1), dann anklemmen."),
        ("Beide", "CAN-Mitschnitt + ENET-Referenzlog → Zuordnung der Werte für decoder_f20."),
    ]
    ax.text(0.55, 0.76, "Inbetriebnahme", fontsize=10.5, weight="bold", transform=ax.transAxes, va="top")
    for i, (v, t) in enumerate(steps):
        ax.text(0.55, 0.72 - i * 0.033, v, fontsize=8.0, weight="bold", transform=ax.transAxes, va="top")
        ax.text(0.60, 0.72 - i * 0.033, t, fontsize=8.0, transform=ax.transAxes, va="top")

    notes = [
        "Bedienung: Der Drehregler ist optional. Die Firmware wird so gebaut, dass sie mit",
        "Touch allein läuft (Wischen = Seite, Tippen = Detail). Mit Drehregler (Variante B)",
        "blättert er zusätzlich durch die Werte; Drücken = Auswahl.",
        "Variante B: Elecrow dokumentiert die Pins der UART-Stecker nicht. Laut",
        "Herstellercode sind alle übrigen GPIOs belegt; frei sind nur 19/20 (USB) und",
        "43/44 (UART0). Der CAN-Controller des ESP32-S3 lässt sich auf jedes Paar legen.",
        "Variante A: Pinbelegung, 3,3-V-Ausgang und GPIO 43/44 stehen im Waveshare-Wiki.",
    ]
    ax.text(0.55, 0.43, "Hinweise", fontsize=10.5, weight="bold", transform=ax.transAxes, va="top")
    for i, t in enumerate(notes):
        ax.text(0.55, 0.39 - i * 0.031, t, fontsize=8.0, transform=ax.transAxes, va="top")
    pdf.savefig(fig)
    plt.close(fig)


if __name__ == "__main__":
    with PdfPages(OUT) as pdf:
        sheet_schematic(pdf, crow=False)
        sheet_schematic(pdf, crow=True)
        sheet_tables(pdf)
    print("geschrieben:", os.path.abspath(OUT))
