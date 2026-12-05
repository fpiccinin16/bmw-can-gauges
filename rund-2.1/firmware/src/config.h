#pragma once
// Einstellungen rundes F20-Display (Waveshare ESP32-S3-Touch-LCD-2.1)

#ifndef DEMO_MODE
#define DEMO_MODE 0
#endif
#ifndef QUELLE_MHD
#define QUELLE_MHD 0
#endif

// ---- CAN (siehe docs/schaltplan.pdf) ----
// Sicherheitsregel: immer nur mitlesen. Der TWAI-Treiber wird mit TWAI_MODE_LISTEN_ONLY
// installiert und diese Firmware enthält keinen Sendeaufruf.
#define CAN_LISTEN_ONLY 1
#define CAN_BITRATE_KBPS 500  // F20 PT-CAN (Racelogic-Angabe für F-Serie)
// RX: 12-pol. Stecker Pin 10 = GPIO 44 <- CRX des SN65HVD230.
// TX: Pin 9 = GPIO 43. Wird im Listen-only nie aktiv getrieben. Achtung: Der ROM-Bootloader
// gibt beim Start Text auf GPIO 43 aus – CTX des Transceivers deshalb fest an 3,3 V legen,
// nicht an GPIO 43 (dann kann das Board auch hardwareseitig nichts senden).
#define CAN_TX_PIN 43
#define CAN_RX_PIN 44

// Frames über USB ausgeben (nur wenn ein Terminal verbunden ist), für die spätere Auswertung
// mit dem ENET-Referenzlog. Format: t=<ms> id=<hex> dlc=<n> data=<hex>
#define CAN_SERIAL_DUMP 1

// ---- Datenquelle MHD-WLAN-Adapter (Umgebung "mhd") ----
// Das Display verbindet sich als WLAN-Client mit dem MHD Universal WiFi Adapter und fragt die DME
// über HSFZ (TCP 6801) ab. NUR LESEN: es wird ausschliesslich UDS 0x22 (Daten lesen) gesendet.
// Der Adapter erlaubt nur EINE Verbindung: Laptop und MHD-App vorher trennen.
#define MHD_SSID "MHD ENET 7ED4"        // Name des Adapter-WLANs (vom Laptop gelesen, 4.12.2026)
#define MHD_PASS ""                     // offenes WLAN ohne Passwort (laut Fabio, 4.12.2026)
#define MHD_GATEWAY_IP 192, 168, 4, 1
#define MHD_PORT 6801
#define MHD_TESTER 0xF4                 // Tester-Adresse (wie bmw_enet.py)
#define MHD_DME 0x12

// Welche DME-Kennung welchen Wert liefert: siehe src/mhd_kanaele.h (nur eigene Messungen).
// Zusätzliche Kandidaten (nur fürs Protokoll über USB, für die Suche nach dem echten Ladedruck)
#define DID_EXTRA {0x4600, 0x4601, 0x4602, 0x4436, 0x4614, 0x452A, 0x452B, 0x4611, 0x480C, 0x480D}
// Jede gelesene DID als Zeile "M;<ms>;<DID>;<hex>" über USB ausgeben (zum Mitschneiden mit dem Laptop)
#define MHD_LOG_SERIAL 1
// Ist das Mitschreibprogramm (firmware_bin/mhd_fahrt.bat) offen, zusätzlich pro Durchgang so viele
// Kennungen aus src/mhd_suchliste.h lesen (Suche nach dem Ladedruck). Mit MHD_MESSLOG läuft er auch ohne Laptop.
#define MHD_SUCHE_PRO_DURCHGANG 6
// Messprotokoll im Flash des Displays (ca. 3,3 MB = rund 2 h Fahrt mit Suchlauf). Läuft bei jedem Start
// automatisch weiter, bis der Speicher voll ist. Abholen/Löschen: 3 s drücken -> WLAN F20-UPDATE -> 192.168.4.1
#define MHD_MESSLOG 1
// Umgebungsdruck in bar für die Umrechnung Saugrohr -> relativer Ladedruck (St. Gallen ~0,94 bar)
#define P_UMGEBUNG_BAR 0.94f
