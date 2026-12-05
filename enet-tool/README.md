# ENET-/MHD-Werkzeug: BMW F-Serie auslesen (nur lesen)

Kleines Python-Programm für den Laptop: findet das Auto, listet die Steuergeräte, liest den
Fehlerspeicher und Messwerte (DIDs) und schreibt sie als CSV. Es braucht nur Python 3, keine
weiteren Pakete. Am F20 über den **MHD Universal WiFi Adapter** getestet (WLAN «MHD ENET …», Gateway
192.168.4.1:6801); das ENET-Kabel funktioniert gleich. Für Tests ohne Auto gibt es eine Simulation des
Gateways (`tests/fake_zgw.py`).

**Nur lesen:** Das Programm sendet ausschliesslich die UDS-Dienste 0x22 (Daten lesen),
0x19 (Fehlerspeicher lesen) und 0x3E (Tester anwesend). Schreiben, Löschen, Codieren und Reset
sind im Code gesperrt. Fehler löschen und codieren weiterhin mit ISTA bzw. E-Sys.

## Was du brauchst

- ENET-Kabel (OBD auf RJ45). Die üblichen Kabel haben den Widerstand eingebaut, der das
  Ethernet im Gateway aktiviert.
- Laptop mit Netzwerkbuchse oder USB-LAN-Adapter, Python 3 (ist schon installiert).

## Erster Test

1. ENET-Kabel an OBD und Laptop, **Zündung an** (Motor muss nicht laufen).
2. Etwa 30–60 s warten. Windows gibt dem Netzwerkanschluss dann selbst eine Adresse 169.254.x.x.
3. `enet_start.bat` doppelklicken, **1 = Auto suchen**. Erwartet: IP und VIN deines Autos.
4. **2 = Steuergeräte auflisten**, **3 = Fehlerspeicher DME**.

Fragt Windows beim ersten Start nach der Firewall: «Zugriff zulassen» (privates Netzwerk),
sonst kommt die Antwort des Autos nicht durch.

## Über den MHD-WLAN-Adapter (statt ENET-Kabel)

Der MHD Universal WiFi Adapter stellt beim F20 ENET über WLAN bereit. Ob er die Diagnose 1:1 durchreicht, ist
noch nicht geprüft. Test: Adapter in die OBD-Buchse, Zündung an, Laptop mit dem WLAN «MHD_…» verbinden
(Passwort laut Adapter-Anleitung), 30–60 s warten, dann `enet_start.bat` → **1 = Auto suchen**, **2 = Steuergeräte**.
Wird das Auto gefunden, kann später auch das runde Display (ESP32, WLAN) die Werte so abfragen.

## Befehle

```powershell
py bmw_enet.py suchen
py bmw_enet.py steuergeraete
py bmw_enet.py fehler --sg 12                  # DME; mehrere: --sg 10 12 29
py bmw_enet.py lesen --sg 12 --did F190        # VIN aus der DME
py bmw_enet.py did-scan --sg 12 --von 4000 --bis 4FFF
py bmw_enet.py loggen --sg 12 --liste werte_vorlage.csv --hz 5
```

Findet `suchen` nichts, die IP direkt angeben, z. B. `py bmw_enet.py --ip 169.254.1.20 steuergeraete`
(die IP siehst du in E-Sys oder ISTA), oder die eigene IP des LAN-Anschlusses mit `--lokal`.

## Messwerte finden (Ladedruck, Lambda usw.)

Die Nummern (DIDs) der Messwerte in der N55-DME sind nicht offiziell dokumentiert. Vorgehen:

1. `did-scan` über einen Bereich laufen lassen, Motor im Leerlauf. Ergebnis: CSV mit allen DIDs,
   die antworten, und ihren Rohdaten.
2. Den Scan bei anderer Drehzahl oder Temperatur wiederholen und schauen, welche Bytes sich ändern.
3. Mit den ISTA-Istwerten vergleichen, Skalierung ableiten und in `werte_vorlage.csv` eintragen
   (Byte-Position, Länge, Faktor, Offset).
4. `loggen` schreibt die Werte dann laufend in eine CSV-Datei.

Der Scan ist auf 20 Anfragen pro Sekunde begrenzt; ein Bereich von 4096 DIDs dauert etwa 3–4 Minuten.

## Fehlercodes

Angezeigt werden die BMW-Fehlercodes als Hex-Zahl mit Status (aktiv / gespeichert). Den Klartext
liefert ISTA.

## Grenzen

- Zum Protokoll (HSFZ) gibt es keine offizielle Spezifikation. Umgesetzt nach dem Scapy-Projekt
  und der Quantex-Doku. Falls das Auto anders antwortet, schick mir die Ausgabe.
- Laptop nicht dauerhaft angesteckt lassen: Bei aktivem ENET bleibt das Gateway wach.

## Menü (`enet_start.bat`)

| Punkt | Zweck |
| --- | --- |
| 1 | Auto suchen (VIN, IP) |
| 2 | Steuergeräte auflisten (mit F190/F187/F197) |
| 3 | Fehlerspeicher DME |
| 4 | Fehlerspeicher aller 23 Steuergeräte des F20, speichert `fehlerspeicher_<Datum>.txt` |
| 5 | DID-Scan DME (Bereich eingeben) |
| 6 | Messwerte loggen (`werte_vorlage.csv`) |
| 7 | Getriebe/VTG: Steuergeräte-Liste und Scan Getriebe (0x18) |

Mit dem MHD-Adapter: Laptop mit dem Adapter-WLAN verbinden, MHD-App und Display trennen (nur eine Verbindung).

## Eigene Messungen (`messungen/`)

Scans und Beobachtungen vom eigenen F20 (Fahrgestellnummer entfernt), Auswertung in `messungen/NOTIZEN.md`.
Gefundene Steuergeräte u. a.: 0x12 DME, 0x18 Getriebe (TCU), 0x19 VTG (Software «ATC350»), 0x1C (Allrad-/Fahrdynamik).
