---
titel: "Anwenderdokumentation"
untertitel: "Grundlagen in C und C++ für Fahrzeugtechnik und Robotik"
tags: [C17, C++17, CAN, Robotik]
---

# Anwenderdokumentation

**KI:** OpenAI Codex (GPT-6) · **Version:** 2026-12-29

## 1 Den ersten Test starten

Ein mobiler Roboter soll mit 50 % vorwärtsfahren. Sein letzter Abstandswert beträgt 500 mm. Darf er den Fahrwunsch nach 249 ms noch übernehmen? Und eine Millisekunde später?

Öffne im Terminal den Projektordner mit `Makefile`, `src` und `tests`. Für CAN-01 brauchst du GNU Make und einen C17-Compiler. Die Odometrie braucht zusätzlich C++17. Auf dem Mac stellen die Xcode Command Line Tools diese Werkzeuge bereit.

```sh
make lernen FALL=Z02
make lernen FALL=T06
```

| Fall | Alter | Soll | Ist | Ergebnis |
| --- | ---: | ---: | ---: | --- |
| Z02 | 249 ms | 50 % | 50 % | OK |
| T06 | 250 ms | 0 % | 0 % | OK |

**Beide Tests bestehen.** Bei T06 ist die Sperre das erwartete Ergebnis. In jeder Ausgabe stehen am Ende `1 von 1 CAN-01-Tests bestanden` und in der Ergebniszeile `OK`.

Mit `make lernen` prüfst du alle 24 Fälle. Die Regeln und die Fallnummern beziehen sich auf den Programmstand `15b1204` (Unger 2026, `tests/test_can01.c`).

> [!NOTE] Lokale Simulation
>
> Du arbeitest mit vorbereiteten Daten. Die Programme öffnen keine CAN-Schnittstelle und geben keine Befehle an Motoren aus.

<!-- Seitenumbruch -->

## 2 Die Zeit bis zur Sperre verstehen

```sh
make run-can01
```

Das Abstandstelegramm `0x110` kommt normalerweise alle 100 ms. Die Übung überbrückt einen Ausfall. Zwei Intervalle mit jeweils 20 ms zusätzlicher Verzögerung dauern zusammen 240 ms. Mit einem Prüftakt von 10 ms als Reserve ergibt sich die Grenze von **250 ms** (Unger 2026, `include/can01.h`).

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

Die Demo legt jede neue Messung einmal in einem Ringpuffer mit fünf Plätzen ab. Sind alle Plätze belegt, ersetzt die nächste Probe den ältesten Wert. Der Median ist der dritte Wert der sortierten Kopie (Unger 2026, `src/median_filter.c`).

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

Die Sensoren an den Rädern heißen Encoder. Jeder Zählschritt entspricht einem Tick. Teile die gezählten Ticks durch die kalibrierte Tickzahl pro Umdrehung desselben Rads (Unger 2026, `docs/amr-abgleich.md`).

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

## 5 Fehler finden und Fortschritt festhalten

**Welcher Befehl passt zur Aufgabe?**

| Ziel | Befehl |
| --- | --- |
| Ein C-Beispiel starten | `make run-array` |
| Telegramm dekodieren | `make lernen2 FALL=D01` |
| Sechsten Puffereintrag prüfen | `make lernen2 FALL=R02` |
| Alle 34 Fälle der zweiten Übung prüfen | `make lernen2` |
| Alle Beispiele und Vergleiche prüfen | `make check` |

**Fehler eingrenzen**

- **Make findet kein Ziel.** Prüfe mit `pwd` und `ls`, ob du im Projektordner mit dem Makefile bist. Achte auf die Schreibweise von `FALL`. Bei `O10` steht zuerst der Buchstabe O für Odometrie und am Ende die Ziffer Null.
- **Unbekannter Fall.** T, Z und E gehören zu `make lernen`. D, R, M und O gehören zu `make lernen2`. Verwende jeweils eine einzelne Kennung.
- **Der Vergleich meldet Unterschiede.** Starte etwa `make vergleich-sensor_demo`. Eine Zeile mit Minus zeigt die erwartete Ausgabe, eine Zeile mit Plus die aktuelle. Vergleiche den ersten unterschiedlichen Messwert mit Schritt 5 oder 6 auf der Filterseite.

**Lernboard benutzen**

Öffne `kanban_board.html` im Browser. Wähle im Reiter **Kanban** die Gruppe **CAN, Filter und Odometrie**. Öffne eine Karte, kopiere den Make-Befehl ins Terminal und notiere deine Vorhersage und das tatsächliche Ergebnis. Verschiebe die Karte anschließend in **Erledigt**.

Das Board speichert den Fortschritt im Browserprofil. **Als PDF exportieren** öffnet den Druckdialog. **Zuruecksetzen** verwirft nach Bestätigung deine Änderungen am Board.

# Quellen

Unger, J. (2026). *Grundlagen in C und C++ für Fahrzeugtechnik und Robotik.* Programmstand `15b1204`, insbesondere `Makefile`, `tests/erwartet/` und `kanban_board.html`. [Projekt auf GitHub](https://github.com/unger-robotics/grundlagen_in_c/tree/15b1204), abgerufen am 29.12.2026.
