#pragma once
// ============================================================================
//  Zentrale Einstellungen – hier passt du das Projekt an.
// ============================================================================

// ---- Fahrzeug (wird normalerweise über die PlatformIO-Umgebung gesetzt) ----
#define VEHICLE_E90 1
#define VEHICLE_F20 2
#ifndef VEHICLE
#define VEHICLE VEHICLE_E90
#endif

#if VEHICLE == VEHICLE_E90
#define VEHICLE_NAME "BMW E90 330i"
#elif VEHICLE == VEHICLE_F20
#define VEHICLE_NAME "BMW F20 M135i"
#else
#error "Unbekanntes Fahrzeug"
#endif

// ---- E90 330i (2005, N52) ----
// Getriebe: 0 = Schaltgetriebe (Gang wird aus Drehzahl/Tempo berechnet), 1 = Automatik (CAN-ID 0x1D2)
#define E90_AUTOMATIC 0
// Gang-Erkennung beim Schaltgetriebe: Drehzahl pro km/h je Gang (1.–6.).
// Richtwerte für 6-Gang mit Achse 3,08 und 225/45 R17 – im Auto prüfen: auf der Seite
// "Bus-Diagnose" steht das aktuelle Verhältnis 1/min pro km/h; im jeweiligen Gang ablesen und eintragen.
#define GEAR_RPM_PER_KMH {114.5f, 65.8f, 43.7f, 32.4f, 26.3f, 22.4f}
#define GEAR_TOLERANCE 0.08f    // ±8 % um den Tabellenwert
#define GEAR_MIN_KMH 5.0f       // darunter kein Gang anzeigen

// Gaspedal (CAN-ID 0x0AA, Rohwert 16 Bit): Die DBC-Quelle gibt Faktor 0,04 an (Rohwert 2500 = 100 %),
// markiert ihn aber selbst als "noch anzupassen". Deshalb am eigenen Auto kalibrieren:
// Zündung an, Motor aus, Seite "Bus-Diagnose" -> "Pedal roh" ablesen:
//   Pedal losgelassen -> PEDAL_RAW_ZERO, Pedal ganz durchgetreten -> PEDAL_RAW_FULL
#define PEDAL_RAW_ZERO 0.0f
#define PEDAL_RAW_FULL 2500.0f

// ---- Demo-Modus: simulierte Werte für den Test am Schreibtisch ----
#ifndef DEMO_MODE
#define DEMO_MODE 0
#endif

// ---- CAN (TWAI) – Pins laut Waveshare-Wiki ----
#define CAN_TX_PIN 15
#define CAN_RX_PIN 16
#define CAN_BITRATE_KBPS 500  // PT-CAN E90/F20: 500 kbit/s (K-CAN E90: 100)

// SICHERHEIT: Listen-only = das Board sendet nichts, auch keine ACK-Bits.
// Nur ändern, wenn du genau weisst, warum (z. B. später für UDS-Abfragen).
#define CAN_LISTEN_ONLY 1

// 1 = jedes empfangene Frame über USB-Seriell ausgeben (für die Analyse am Laptop).
// Format: "t=<ms> id=<hex> dlc=<n> data=<hex bytes>"
#define CAN_SERIAL_DUMP 0

// Nach so vielen ms ohne neues Frame gilt ein Wert als veraltet (wird grau)
#define SIGNAL_TIMEOUT_MS 1000
// ... für langsam gesendete Werte (Kühlmittel, Öltemperatur, Batterie, Luftdruck)
#define SIGNAL_TIMEOUT_SLOW_MS 5000

// ---- Fehlerspeicher-Diagnose (EXPERIMENTELL) ----
// 1 = Fehlerspeicher von DME und DSC (Automatik: auch EGS) über den PT-CAN lesen/löschen (BMW KWP2000 über CAN).
// Nur während einer Abfrage schaltet das Board kurz vom Listen-only- in den Normalmodus und
// sendet Anfragen auf ID 0x6F1, danach sofort zurück. Erst testen, dann im Alltag nutzen.
#ifndef DIAG_ENABLED
#define DIAG_ENABLED 0
#endif

// ---- Externe Sensoren am I²C-Bus (Klemmen SDA/SCL, VOUT auf 3,3 V) ----
// Der Bus wird mit Touch (GT911), IO-Expander (CH422G) und RTC geteilt.
#define SENS_ADS1115 1        // 16-Bit-ADC, Adresse 0x48 (ADDR an GND)
#define SENS_IMU_MPU6050 1    // Beschleunigung, Adresse 0x68
#define SENS_GPS_UBLOX 1      // u-blox M8/M9/M10 über I²C (DDC), Adresse 0x42
#define SENS_PERIOD_MS 50     // Abfrage alle 50 ms (20 Hz)

// ADS1115-Kanäle -> siehe src/sensors/sensor_config.h (Kennlinien der Sensoren)

// IMU-Einbaulage: welche IMU-Achse zeigt nach links (quer) bzw. nach vorne (längs)?
// 0 = X, 1 = Y, 2 = Z; Vorzeichen +1/-1. Nach dem Einbau mit der Diagnose-Seite prüfen.
#define IMU_LAT_AXIS 1
#define IMU_LAT_SIGN 1
#define IMU_LONG_AXIS 0
#define IMU_LONG_SIGN 1
#define IMU_ZERO_ON_START 1   // beim Start 1 s mitteln und als Nullpunkt nehmen (Auto steht)

#define WARN_OIL_PRESS_LOW_BAR 1.0f   // Warnung bei laufendem Motor darunter
#define WARN_DIFF_HIGH_C 120.0f       // Differentialöl: Warnung darüber
#define WARN_GEARBOX_HIGH_C 120.0f    // Getriebeöl: Warnung darüber

// ---- Logging auf microSD (SPI: MOSI 11, SCK 12, MISO 13, CS über IO-Expander EXIO4) ----
#define LOG_DEFAULT_ON 1          // Standard: Logging an (über Web-Seite änderbar)
#define LOG_DEFAULT_HZ 10         // Zeilen pro Sekunde (1–20, über Web-Seite änderbar)
#define LOG_ONLY_WHEN_ACTIVE 1    // nur loggen, wenn CAN-Daten kommen (bzw. Demo läuft)
#define SD_PIN_MOSI 11
#define SD_PIN_SCK 12
#define SD_PIN_MISO 13
#define SD_CS_EXIO 4              // CS hängt am CH422G, nicht an einem GPIO

// ---- WLAN: eigener Hotspot mit Web-Seite (Werte, Einstellungen, Logs, Update) ----
#define WIFI_ENABLED 1
#define WIFI_SSID "BMW-Display"
#define WIFI_PASS "sgsmotorsport"  // mind. 8 Zeichen – bitte ändern!
// Web-Seite: mit dem Handy ins WLAN, dann http://192.168.4.1
// Sendeleistung des Hotspots: kleiner = weniger Stromspitzen und weniger Last (reicht im Auto)
#define WIFI_TX_POWER WIFI_POWER_8_5dBm

// ---- Display-Takt (RGB-Pixeltakt) ----
// Board-Standard 16 MHz. Mit aktivem WLAN teilen sich Display und WLAN die PSRAM-Bandbreite;
// das Bild kann dann flackern oder wandern. 12 MHz entlastet (ca. 23 statt 30 Bilder/s, sieht man
// bei diesen Anzeigen nicht). Dauerhafte Lösung: Espressif-"h"-Bibliotheken (platformio.ini).
// 0 = Board-Standard (16 MHz). 12 MHz führte am echten Board zu schwarzem Bild – vorerst aus.
#define LCD_PCLK_HZ 0

// I²C-Diagnose (Adressen anzeigen, ADS1115 alle 2 s neu suchen). 0 = aus wie im Stand vom 23.11.
#define SENS_I2C_DIAG 0
// WLAN-Sendeleistung reduzieren (1) oder Standard (0, Stand 23.11.)
#define WIFI_TX_REDUCE 0

// ---- Design der Oberfläche (wird normalerweise über die PlatformIO-Umgebung gesetzt) ----
// 0 = Kacheln (src/ui/ui.cpp), 1 = Pixel/LCD-Punktmatrix (src/ui/ui_pixel.cpp)
#ifndef UI_STYLE
#define UI_STYLE 0
#endif

// ---- Startbild (SGS-Motorsport-Logo) ----
#define SPLASH_MS 2500  // Anzeigedauer in ms

// ---- Warngrenzen ----
#define WARN_COOLANT_HIGH_C 112.0f
#define WARN_OIL_HIGH_C 130.0f
#define WARN_OIL_COLD_C 70.0f   // darunter: Motor noch nicht ausdrehen
#define WARN_BATT_LOW_V 12.0f   // bei laufendem Motor
#define RPM_MAX 7500.0f
#define RPM_SHIFT 6500.0f

// ---- F20 über den MHD-WLAN-Adapter (Umgebung f20_mhd) ----
// Wie beim runden Display: das Board verbindet sich als WLAN-Client mit dem MHD Universal WiFi Adapter und
// liest DME/Getriebe/VTG über HSFZ. NUR LESEN (UDS 0x22, Fehlerspeicher 0x19). Zuordnung: src/mhd/mhd_kanaele.h.
// Der eigene Hotspot (Web-Seite) läuft parallel weiter (WLAN-Modus AP+STA).
#ifndef QUELLE_MHD
#define QUELLE_MHD 0
#endif
#if QUELLE_MHD
#define MHD_SSID "MHD ENET 7ED4"        // Name des eigenen Adapter-WLANs eintragen (Endung ist pro Adapter anders)
#define MHD_PASS ""                     // MHD-WLAN ist offen
#define MHD_GATEWAY_IP 192, 168, 4, 1
#define MHD_PORT 6801
#define MHD_TESTER 0xF4
#define MHD_DME 0x12
#define DID_EXTRA {0x4600, 0x4601, 0x4602, 0x4436, 0x4614, 0x452A, 0x452B, 0x4611, 0x480C, 0x480D}
#define MHD_LOG_SERIAL 1                // "M;..."-Zeilen über USB; Suchlauf nur mit offenem Terminal
#define MHD_SUCHE_PRO_DURCHGANG 6
#define MHD_MESSLOG 0                   // eckiges Display: kein Flash-Protokoll (dafür SD-Logging)
#define P_UMGEBUNG_BAR 0.94f
#endif
