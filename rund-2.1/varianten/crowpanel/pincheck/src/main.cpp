// Pin-Check CrowPanel 2.1" Rotary
//
// Zweck: herausfinden, an welchen Pins der beiden UART-Stecker (ZX-MX 1,25 mm, 4-polig) welche
// GPIOs liegen. Die Elecrow-Doku nennt das nicht. Laut Beispielcode des Herstellers sind fast alle
// GPIOs durch Display, Touch, Drehregler und Hintergrundbeleuchtung belegt; übrig bleiben nur
// GPIO 0 (Boot-Taste), 19/20 (USB) und 43/44 (UART0). Einer dieser Pins-Paare liegt also an den
// Steckern.
//
// Ablauf: Jeder Kandidat blinkt der Reihe nach mit einer eigenen Anzahl Impulse (0,4 s an/0,4 s aus),
// danach 2,5 s Pause. LED mit 1 kΩ Vorwiderstand (oder Multimeter) zwischen Stecker-Pin und GND:
//   1 Impuls  = GPIO 19
//   2 Impulse = GPIO 20
//   3 Impulse = GPIO 43
// GPIO 44 wird absichtlich NICHT geschaltet: Falls dort ein USB-Seriell-Wandler sendet, würden zwei
// Ausgänge gegeneinander arbeiten. Er ist der Partner von GPIO 43 (gleicher Stecker, anderer Pin).
//
// Hinweis: Liegt USB direkt an GPIO 19/20, ist das Board nach dem Aufspielen nicht mehr per USB
// erreichbar. Zum nächsten Aufspielen: BOOT halten, RESET kurz drücken, BOOT loslassen.
// Das Programm sendet nichts auf den CAN-Bus und braucht keinen Anschluss ans Auto.

#include <Arduino.h>

static const int KANDIDATEN[] = {19, 20, 43};
static const int ANZAHL = sizeof(KANDIDATEN) / sizeof(KANDIDATEN[0]);

void setup() {
    for (int i = 0; i < ANZAHL; i++) {
        pinMode(KANDIDATEN[i], OUTPUT);
        digitalWrite(KANDIDATEN[i], LOW);
    }
}

void loop() {
    for (int i = 0; i < ANZAHL; i++) {
        for (int n = 0; n <= i; n++) {
            digitalWrite(KANDIDATEN[i], HIGH);
            delay(400);
            digitalWrite(KANDIDATEN[i], LOW);
            delay(400);
        }
        delay(2500);
    }
}
