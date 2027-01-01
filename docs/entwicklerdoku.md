---
titel: "Entwicklerdokumentation"
untertitel: "Grundlagen in C und C++ für Fahrzeugtechnik und Robotik"
tags: [C17, C++17, CAN, PID, Kinematik, Softwaretests]
---

# Entwicklerdokumentation

**KI:** Claude Opus 5.6 · **Version:** 2027-01-01

Jan Unger · Text und Grafiken [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) · Code MIT

## 1 Den Ausgangsstand prüfen

Starte im [Projektordner](https://github.com/unger-robotics/grundlagen_in_c) mit GNU Make ab 3.81, C17 und C++17.

```sh
make check
make lernen FALL=T06
make lernen2 FALL=M07
make lernen3 FALL=P20
make lernen4 FALL=K19
make lernen5 FALL=F16
make lernen6 FALL=L03
```

`make check` startet 50 Programme, vergleicht 33 Ausgaben und prüft 144 Fachfälle. Es vergleicht auch die gespeicherten Fahrspuren des [Simulators](https://www.messlabor.cloud/amr-fahrsimulator.html) mit dem C/C++-Modell. Mit `make test-simulator` wiederholst du nur diesen Vergleich.

**T06** prüft den Timeout, **M07** den Filterneustart, **P20** die Sperre über CAN-01, **K19** die Radziele, **F16** die Bewegung aus Ticks und **L03** die Rückführung.

**Arbeitsverzeichnis.** `make check` nutzt temporäre Ordner. Direkt gestartet schreiben `datei-io` und `class-person-v02` ins aktuelle Verzeichnis.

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

**Sprachgrenze.** Der C-Compiler erzeugt `can_decode.o` und `diff_drive.o`. Die C++-Tests binden das jeweilige Objekt ein. V01 und V02 integrieren ideale Radziele. S01 und S02 integrieren die Ticks aus dem Motormodell. `extern "C"` im Header erhält die C-Sprachbindung. Bei einem fehlenden Symbol zuerst die Objektdatei und die Sprachbindung prüfen.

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

**Zeitmodell.** Zwei Zyklen zu 100 ms mit je 20 ms Jitter und 10 ms Reserve ergeben 250 ms. Ab dieser Grenze oder bei negativem Alter sperrt CAN-01.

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

## 7 Die inverse Kinematik einbinden

`diff_drive_inverse` rechnet mit Radius $r = 0{,}032835$ m und Spurweite $b = 0{,}178$ m für den AMR. $v$ gilt an der Achsmitte, $\Omega$ um die Hochachse. Links ist die positive Drehrichtung (Unger 2026c).

$$
\omega_L = \frac{v - \Omega b/2}{r}, \qquad
\omega_R = \frac{v + \Omega b/2}{r}.
$$

`diff_drive_amr_targets` stoppt bei Beträgen unter 0,01 m/s und 0,01 rad/s. Sonst skaliert das Motorlimit (0 bis 100 %) beide Rohwerte. Bei einem Ziel außerhalb von ±50 rad/s verwirft die Übung das Paar.

**Probe in `bin/fahrt.c`** · Drehpunkt am linken Rad, zweimal null Ticks pro Seite.

```c
#include "diff_drive.h"
#include "wheel_control.h"
#include <stdio.h>

int main(void) {
  const DriveCommand command = {0.089F, 1, 100};
  WheelTargets targets;
  const bool valid = diff_drive_amr_targets(command, &targets);
  WheelControl drive = {0};
  WheelControlInput input = {
      .enabled = valid, .has_ticks = true, .elapsed_s = 0.02F,
      .left_target_radps = targets.left_target_radps,
      .right_target_radps = targets.right_target_radps};
  for (int step = 0; step < 2; ++step) {
    if (!wheel_control_step(&drive, wheel_pid_amr_gains(), input))
      return 1;
    printf("%d / %d\n", drive.left.pwm.motor_counts,
           drive.right.pwm.motor_counts);
  }
  return valid ? 0 : 1;
}
```

```sh
cc -std=c17 -Iinclude bin/fahrt.c src/diff_drive.c \
  src/wheel_control.c src/wheel_pid.c -lm -o bin/fahrt
./bin/fahrt
```

**K19** erwartet `0 / 0` und `0 / 35`. Verknüpfe `valid` im laufenden Modell mit der äußeren Freigabe. Fehler (`false`) und Stopp (`true`) liefern zwei Nullen. Übergib auch die Sperre an PID-01, damit die alte PWM entfällt (K20, Codex 2026, Probe 4).

<!-- Seitenumbruch -->

## 8 Von den Rädern zur Fahrzeugbewegung

`diff_drive_forward` rechnet mit einem zeitgleichen Paar `WheelSpeeds` in rad/s und der Geometrie aus Kapitel 7. Für schlupffreies Rollen gilt an der Achsmitte

$$
v = r\,\frac{\omega_L+\omega_R}{2}, \qquad
\Omega = r\,\frac{\omega_R-\omega_L}{b}.
$$

`DriveVelocity` enthält `velocity_x_mps` (vorwärts positiv) und `yaw_rate_radps` (links positiv). Der Kern rechnet in `double` und prüft den `float`-Bereich. Motorlimit und Stoppschwellen gelten nur für Fahrwünsche.

**Probe in `bin/bewegung.c`** · Zählerdifferenzen im selben Zeitfenster.

```c
#include "diff_drive.h"
#include <stdio.h>

int main(void) {
  WheelSpeeds speeds;
  DriveVelocity velocity;
  if (!diff_drive_speeds_from_ticks(10, 10, 0.020F, &speeds) ||
      !diff_drive_amr_velocity(speeds, &velocity))
    return 1;
  printf("%.6f m/s, %+.6f rad/s\n", velocity.velocity_x_mps,
         velocity.yaw_rate_radps);
  return 0;
}
```

```sh
cc -std=c17 -Iinclude bin/bewegung.c src/diff_drive.c -lm -o bin/bewegung
./bin/bewegung
```

**F16** erwartet `0.137925 m/s, +0.001450 rad/s` (Codex 2026, Probe 5). Je Seite gilt $\omega = 2\pi\,\Delta n/(N\,\Delta t)$ mit $N$ aus Kapitel 4. Gib die Zeit in Sekunden an. Zulässig sind 1 bis 100 ms und je Rad ±50 rad/s.

**Datenquelle wählen.** Der Fahrknoten berechnet `shared.ov` und `shared.ow` aus Rohwerten. `0x210` liefert bereits gefilterte Drehzahlen (Unger 2026c). Übergib sie nur nach `CAN_DECODE_OK` direkt an `diff_drive_amr_velocity`. Prüfe den Rückgabewert. Fehler (`false`) und Stillstand (`true`) liefern beide ein Nullpaar.

**Gegenprobe.** Erst die Odometrie integriert über die Zeit. **B01** vergleicht den Kreisbogen für 80 ms mit `integrate_speeds`, **B02** prüft 5 043 Fälle gegen `integrate_ticks`.

<!-- Seitenumbruch -->

## 9 Den Regelkreis schließen

**Probe in `bin/kreis.c`** · Behalte `MotorModel` und `DriveLoop` über alle Schritte. Die vorige PWM bewegt das Modell im vergangenen Fenster. Dessen Ticks bestimmen die nächste PWM.

```c
#include "drive_loop.h"
#include "motor_model.h"
#include <stdio.h>

int main(void) {
  DriveLoop loop = {0};
  MotorModel model = {0};
  DriveLoopInput input = {
      .command = {0.13134F, 0, 100}, .enabled = true,
      .has_ticks = true, .elapsed_s = 0.020F};
  for (int step = 1; step <= 4; ++step) {
    if (!motor_model_step(&model, loop.wheels.left.pwm.motor_counts,
                          loop.wheels.right.pwm.motor_counts, false))
      return 1;
    input.left_ticks = model.left.ticks;
    input.right_ticks = model.right.ticks;
    if (!drive_loop_step(&loop, input))
      return 1;
    printf("%d ms  %.6f m/s  %d\n", step * 20,
           loop.measured.velocity_x_mps, loop.wheels.right.pwm.motor_counts);
  }
  return 0;
}
```

```sh
cc -std=c17 -Iinclude bin/kreis.c src/drive_loop.c src/motor_model.c \
  src/diff_drive.c src/wheel_control.c src/wheel_pid.c -lm -o bin/kreis
./bin/kreis
```

**L03** liefert rechts 0, 35, 35 und 35 PWM-Schritte. Bei 60 ms dreht das Modell bereits, bei 80 ms erscheint der erste Tick je Rad. Die letzte Zeile zeigt `0.013793 m/s` (Codex 2026, Probe 6).

**Rückführung.** Die PI-Regler vergleichen die Rampe mit der geglätteten Drehzahl je Rad. `reference` enthält den freigegebenen Fahrwunsch nach Skalierung, `measured` die Bewegung aus Rohwerten und `filtered` die aus den Messfiltern. Für die Lage nur einmal je Fenster die Ticks integrieren.

**Sperre und Fehler.** Bei äußerer Sperre läuft die Messung weiter. Ein Fehler (`false`) löscht den Regelzustand. Verwende keine alte PWM.

<!-- Seitenumbruch -->

## 10 Eine Änderung absichern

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

## 11 Prüfen und dokumentieren

| Ziel | Prüfumfang oder Ausgabe |
| --- | --- |
| `make check` | C17 und C++17 mit `-Werror` |
| `make matrix` | Zusätzlich C23 mit C++20 und C++23 |
| `make asan` | AddressSanitizer und UndefinedBehaviorSanitizer |
| `make konventionen` | Format, ausgewählte Namen und Verträge |
| `make doku` | API unter `bin/doxygen/html/index.html` |
| `make lernuebersicht` | Eine DIN-A4-Seite im Hochformat |
| `make pdf` | Zwei Handbücher, beide Kurzinfos und Lernübersicht |

`make amr-abgleich` prüft Kinematik, PID und PWM gegen die Firmware. Setze `AMR_PROJEKT` auf den Pfad zu `amr-autonomy-lab`.

**Druckfassung** (Unger 2026b). Du brauchst Pandoc 3.15, LuaLaTeX aus TeX Live 2026 mit `siunitx` und `pdflscape`, `rsvg-convert`, Python 3, qpdf und `pdfinfo` aus Poppler.

```sh
make pdf SCHREIBEN_MD_PDF=../schreiben_md_pdf
```

Vor dem Ersetzen der Dateien in `output/pdf/` prüft `scripts/handbuecher.sh` die PDF-Struktur, Sprungziele und das Seitenformat der Lernübersicht. Prüfe danach Umbrüche und Grafiken.

**Werkzeuge.** `docs/entwicklerinfo.md` nennt die lokalen Versionen (Codex 2026, Probe 2) und die Prüfungen auf GitHub.

# Quellen

Codex (2026). *Lokale Tests.* CAN-01 (1), Werkzeuge (2), PID (3), Kinematik (4, 5) und Regelkreis (6), 29.–30.12.2026.

Unger, J. (2026a). *Grundlagen in C und C++ für Fahrzeugtechnik und Robotik.* [Basis der ersten beiden Übungen](https://github.com/unger-robotics/grundlagen_in_c/tree/15b1204), abgerufen am 29.12.2026.

Unger, J. (2026b). *Notizen als PDF im AMR-Stil.* [Vorlage 76b3b0f](https://github.com/unger-robotics/schreiben_md_pdf/tree/76b3b0f), abgerufen am 01.01.2027.

Unger, J. (2026c). *AMR-Fahrknoten 4.3.0.* `config_drive.h`, `pid_controller.hpp`, `motor_pwm.hpp`, `diff_drive_kinematics.hpp` und `main.cpp`. Lokaler Stand `325c98b7ead5`.
