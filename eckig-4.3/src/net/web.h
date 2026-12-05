#pragma once
#include <stdint.h>

// WLAN-Hotspot mit Web-Seite (http://192.168.4.1):
//   /            Live-Werte
//   /settings    Warngrenzen, Schaltdrehzahl, Logging
//   /logs        Log-Dateien herunterladen / löschen
//   /update      Firmware-Update (OTA) mit einer .bin-Datei aus PlatformIO
void web_start();
int web_clients();   // verbundene Geräte (für die Diagnose-Seite)
