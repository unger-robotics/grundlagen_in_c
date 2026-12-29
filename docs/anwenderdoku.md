---
titel: "Anwenderdokumentation"
untertitel: "Grundlagen in C und C++ für Fahrzeugtechnik und Robotik"
tags: [C17, C++17, CAN, PID, Kinematik, Robotik]
---

# Anwenderdokumentation

**KI:** OpenAI Codex (GPT-6) · **Version:** 2026-12-29

## 1 Den ersten Test starten

Der Roboter soll mit 50 % vorwärtsfahren. Sein Abstand beträgt 500 mm. Darf er den Wunsch nach 249 ms übernehmen? Und eine Millisekunde später?

Starte im Ordner mit dem Makefile. Du brauchst GNU Make und C17, für die Odometrie auch C++17. Auf dem Mac genügen die Xcode Command Line Tools.

```sh
make lernen FALL=Z02
make lernen FALL=T06
```

| Fall | Alter | Soll | Ist | Ergebnis |
| --- | ---: | ---: | ---: | --- |
| Z02 | 249 ms | 50 % | 50 % | OK |
| T06 | 250 ms | 0 % | 0 % | OK |

**Beide Tests bestehen.** Bei T06 ist die Sperre das erwartete Ergebnis. Mit `make lernen` prüfst du alle 24 Fälle (Unger 2026a, `tests/test_can01.c`).

> [!NOTE] Lokale Simulation
>
> Die Übungen laufen lokal ohne CAN-Adapter und ohne Motoransteuerung.

<!-- Seitenumbruch -->

## 2 Die Zeit bis zur Sperre verstehen

```sh
make run-can01
```

Das Abstandstelegramm `0x110` kommt normalerweise alle 100 ms. Die Übung überbrückt einen Ausfall. Zwei Intervalle mit jeweils 20 ms zusätzlicher Verzögerung dauern zusammen 240 ms. Mit einem Prüftakt von 10 ms als Reserve ergibt sich die Grenze von **250 ms** (Unger 2026a, `include/can01.h`).

![Zwei Nachrichten fehlen. Die Prüfung bei 720 ms sperrt den Sollwert bis zur nächsten gültigen Probe.](../images/can01-zeitverlauf.svg)

**Lies die Zeitdemo von links nach rechts.** Die letzte gültige Nachricht trifft bei 463 ms ein. Bei 563 und 663 ms bleibt ein neuer Empfang aus. Die Rechneruhr läuft weiter.

| Aufruf | Rechnung für das Alter | Sollwert |
| --- | --- | ---: |
| 710 ms | 710 − 463 = 247 ms | 37 % |
| 720 ms | 720 − 463 = 257 ms | 0 % |
| 770 ms | 770 − 763 = 7 ms | 37 % |

Bei 713 ms läuft die Frist ab. Erst der Aufruf bei 720 ms kann darauf reagieren. In der Zeile steht weiter `gültig=1`, weil der empfangene Wert inhaltlich gültig war. Sein Alter sperrt die Freigabe.

**Gegenprobe.** Bei 863 ms meldet der Sensor ein fehlendes Echo. Schon bei 870 ms sperrt die Prüfung, obwohl die Nachricht erst 7 ms alt ist. Ein ungültiges Signal wirkt ab der nächsten Prüfung.

<!-- Seitenumbruch -->

## 3 Rohwert und Median vergleichen

```sh
make run-sensoren
make lernen2 FALL=M05
make lernen2 FALL=M07
```

Die Demo legt jede neue Messung einmal in einem Ringpuffer mit fünf Plätzen ab. Sind alle Plätze belegt, ersetzt die nächste Probe den ältesten Wert. Der Median ist der dritte Wert der sortierten Kopie (Unger 2026a, `src/median_filter.c`).

**Versuch.** Decke die letzten beiden Spalten ab. Bestimme für Schritt 5 und 6 zuerst den mittleren Wert, danach den Sollwert bei 37 % Fahrwunsch. „Offen“ bedeutet, dass noch keine fünf Werte für den Median vorliegen.

| Schritt | Werte im Puffer, ältester zuerst (mm) | Median | Sollwert |
| --- | --- | ---: | ---: |
| 4 | 199, 201, 900, 200 | offen | 0 % |
| 5 | 199, 201, 900, 200, 202 | 201 mm | 37 % |
| 6 | 201, 900, 200, 202, 100 | 201 mm | 0 % |
| 7 | Kein Echo, Fenster leer | offen | 0 % |
| 8 | 500 | offen | 37 % |

In Schritt 6 ergibt die sortierte Folge 100, 200, **201**, 202, 900. Der Median bleibt stabil. Das jüngste Hindernis ist aber nur 100 mm entfernt. CAN-01 prüft den Rohwert und sperrt bei höchstens 200 mm.

> [!TIP] Zwei Tests mit verschiedenen Aufgaben
>
> **M05** verwendet eine andere Messreihe. Der Median bleibt bei 500 mm. Ein neuer Rohwert von 100 mm reicht zum Sperren.
>
> **M07** lässt ein Telegramm aus. Bis zum Timeout bleibt der Verlauf erhalten. Nach dem Timeout beginnt das Fenster bei der ersten neuen Messung mit 1/5.

**Selbst prüfen.** `make lernen FALL=T03` und `make lernen FALL=Z01` unterscheiden sich nur im Abstand. Bei 200 mm bleibt der Sollwert null. Bei 201 mm übernimmt er den Wunsch von 50 %, wenn alle anderen Bedingungen stimmen.

<!-- Seitenumbruch -->

## 4 Die Bewegung des Roboters nachrechnen

```sh
make run-odometrie
make lernen2 FALL=O10
make lernen2 FALL=O09
```

Die erste Ausgabezeile zeigt Encoderimpulse. Die folgenden vier Zeilen gehören zu einem eigenen Versuch mit CAN-Drehzahlen. Beide Rechnungen starten im Ursprung. Die x-Achse zeigt nach vorn, die y-Achse nach links. Ein positiver Gierwinkel bedeutet eine Linksdrehung.

**Versuch A · Zehn Radumdrehungen**

Die Sensoren an den Rädern heißen Encoder. Jeder Zählschritt entspricht einem Tick. Teile die gezählten Ticks durch die kalibrierte Tickzahl pro Umdrehung desselben Rads (Unger 2026a, `docs/amr-abgleich.md`).

| Rad | Rechnung | Umdrehungen |
| --- | --- | ---: |
| Links | 7 486 / 748,6 | 10 |
| Rechts | 7 472 / 747,2 | 10 |

Der Durchmesser beträgt 65,67 mm. Zehn Umfänge ergeben rund **2,063084 m**. Beide Räder legen denselben Weg zurück. Der Gierwinkel bleibt null. Bei je 748 Ticks fährt das rechte Rad etwas weiter. Prüfe diese Gegenprobe mit `make lernen2 FALL=O11`.

**Versuch B · Vier Zeitintervalle**

| Zeit in ms | Links / rechts in rad/s | Beobachtung |
| --- | --- | --- |
| 0 bis 80 | +5 / +5 | 13,134 mm vorwärts |
| 80 bis 160 | −2 / +2 | Linksdrehung auf der Stelle |
| 160 bis 240 | +5 / +5 | Vorwärts in der neuen Richtung |
| 240 bis 320 | 0 / +4 | Bogen um das stehende linke Rad |

Im zweiten Intervall legen die Räder je 5,2536 mm in entgegengesetzte Richtungen zurück. Teile die Wegdifferenz von 10,5072 mm durch die Spurweite von 178 mm. Das ergibt **0,059029 rad**. In der Ausgabe ändern sich dabei weder x noch y.

Die letzte Zeile zeigt die Endlage bei x = 0,031477 m, y = 0,001239 m und einem Gierwinkel von 0,118058 rad. Die Rechnung setzt schlupffreies Rollen voraus.

<!-- Seitenumbruch -->

## 5 Die Raddrehzahlen regeln

```sh
make run-pid
make lernen3 FALL=P11
make lernen3 FALL=P18
```

Beide Räder sollen 4 rad/s erreichen. Die gestrichelte Linie zeigt den schrittweise ansteigenden Sollwert. Blau steht für das linke Rad, Orange für das rechte. Oben siehst du die geglätteten Drehzahlen, unten die Motoransteuerung in PWM-Schritten.

![Vier Sekunden Simulation. Das rechte Rad wird zwischen 1,2 und 2,4 Sekunden belastet. Bei 3,2 Sekunden fällt die Freigabe weg.](../images/pid-regelverlauf.svg)

**Anlauf.** Alle 20 ms steigt der Sollwert um 0,1 rad/s. Im ersten Schritt beträgt die Stellgröße `u` nur 0,0402. Erst ab einem Betrag von 0,08 setzt das Modell einen Motorwert. Deshalb siehst du nach 20 ms null und nach 40 ms schon 35 Schritte (Unger 2026b).

**Lastwechsel.** Vergleiche die Zeilen bei 1 200 und 1 400 ms. Rechts fällt die Drehzahl von 3,444 auf 2,903 rad/s. Um den größeren Fehler zu verringern, erhöht der rechte Regler die PWM von 75 auf 135. Links ändert sie sich nur von 85 auf 87.

**Stopp.** Bei 3 200 ms fallen beide PWM-Werte auf null. Die Räder rollen noch aus. Die Kurven stammen aus einem vereinfachten Motorversuch im Rechner (Codex 2026).

> [!TIP] Den D-Anteil ausprobieren
>
> P reagiert auf den Fehler, I summiert ihn über die Zeit, D reagiert auf die Änderung. Der AMR nutzt PI. Wiederhole die Fahrt mit `make run-pid-d`. Nach 60 ms ergeben sich mit D-Anteil 42 PWM-Schritte. Der Standardlauf liefert 35.

<!-- Seitenumbruch -->

## 6 Aus dem Fahrwunsch zwei Radziele berechnen

Die ersten Spalten zeigen die Geschwindigkeit der Achsmitte und die Gierrate. Eine positive Gierrate dreht den Roboter von oben gesehen nach links.

![Bei gleicher Gierrate wandert der Drehpunkt nach links. Vorwärts ist oben.](../images/kinematik-differentialantrieb.svg)

**Welches Rad steht still?** Die Spurweite beträgt 178 mm. Von der Achsmitte bis zum linken Rad sind es also 89 mm (Unger 2026b). Bei 1 rad/s und 0,089 m/s fällt der Drehpunkt genau auf dieses Rad. Links siehst du null, rechts 5,42104 rad/s.

```sh
make run-kinematik
./bin/kinematics_demo 0.178 1 50
make lernen4 FALL=K12
make lernen4 FALL=V01
```

**Selbst ausprobieren.** Gib Geschwindigkeit in m/s, Gierrate in rad/s und optional das Motorlimit in Prozent ein. Verwende den Dezimalpunkt. Ohne die dritte Zahl gilt 100 %. Ändere die Gierrate von 1 auf −1. Welche Spalten tauschen die Werte?

| Linksbogen | Links in rad/s | Rechts in rad/s |
| --- | ---: | ---: |
| Rohwert | 2,71052 | 8,13157 |
| Ziel bei 50 % | 1,35526 | 4,06578 |

**K12** halbiert beide Ziele. Rechts bleibt das Rad dreimal so schnell wie links. In **V01** dauert derselbe Bogen zwei Sekunden statt einer, wenn beide Räder die Ziele sofort und ohne Schlupf erreichen.

**Zurück zu Kapitel 5.** Bei 0,13134 m/s geradeaus siehst du vor der Rampe links und rechts je 4 rad/s. Vergleiche diese Ziele mit den Istwerten aus `make run-pid`.

<!-- Seitenumbruch -->

## 7 Fehler finden und Fortschritt festhalten

**Welcher Befehl passt zur Aufgabe?**

| Ziel | Befehl |
| --- | --- |
| Ein C-Beispiel starten | `make run-array` |
| Telegramm dekodieren | `make lernen2 FALL=D01` |
| Alle 34 Fälle der zweiten Übung prüfen | `make lernen2` |
| Alle 20 Reglerfälle prüfen | `make lernen3` |
| Alle 22 Fälle zur Kinematik prüfen | `make lernen4` |
| 200 Regelschritte als CSV anzeigen | `make -s pid-csv` |
| Alle Beispiele und Vergleiche prüfen | `make check` |

**Fehler eingrenzen**

- **Make findet kein Ziel.** Prüfe mit `pwd` und `ls`, ob du im Projektordner mit dem Makefile bist. Bei `O10` steht zuerst der Buchstabe O, am Ende die Ziffer Null.
- **Unbekannter Fall.** T, Z und E gehören zu `make lernen`. D, R, M und O gehören zu `make lernen2`. P gehört zu `make lernen3`, K und V zu `make lernen4`.
- **Ausgabe weicht ab.** Bei `make vergleich-pid_demo` steht ein Minus vor der erwarteten Zeile und ein Plus vor der aktuellen. Prüfe den ersten Unterschied.

**Lernboard benutzen**

Öffne `kanban_board.html` im Browser. Wähle **Kanban** und **Inverse Kinematik**. Kopiere den Befehl einer Karte ins Terminal. Notiere Vorhersage und Ergebnis und verschiebe die Karte in **Erledigt**.

Das Board speichert den Fortschritt im Browserprofil. **Als PDF exportieren** öffnet den Druckdialog. **Zuruecksetzen** verwirft nach Bestätigung deine Änderungen am Board.

# Quellen

Codex (2026). *Lastversuch.* Simulation mit `src/c/pid_demo.c`, 29.12.2026.

Unger, J. (2026a). *Grundlagen in C und C++ für Fahrzeugtechnik und Robotik.* [Basis der ersten beiden Übungen](https://github.com/unger-robotics/grundlagen_in_c/tree/15b1204), abgerufen am 29.12.2026.

Unger, J. (2026b). *AMR-Fahrknoten 4.3.0.* Lokale Konfiguration `config_drive.h`, `motor_pwm.hpp` und `diff_drive_kinematics.hpp`, Stand `325c98b7ead5`.
