---
titel: "Entwicklerdokumentation"
untertitel: "Grundlagen in C und C++ für Fahrzeugtechnik und Robotik"
tags: [C17, C++17, CAN, Softwaretests]
---

# Entwicklerdokumentation

**KI:** OpenAI Codex (GPT-6) · **Version:** 2026-12-29

## 1 Den Ausgangsstand prüfen

Starte im Projektordner mit GNU Make ab 3.81 und Compilern für C17 und C++17. Auf dem Mac genügen für die erste Prüfung die Xcode Command Line Tools. Das Makefile ermittelt den SDK-Pfad mit `xcrun`.

```sh
make check
make lernen FALL=T06
make lernen2 FALL=M07
```

Bei Stand `15b1204` startet `make check` 39 Programme und vergleicht 29 feste Ausgaben byteweise. Die Fachtests umfassen 24 Fälle für CAN-01 und 34 für Decoder, Puffer, Filter und Odometrie (Unger 2026a, `Makefile` und `tests/`).

**T06** prüft die Freigabe bei exakt 250 ms. **M07** prüft die Reaktion des Filters auf einen Ausfall und den anschließenden Timeout.

**Zeitmodell.** `CAN01_WAIT_MS` umfasst zwei Intervalle zu je 100 ms mit jeweils 20 ms Jitter. Nach 240 ms endet die Wartezeit. Mit 10 ms Taktreserve ergibt sich `CAN01_TIMEOUT_MS` von 250 ms. Ab diesem Alter sperrt CAN-01. Negative Alterswerte sperren ebenfalls.

> [!NOTE] Arbeitsverzeichnis
>
> `make check` prüft Dateizugriffe in temporären Ordnern. Beim direkten Start schreiben `datei-io` und `class-person-v02` im aktuellen Ordner in `zahlen.txt` und `personen.txt`.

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

## 5 Eine Änderung absichern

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

## 6 Prüfen und dokumentieren

| Ziel | Prüfumfang oder Ausgabe |
| --- | --- |
| `make check` | C17 und C++17 mit `-Werror` |
| `make matrix` | Zusätzlich C23 mit C++20 und C++23 |
| `make asan` | AddressSanitizer und UndefinedBehaviorSanitizer |
| `make konventionen` | Format, ausgewählte Namen und Verträge |
| `make doku` | API unter `bin/doxygen/html/index.html` |
| `make pdf` | Beide Handbücher unter `output/pdf/` |

**Fehler eingrenzen.** `make -B check` erzwingt nach einem Compilerwechsel den Neubau. `make clean` löscht `bin/` samt API-Referenz. GitHub Actions prüft das Format unter Linux mit clang-format 22 und testet unter macOS (Unger 2026a, `.github/workflows/build.yml`).

**Druckfassung.** Lege `schreiben_md_pdf` neben das Lernprojekt oder gib den Pfad an (Unger 2026b). Verwende Pandoc ab 3.10 und XeLaTeX mit `siunitx` und `pdflscape`. Für die Grafiken und Prüfungen brauchst du `rsvg-convert`, Python 3 und qpdf.

```sh
make pdf SCHREIBEN_MD_PDF=../schreiben_md_pdf
```

Bearbeite die Texte in `docs/` und die SVGs in `images/`. `scripts/handbuecher.sh` baut in einer temporären Kopie der Vorlage. Es ersetzt die Druckfassungen nach der Prüfung beider PDFs und ihrer internen Sprungziele. Kontrolliere danach das Seitenbild.

**Lokal geprüft** (Codex 2026, Probe 2) · macOS 27.3.1 auf arm64, SDK 27.3, Apple Clang 21.0.0, GNU Make 3.81, LLVM-Werkzeuge 23.1.8, Doxygen 1.18.0, Pandoc 3.15, TeX Live 2026, rsvg-convert 2.63.5, Python 3.9.6 und qpdf 12.4.4.

# Quellen

Codex (2026). *Lokale Prüfungen mit GPT-6.* C17-Beispiel (1), Werkzeugversionen und Dokumentbau (2) auf dem Mac, 29.12.2026.

Unger, J. (2026a). *Grundlagen in C und C++ für Fahrzeugtechnik und Robotik.* [Programmstand 15b1204](https://github.com/unger-robotics/grundlagen_in_c/tree/15b1204), abgerufen am 29.12.2026.

Unger, J. (2026b). *Notizen als PDF im AMR-Stil.* [Vorlage 46c5580](https://github.com/unger-robotics/schreiben_md_pdf/tree/46c5580), abgerufen am 29.12.2026.
