---
titel: "Entwicklerdokumentation"
untertitel: "Grundlagen in C und C++ für Fahrzeugtechnik und Robotik"
tags: [C17, C++17, CAN, PID, Softwaretests]
---

# Entwicklerdokumentation

**KI:** OpenAI Codex (GPT-6) · **Version:** 2026-12-29

## 1 Den Ausgangsstand prüfen

Starte im Projektordner mit GNU Make ab 3.81 und Compilern für C17 und C++17. Auf dem Mac genügen die Xcode Command Line Tools.

```sh
make check
make lernen FALL=T06
make lernen2 FALL=M07
make lernen3 FALL=P20
```

`make check` startet 41 Programme und vergleicht 30 Ausgaben. Die 78 Fachtests prüfen CAN-01 (24), Messreihen und Odometrie (34) sowie die Regelung (20).

**T06** prüft den Timeout, **M07** den Neustart des Filters und **P20** die Sperre beider Radregler über CAN-01.

**Zeitmodell.** Zwei Intervalle zu 100 ms mit je 20 ms Jitter ergeben 240 ms (`CAN01_WAIT_MS`). Mit 10 ms Reserve sperrt CAN-01 ab 250 ms (`CAN01_TIMEOUT_MS`). Negative Alterswerte sperren ebenfalls.

> [!NOTE] Arbeitsverzeichnis
>
> `make check` prüft Dateien in temporären Ordnern. Direkt gestartet schreiben `datei-io` und `class-person-v02` in den aktuellen Ordner.

<!-- Seitenumbruch -->

## 2 Den Datenfluss verfolgen

Die Demos in `src/c/` und `src/cpp/` liefern Beispieldaten an Module in `src/`. Die Header in `include/` beschreiben Einheiten, Wertebereiche und Rückgaben.

![Zwei Wege für den Abstand und je eine Datenquelle pro Bewegungsintervall.](../images/amr-datenfluss.svg)

**CAN-Datenrahmen.** `CanFrame` enthält die numerische 11-Bit-Kennung, die tatsächliche Nutzlänge, bis zu acht Datenbytes und separate Flags. Alle Signale sind IEEE 754 binary32 in Little Endian (Unger 2026a, `include/can_decode.h`).

| Kennung | Bytes | Zyklus in ms | Nutzdaten |
| --- | ---: | ---: | --- |
| `0x110` | 4 | 100 | Abstand von 0,02 bis 4,00 m |
| `0x210` | 8 | 80 | Links, dann rechts je ±50 rad/s |

`src/can_decode.c` setzt vier Bytes zu einem `uint32_t` zusammen. `memcpy` kopiert die Bits in einen `float`. Das vermeidet einen Zugriff über einen falsch ausgerichteten Zeiger und setzt für beide Typen dieselbe Byteordnung voraus.

**Sprachgrenze.** Der C-Compiler erzeugt `can_decode.o`. Das Makefile bindet dieses Objekt auch in die C++-Programme ein. `extern "C"` im Header erhält die C-Sprachbindung. Bei einem fehlenden Symbol zuerst die Objektdatei und die Sprachbindung prüfen.

<!-- Seitenumbruch -->

## 3 Abstand und Zeit getrennt prüfen

Speichere nach `make check` diese Probe als `bin/probe.c`. Beide Aufrufe prüfen dieselbe Messung von 0,5 m (Codex 2026, Probe 1).

```c
#include "can_decode.h"
#include <stdio.h>

int main(void) {
  const CanFrame frame = {
      .id = CAN_DISTANCE_ID, .length = 4, .data = {0, 0, 0, 0x3F}};
  Can01Sample sample = {0};
  if (can_decode_distance(&frame, 249, &sample) != CAN_DECODE_OK)
    return 1;
  const int before_pct = can01_command_pct(sample, 37);
  sample.sample_age_ms = 250;
  const int after_pct = can01_command_pct(sample, 37);
  printf("%d -> %d\n", before_pct, after_pct);
  return before_pct != 37 || after_pct != 0;
}
```

```sh
cc -std=c17 -Iinclude bin/probe.c src/can01.c src/can_decode.c -o bin/probe
./bin/probe
```

**Erwartung** · `37 -> 0` bei Rückgabewert 0. `can01_command_pct` verlangt einen gültigen Rohwert über 200 mm und einen Wunsch von 0 bis 100 %. Die Sperre beim zweiten Aufruf ergibt sich allein aus dem Alter.

| Status von `can_decode_distance` | Reaktion |
| --- | --- |
| `CAN_DECODE_OK` | Abstand in mm übernehmen |
| `CAN_DECODE_IGNORED` | Empfangszeit beibehalten |
| `CAN_DECODE_BAD_LENGTH` | Alten Abstand entwerten |
| `CAN_DECODE_INVALID_SIGNAL` | Ebenso bei 4,01 m, NaN oder Unendlich |
| `CAN_DECODE_NULL` | Zeiger prüfen, Probe unverändert |

**Zeitstempel.** Merke den Empfangszeitpunkt eines Abstandstelegramms. Berechne das Alter bei jeder Prüfung aus derselben monotonen Uhr. Bei fremder Kennung, erweitertem Rahmen, Anfrage oder Fehlerrahmen läuft die Frist unverändert weiter.

<!-- Seitenumbruch -->

## 4 Messreihen und Lage fortschreiben

**Ein Eintrag je Empfang**

Initialisiere `DistanceRing` mit `{0}`. `ring_buffer_get_mm` liest die fünf Plätze in zeitlicher Reihenfolge. Index 0 bezeichnet die älteste Probe.

1. Übergib jede neue Messung einmal an `median_filter_record`. Auch 100 mm sind ein gültiger Messwert, bei dem CAN-01 die Fahrt sperrt.
2. Zwischen zwei Empfängen steigt nur das Alter. Übergib bei Timeout die gealterte Probe an `median_filter_record`. Wie bei einem ungültigen Signal leert der Aufruf den Verlauf und liefert `false`.
3. Nutze das Ergebnis von `median_filter_read_mm` nur bei `true`. Bei weniger als fünf Einträgen bleibt die Ausgabe unverändert. Ein alter Median könnte sonst wie eine neue Messung aussehen.

**Ein Schritt je Zeitintervall**

`odometry::Pose` beschreibt die Achsmitte im Startkoordinatensystem. Die x-Achse zeigt nach vorn, die y-Achse nach links. Der Gierwinkel zählt links positiv, auch über $2\pi$ hinaus (Unger 2026a, `include/odometry.hpp`).

| Eingang | Funktion | Radweg für eine Seite |
| --- | --- | --- |
| Lokale Zählerdifferenz | `integrate_ticks` | $s_i = \Delta N_i \,\pi d / N_i$ |
| CAN-Drehzahl | `integrate_speeds` | $s_i = \omega_i (d/2)\,\Delta t$ |

Für $d$ gilt 0,06567 m, für $N_i$ links 748,6 und rechts 747,2 Ticks pro Umdrehung. Der Fahrknoten kalibriert und glättet die Werte von `0x210`. Nutze das Paar nur bei `CAN_DECODE_OK`. Bei Fehler setzt der Decoder beide Ausgänge auf null.

Die Demo hält das Paar vom Intervallanfang bis zum nächsten Zeitstempel konstant. Übergib die positive Dauer in Sekunden. Aus der Differenz der Radwege und der Spurweite $b = 0{,}178$ m ergibt sich die Drehung $\Delta\psi=(s_R-s_L)/b$. `integrate` berechnet die neue Lage auf dem Kreisbogen.

> [!TIP] Stillstand vom Fehler unterscheiden
>
> Stehen beide Räder, bleibt die Lage bei positiver Dauer gleich. Eine Dauer von null liefert `std::nullopt`. Prüfe das Ergebnis vor dem Zugriff.

<!-- Seitenumbruch -->

## 5 Den Reglerkern prüfen

Der Fahrknoten arbeitet mit zwei unabhängigen Instanzen. Für einen Versuch mit einem Rad genügen `wheel_pid.h` und `src/wheel_pid.c`. Initialisiere den Zustand einmal vor der Messreihe. Für eine neue Parametrierung setzt `wheel_pid_reset` die Beiträge und die Filterhistorie zurück.

**Probe mit aktivem D-Anteil** · Speichere das Beispiel nach `make check` als `bin/regler.c`. Für den AMR-Grundstand entfällt die Zuweisung an `kd_s2_per_rad`.

```c
#include "wheel_pid.h"
#include <stdio.h>

int main(void) {
  WheelPid pid = {0};
  WheelPidGains gains = wheel_pid_amr_gains();
  gains.kd_s2_per_rad = 0.01F;
  for (int step = 0; step < 2; ++step) {
    if (!wheel_pid_step(&pid, gains, 1.0F, (float)step, 0.02F))
      return 1;
    printf("P=%+.3f I=%+.3f D=%+.3f u=%+.3f\n",
           pid.proportional, pid.integral, pid.derivative, pid.control_ratio);
  }
  return 0;
}
```

```sh
cc -std=c17 -Iinclude bin/regler.c src/wheel_pid.c -o bin/regler
./bin/regler
make lernen3 FALL=P05
```

| Zeit | Fehler in rad/s | P | I | D | Ausgang |
| --- | ---: | ---: | ---: | ---: | ---: |
| 20 ms | 1 | 0,400 | 0,002 | 0,250 | 0,652 |
| 40 ms | 0 | 0,000 | 0,002 | −0,125 | −0,123 |

**Rechenweg.** Der Fahrknoten setzt Kp = 0,4, Ki = 0,1 und Kd = 0 (Unger 2026c). Der Versuch setzt zusätzlich Kd = 0,01. Aus dem Fehler $e$ folgt $P = K_p e$. Der gewichtete I-Anteil wächst je Schritt um $K_i e \Delta t$. Begrenze ihn vor der Addition auf ±1. Begrenze anschließend auch die Summe aus P, I und D auf ±1.

Die ungefilterte Fehleränderung beträgt zuerst +50 und dann −50 rad/s². Der Tiefpass gewichtet bei 20 ms Fensterdauer und 20 ms Zeitkonstante alten und neuen Wert gleich. Ausgehend von null ergeben sich +25 und −12,5 rad/s². Das erklärt den negativen zweiten Ausgang trotz Fehler null.

<!-- Seitenumbruch -->

## 6 Zwei Radregler koppeln

`wheel_control_step` verarbeitet ein gemeinsames Zeitfenster pro Aufruf. Beginne mit `WheelControl drive = {0}` und behalte den Zustand zwischen den Aufrufen. Das Modul erhält bereits berechnete Radwünsche in rad/s und lokale Tickzuwächse (Unger 2026c, `controlTask`).

| Feld in `WheelControlInput` | Bedeutung |
| --- | --- |
| `enabled` | Äußere Freigabe für beide Räder |
| `has_ticks` | Beide Zählerdifferenzen sind verfügbar |
| `left_target_radps`, `right_target_radps` | Vorwärts positiv, vor der Rampe |
| `left_ticks`, `right_ticks` | Zuwachs seit der vorigen Ablesung |
| `elapsed_s` | Dauer in Sekunden, typisch 0,020 |

**Messung.** Pro Rad gilt $\omega = 2\pi\Delta N/(N\Delta t)$. Die Kalibrierung in `drive_calibration.h` gilt auch für die Odometrie. Übernimm 30 % der neuen Messung und 70 % des vorigen Filterwerts. `0x210` liefert nur alle 80 ms einen bereits geglätteten Wert. Das lokale Fenster dauert nominell 20 ms.

**Stellgröße.** Die Rampe ändert den Sollwert pro 20 ms um höchstens 0,1 rad/s. `wheel_control_pwm` multipliziert den normierten Ausgang mit 255 und schneidet Nachkommastellen ab. `report_counts` entspricht dem Wert für `0x220`. Für `motor_counts` gilt unterhalb von 0,08 der Wert null, ab der Grenze ein Mindestbetrag von 35.

**Fehler und Stopp.** Ein gültiger Stopp liefert `true`. Bei gesperrter Freigabe oder zwei Nullwünschen werden beide Rampen und Regler sofort zurückgesetzt. Die Messfilter laufen weiter. Bei `false` sind beide Seiten einschließlich Filter und PWM gelöscht. Das gilt auch bei fehlendem Messpaar oder einer ungültigen Dauer. Der Aufrufer muss die Freigabe neu bewerten.

> [!NOTE] Grenzen der Übung
>
> Die Übung verwirft Fenster außerhalb von 1 bis 100 ms. Die Firmware begrenzt die Dauer. Die Prüfung auf ±50 rad/s für Wünsche und rohe Messungen ist eine Übungsregel. P20 verwendet CAN-01 ausschließlich zur Freigabe einer simulierten Vorwärtsfahrt.

`make run-pid` zeigt den Lastwechsel, `make run-pid-d` denselben Versuch mit Kd = 0,01. `make -s pid-csv` liefert die PI-Messreihe. `make pid-diagramm` zeichnet alle 200 Schritte (Codex 2026, Probe 3).

<!-- Seitenumbruch -->

## 7 Eine Änderung absichern

**Grenzfall zuerst.** Prüfe vor einer Änderung an der Zeitgrenze, welche Tests den Unterschied erkennen. Z02 und T06 halten Abstand, Fahrwunsch und Signalqualität konstant. Würde CAN-01 auch bei 250 ms freigeben, meldete T06 einen Istwert von 50 % bei erwarteten 0 %.

```sh
make lernen FALL=Z02
make lernen FALL=T06
make lernen2 FALL=M07
make vergleich-can01_demo
```

**Vier Konventionen im Arbeitsablauf**

1. Beschreibe Eingaben, Sollwert und Begründung im Lernplan unter `docs/konventionen/`. Leite den Sollwert unabhängig von der Implementierung her.
2. Verwende für Fachmodule englische Namen mit Modulpräfix, etwa `can01_command_pct`. Trage die Einheit im Namen, etwa `sample_age_ms`. Bestehende Lernnamen bleiben erhalten.
3. Beschreibe öffentliche Verträge im Header auf Deutsch. Nenne Richtung und Einheit der Parameter, Fehlerfälle und den Zustand der Ausgaben bei Fehlern. Begründe im Quelltext die Entscheidung, etwa die Kopie vor dem Sortieren.
4. Ergänze einen Fall mit eindeutiger Kennung im passenden Programm unter `tests/`. Ein Fehlschlag muss einen Fehlerstatus liefern. Prüfe zunächst diesen Fall, anschließend die vollständige Sammlung ohne `FALL`.

**Neues Programm einbinden**

Eine Datei mit `main` unter `src/c/` oder `src/cpp/` erhält automatisch ein Ziel `run-<name>`. Verwende einen eindeutigen Basisnamen. Ordne gemeinsam genutzte Module und Header im Makefile allen betroffenen Zielen zu. Die bestehende Demo zeigt das Muster (Unger 2026a, `Makefile`).

```makefile
$(BIN)/can01_demo $(BIN)/test_can01: src/can01.c include/can01.h
```

Ein eigenes Testprogramm gehört in `C_TESTS` oder `CPP_TESTS` und in den Ablauf von `test-c` bzw. `test-cpp`. Nimm neue Fachmodule auch in `namen` auf.

> [!WARNING] Sollausgabe schützen
>
> `make erwartet-<name>` überschreibt die Soll-Datei. Prüfe zuerst die Differenz mit `make vergleich-<name>`. Übernimm eine neue Ausgabe erst nach einer unabhängigen Gegenrechnung. Für wechselnde Speicheradressen eignet sich ein Selbsttest.

<!-- Seitenumbruch -->

## 8 Prüfen und dokumentieren

| Ziel | Prüfumfang oder Ausgabe |
| --- | --- |
| `make check` | C17 und C++17 mit `-Werror` |
| `make matrix` | Zusätzlich C23 mit C++20 und C++23 |
| `make asan` | AddressSanitizer und UndefinedBehaviorSanitizer |
| `make konventionen` | Format, ausgewählte Namen und Verträge |
| `make doku` | API unter `bin/doxygen/html/index.html` |
| `make pdf` | Beide Handbücher unter `output/pdf/` |

`make amr-abgleich` prüft mit einer lokalen Kopie von `amr-autonomy-lab` den C17-Regler und die PWM gegen die C++-Originale. Setze `AMR_PROJEKT` auf den Projektordner. Die Standardtests laufen eigenständig.

**Druckfassung.** Lege `schreiben_md_pdf` neben das Lernprojekt oder gib den Pfad an (Unger 2026b). Verwende Pandoc ab 3.10 und XeLaTeX mit `siunitx` und `pdflscape`. Für die Grafiken und Prüfungen brauchst du `rsvg-convert`, Python 3 und qpdf.

```sh
make pdf SCHREIBEN_MD_PDF=../schreiben_md_pdf
```

Bearbeite die Texte in `docs/` und die SVGs in `images/`. `scripts/handbuecher.sh` baut in einer temporären Kopie der Vorlage. Es ersetzt die Druckfassungen nach der Prüfung beider PDFs und ihrer internen Sprungziele. Kontrolliere danach das Seitenbild.

**Lokal geprüft** (Codex 2026, Probe 2) · macOS 27.3.1 auf arm64, SDK 27.3, Apple Clang 21.0.0, GNU Make 3.81, LLVM-Werkzeuge 23.1.8, Doxygen 1.18.0, Pandoc 3.15, TeX Live 2026, rsvg-convert 2.63.5, Python 3.9.6 und qpdf 12.4.4.

# Quellen

Codex (2026). *Lokale Prüfungen mit GPT-6.* CAN-01 (1), Werkzeugversionen und Dokumentbau (2), PID-Simulation und Reglervergleich (3), 29.12.2026.

Unger, J. (2026a). *Grundlagen in C und C++ für Fahrzeugtechnik und Robotik.* [Basis der ersten beiden Übungen](https://github.com/unger-robotics/grundlagen_in_c/tree/15b1204), abgerufen am 29.12.2026.

Unger, J. (2026b). *Notizen als PDF im AMR-Stil.* [Vorlage 46c5580](https://github.com/unger-robotics/schreiben_md_pdf/tree/46c5580), abgerufen am 29.12.2026.

Unger, J. (2026c). *AMR-Fahrknoten 4.3.0.* `config_drive.h`, `pid_controller.hpp`, `motor_pwm.hpp` und `main.cpp`. Lokaler Stand `325c98b7ead5`.
