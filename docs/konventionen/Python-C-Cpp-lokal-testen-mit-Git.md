# Python, C und C++ lokal testen und mit Git sichern

**Ausgabe 12 · 1. Januar 2027** · [Grundlagen in C](../../README.md) · [Testtabelle CAN-01](Fahrzeugtechnik-Robotik-Software-und-Standards.md)

**Ziel** ist ein reproduzierbarer Test auf dem Entwicklungsrechner. Der normale Build braucht nur den C- und C++-Compiler und GNU Make. Der Python-Vergleich in Abschnitt 3 ist optional. Alle Befehle beginnen im Projektordner mit dem [Makefile](../../Makefile).

## 1. Erster Test in C17

```sh
git rev-parse --show-toplevel
git status --short --branch --untracked-files=all
cc --version
c++ --version
make --version
make lernen FALL=T12
make lernen FALL=T06
make lernen FALL=Z02
make lernen
make run-can01
```

Bei 500 mm und gültiger Nachricht überbrückt T12 mit 240 ms einen Ausfall einschließlich Jitter. Z02 erlaubt bei 249 ms noch 50 %. T06 sperrt bei genau 250 ms, T07 bei 251 ms. Ein Filter ohne passenden Fall muss den Aufruf fehlschlagen lassen. Ohne Filter zeigt das [Testprogramm](../../tests/test_can01.c) für jeden der 24 Fälle Eingaben, Sollwert und Istwert. Die [Demo](../../src/c/can01_demo.c) stellt den Zusammenhang zwischen Datenalter und Aufrufzeitpunkt dar.

Das Makefile gibt den Sprachstand mit `-std=c17` ausdrücklich an. Ohne diese Angabe übersetzt GCC C seit Version 15 als C23 (Free Software Foundation 2026, Abschn. C23).

### Zweite Iteration ausführen

```sh
make lernen2
make lernen2 FALL=D07
make lernen2 FALL=R02
make lernen2 FALL=M05
make lernen2 FALL=M07
make lernen2 FALL=O03
make lernen2 FALL=O10
make lernen2 FALL=O11
make run-sensoren
make run-odometrie
```

Der Anfangsbuchstabe wählt die Prüfgruppe. D steht für Dekodierung, R für Ringpuffer, M für Median und O für Odometrie. `make lernen2` ohne Filter startet alle 34 Fälle. Eine unbekannte Nummer oder Gruppe führt zu einem Fehlerstatus. Verwende `FALL` nur für die Lernziele und die einzelnen Modulprüfungen. Für eine vollständige Prüfung den Filter weglassen.

Vergleiche bei Änderungen am [AMR-Modell](../amr-abgleich.md) zuerst Kennung, Länge und Signale mit der DBC und den sendenden Knoten. Prüfe danach für O10 und O11 den Raddurchmesser, die Spurweite und beide Tickzahlen in `config_drive.h`. Die lokalen Fälle verwenden feste Erwartungen. Sie lesen die Firmware beim Bauen nicht ein.

### Dritte Iteration ausführen

```sh
make lernen3
make lernen3 FALL=P05
make lernen3 FALL=P11
make lernen3 FALL=P20
make run-pid
make run-pid-d
make vergleich-pid_demo
```

`make lernen3` prüft P01–P20. Die [Tabelle PID-01](Fahrzeugtechnik-Robotik-Software-und-Standards.md) nennt die Sollwerte. P05 prüft den vollständigen PID mit aktivem D-Anteil, P11 den Anlauf mit den AMR-Werten und P20 die Freigabe am Timeout. `make lernen3 FALL=P00` muss mit Fehlerstatus abbrechen. Die Prüfungen verwenden vorbereitete Eingaben und benötigen keinen Zugriff auf die Firmware.

Vergleiche bei Änderungen zuerst die ersten zwei Zeilen der [Simulation](../../tests/erwartet/pid_demo.txt) mit der Rechnung im [Lernweg](../lernweg.md). Bei neuer Simulation die 200 Datenzeilen mit `make -s pid-csv` prüfen und dann mit `make pid-diagramm` die Abbildung neu erzeugen. Das Diagramm benötigt Python 3 und dessen Standardbibliothek.

**Optionaler AMR-Abgleich.** `make amr-abgleich` vergleicht 100 000 Regelschritte und 30 001 PWM-Wertepaare mit [den Originalfunktionen](../amr-abgleich.md). Setze `AMR_PROJEKT` auf eine lokale Arbeitskopie von `amr-autonomy-lab`. Abweichungen der Parameter, des Takts oder der Kalibrierung, absolute Reglerfehler über 0,00001 und abweichende PWM-Werte führen zu einem Fehlerstatus. Der gesonderte Vergleich ist von `make check` unabhängig.

### Vierte Iteration ausführen

```sh
make lernen4
make lernen4 FALL=K06
make lernen4 FALL=K11
make lernen4 FALL=K20
make lernen4 FALL=V01
make run-kinematik
./bin/kinematics_demo 0.178 1 50
make vergleich-kinematics_demo
```

`make lernen4` führt die [20 C-Fälle](../../tests/test_kinematics.c) und die [zwei C++-Gegenproben](../../tests/test_motion.cpp) aus. K06 hält das Innenrad an. K11 prüft die Stoppschwellen und K20 das Abschalten beider Regler. V01 vergleicht denselben Bogen bei 100 und 50 %. Eine unbekannte Nummer wie `K21` und eine fremde Gruppe wie `P01` müssen bei `lernen4` fehlschlagen.

Vergleiche bei Änderungen zuerst die zehn Zeilen der [Sollausgabe](../../tests/erwartet/kinematics_demo.txt) mit der [Rechnung im Lernweg](../lernweg.md). Die Demo akzeptiert zwei Zahlen mit Dezimalpunkt und optional das Motorlimit. Der [Eingabetest](../../tests/test_kinematics_cli.sh) prüft bei `make test-c` die einzeln eingegebenen Manöver. Ein Aufruf mit `0,178` oder `nan` muss einen Fehlerstatus liefern. In der C-Funktion liefern ungültige Daten `false`, ein gültiger Stopp liefert `true`.

`make amr-abgleich` prüft zusätzlich zur Regelung 2 025 rohe Drehzahlpaare und 10 125 skalierte Zielpaare mit dem [lokalen Fahrknoten](../amr-abgleich.md). Dabei gilt eine absolute Toleranz von 0,000005 rad/s. Beim Kinematikvergleich werden die externen Firmwareheader als Systemheader eingebunden. Für die eigenen Quellen bleibt `-Werror` aktiv.

### Fünfte Iteration ausführen

```sh
make lernen5
make lernen5 FALL=F06
make lernen5 FALL=F16
make lernen5 FALL=F20
make lernen5 FALL=B01
make run-vorwaertskinematik
./bin/forward_demo 2 6
./bin/forward_demo --ticks 10 10 20
make vergleich-forward_demo
```

`make lernen5` führt [F01–F20](../../tests/test_forward.c) und [B01–B02](../../tests/test_trajectory.cpp) aus. F06 prüft das langsame Ausrollen. F16 prüft die Kalibrierung je Rad. F20 vergleicht Rohwerte und den ersten Filterschritt. B01 rechnet den Kreisbogen unabhängig nach. B02 prüft in 5 043 Fenstern, dass dieselben Ticks bei verschiedener Dauer zur selben Endlage führen. Eine unbekannte Nummer wie `F21` oder eine fremde Gruppe wie `V01` muss fehlschlagen.

Rechne für die [Sollausgabe](../../tests/erwartet/forward_demo.txt) zuerst den Mittelwert und die Differenz der Umfangsgeschwindigkeiten nach. Der [Lernweg](../lernweg.md) erklärt die Vorzeichen. Der [Eingabetest](../../tests/test_forward_cli.sh) prüft in `make test-c` beide Aufrufarten. Die Demo liefert Status 0 bei Erfolg, 1 für Werte außerhalb des zugelassenen Bereichs und 2 bei einem fehlerhaften Aufruf wie `2,0 6`, `2 nan` oder `--ticks 1.5 2 20`.

`make amr-abgleich` prüft zusätzlich 10 201 Radpaare anhand der Geschwindigkeitsformeln aus `controlTask` und je eines Schritts der Originalfunktion `updateOdometry`. Die [Vergleichsgrenzen](../amr-abgleich.md) beziehen sich auf die Rechengenauigkeit bei simulierten Eingaben.

### Sechste Iteration ausführen

```sh
make lernen6
make lernen6 FALL=L03
make lernen6 FALL=L08
make lernen6 FALL=L13
make lernen6 FALL=S02
make run-regelkreis
./bin/drive_loop_demo --no-load
make -s regelkreis-csv > bin/regelkreis.csv
make vergleich-drive_loop_demo
```

`make lernen6` startet [20 C-Fälle](../../tests/test_drive_loop.c) und [zwei C++-Fahrversuche](../../tests/test_drive_path.cpp). L03 trennt Rechenzeitpunkt und Wirkung der PWM, L08 prüft die Totzone und L13 die Sperre mit Neustart. S02 vergleicht den seitlichen Versatz anhand der Tickzuwächse. `L21`, `S03` und `F01` müssen bei `lernen6` fehlschlagen.

Der [Aufruftest](../../tests/test_drive_loop_cli.sh) prüft für `--csv` und `--csv --no-load` jeweils 200 Schritte mit je 20 Spalten. Ungültige oder doppelte Optionen liefern Status 2. Die [Sollausgabe](../../tests/erwartet/drive_loop_demo.txt) lässt sich aus den Radwegen und der [Rechnung im Lernweg](../lernweg.md) kontrollieren. Prüfe bei Änderungen am gemeinsamen Modell auch `make vergleich-pid_demo`. Erzeuge erst danach mit `make regelkreis-diagramm` und `make pid-diagramm` die Abbildungen.

Der optionale [Abgleich](../../tests/loop_reference.cpp) in `make amr-abgleich` prüft 600 Fenster in sechs Abschnitten. Pro Rad müssen der Meldewert und die Motor-PWM exakt mit den lokalen Firmwarefunktionen übereinstimmen.

## 2. Prüfungen gezielt auswählen

| Befehl | Umfang |
| --- | --- |
| `make` oder `make all` | Alle Programme bauen |
| `make lernen` oder `make test-can01` | Nur CAN-01 prüfen |
| `make test-can-decode` | D01–D10 einschließlich Float32-Bytefolge, Echoausfall und ungültiger Raddrehzahlen |
| `make test-ringpuffer` | R01–R05 einschließlich 1000 Einträgen |
| `make test-median` | M01–M07 einschließlich Rohwertreaktion und Neustart nach Empfangsausfall |
| `make test-odometrie` | O01–O12 einschließlich CAN-Übergang von C nach C++, Radkalibrierung und Zeitintervallen |
| `make test-pid` | PID-01 mit P01–P20, beide Drehrichtungen, Last, Fehler, Stopp und Wiederanlauf |
| `make test-kinematik` | K01–K20 von der reinen Geometrie bis zur Kopplung mit PID-01 |
| `make test-bewegung` | V01 und V02, ideale Radziele mit der Odometrie integrieren |
| `make test-vorwaertskinematik` | F01–F20 einschließlich Decoder, Encoder und Messfilter |
| `make test-bahn` | B01 und B02, Radpaare und Zählerdifferenzen mit der Odometrie vergleichen |
| `make test-regelkreis` | L01–L20 vom Rampenstart bis zur Laststörung |
| `make test-fahrversuch` | S01 und S02, geregelte Fahrt und Vergleich mit der Vorsteuerung |
| `make test-c` | CAN-01, Decoder, Ringpuffer, Median, Raddrehzahlregelung, Kinematik, Regelkreis, Ganzzahlfunktionen, Speicher, Liste und C-Dateiausgabe |
| `make test-cpp` | Dateiausgabe der Person-Klasse, Polymorphie, Odometrie mit C-Decoder und Gegenproben mit KIN-01, KIN-02 und REG-01 |
| `make test` | Beide Testgruppen ausführen |
| `make vergleich` | Ausgaben mit den [Sollwerten](../../tests/erwartet/) abgleichen |
| `make vergleich-sensor_demo` | [Rohwert und Anzeige](../../tests/erwartet/sensor_demo.txt) vergleichen |
| `make vergleich-odometry_demo` | [Encoderprobe und vier CAN-Intervalle](../../tests/erwartet/odometry_demo.txt) vergleichen |
| `make vergleich-forward_demo` | Zehn Manöver und je ein CAN- und Encoderbeispiel vergleichen |
| `make vergleich-drive_loop_demo` | Vier Sekunden des Lastversuchs mit einer CAN-01-Sperre vergleichen |
| `make vergleich-can01_demo` | Ausschließlich den Zeitverlauf vergleichen |
| `make check` | Bauen, testen, Ausgaben vergleichen und auch Programme ohne feste Ausgabe starten |
| `make matrix` | Vollständigen Lauf mit C17/C++17, C23/C++20 und C23/C++23 wiederholen |
| `make asan` | Vollständigen Lauf mit AddressSanitizer und UndefinedBehaviorSanitizer ausführen |
| `make konventionen` | Format, ausgewählte Bezeichner und öffentliche Schnittstellen prüfen |
| `make doku` | Die [API-Übersicht](../api.md) und die öffentlichen Header mit Doxygen als HTML aufbereiten |
| `make lernuebersicht` | Die [Lernübersicht](../Lernübersicht_eine-seite-din-a4.md) bauen und auf genau eine DIN-A4-Seite im Hochformat prüfen |
| `make pdf` | Zusätzlich [Benutzerinfo](../benutzerinfo.md), [Entwicklerinfo](../entwicklerinfo.md) und beide Handbücher bauen. PDF-Struktur und Sprungziele aller fünf Ausgaben prüfen |
| `make clean` | Das erzeugte Verzeichnis `bin/` mit allen Varianten und der HTML-Dokumentation entfernen |

**Für einen einzelnen Fehler** zuerst die Fall-ID oder den Programmnamen eingrenzen. Bei einem Rechenfehler etwa `make run-test-bibliothek` verwenden. Für einen geänderten Sollwert zuerst die Ausgabe fachlich prüfen. `make erwartet-<name>` überschreibt die betreffende Soll-Datei. Danach ihren Inhalt und den Git-Diff kontrollieren. Der [Dateitest](../../tests/test_datei.sh) prüft zusätzlich den Dateiinhalt und den Fehlerfall eines blockierten Pfades.

Der Grundstand liegt direkt unter `bin/`. Vergleichsläufe nutzen etwa `bin/c23-c++20/` und `bin/c17-c++17-address,undefined/`. Bei einem Wechsel des Compilers oder eigenen Warnoptionen mit `make -B check` neu bauen. Sprachmodi über `C_STD` und `CXX_STD` wählen, zum Beispiel `make check C_STD=c23 CXX_STD=c++20`.

**Dokumentation prüfen.** Öffne nach `make doku` die Datei `bin/doxygen/html/index.html` und folge dem Verweis auf die geänderte Funktion. Die [PDF-Werkzeuge](../../README.md#handbücher-als-pdf-erzeugen) sind nur für `make pdf` und `make lernuebersicht` erforderlich. Vergleiche die Beispielausgaben in `output/pdf/` mit den entsprechenden Einzeltests. Prüfe das Zeitdiagramm anhand von `make run-can01` und die Radwege anhand von `make run-odometrie`.

## 3. Optionale Gegenprobe mit Python 3

Die folgende Referenz verwendet einen festen Fahrwunsch von 50 %. Sie prüft ausschließlich die 16 gemeinsamen Fälle. Vergleiche die letzten beiden Zahlen jeder Zeile mit den Spalten `Soll/%` und `Ist/%` aus `make lernen`. Die acht E-Fälle sind zusätzliche Prüfungen in C.

```bash
python3 - <<'PY'
"""Vergleiche die CAN-01-Referenz mit festen Erwartungswerten."""

STOP_DISTANCE_MM = 200
TIMEOUT_MS = 250  # Fester Sollwert aus der Anforderung, unabhängig vom C-Ausdruck.
REQUEST_PCT = 50


def reference_command_pct(
    has_sample: bool, is_sample_valid: bool, distance_mm: int, sample_age_ms: int
) -> int:
    """Liefere den Sollwert in Prozent für die Übung CAN-01.

    Abstand und Alter sind ganze Zahlen in mm und ms.
    Ein negatives Alter sperrt die Freigabe.
    Ohne Nachricht haben Abstand und Alter keine Bedeutung.
    """
    if not has_sample or not is_sample_valid:
        return 0
    if distance_mm <= STOP_DISTANCE_MM or not 0 <= sample_age_ms < TIMEOUT_MS:
        return 0
    return REQUEST_PCT


# ID, Empfang, Signal gültig, Abstand in mm, Alter in ms, Soll in %
cases = [
    ("T01", False, False, 0, 0, 0),
    ("T02", True, True, 201, 249, 50),
    ("T03", True, True, 200, 10, 0),
    ("T04", True, True, 199, 10, 0),
    ("T05", True, False, 500, 10, 0),
    ("T06", True, True, 500, 250, 0),
    ("T07", True, True, 500, 251, 0),
    ("T08", True, True, 500, 50, 50),
    ("T09", True, True, 500, 100, 50),
    ("T10", True, True, 500, 120, 50),
    ("T11", True, True, 500, 200, 50),
    ("T12", True, True, 500, 240, 50),
    ("T13", True, True, 500, 300, 0),
    ("Z01", True, True, 201, 10, 50),
    ("Z02", True, True, 500, 249, 50),
    ("Z03", False, True, 500, 10, 0),
]

failures = 0
for case_id, *inputs, expected_pct in cases:
    actual_pct = reference_command_pct(*inputs)
    passed = actual_pct == expected_pct
    failures += int(not passed)
    print(case_id, "OK" if passed else "FEHLER", expected_pct, actual_pct)
raise SystemExit(1 if failures else 0)
PY
```

Erwartet werden 16 Zeilen mit `OK` und Exitcode 0. Das Beispiel braucht keine Pakete. Es prüft seine eigene Rechnung. Nur der C-Test ruft [can01_command_pct](../../src/can01.c) auf.

## 4. Fehler gezielt eingrenzen

| Beobachtung | Nächster Schritt |
| --- | --- |
| T03 oder T06 erlaubt die Fahrt | Im [Header](../../include/can01.h) die beiden Ausschaltgrenzen nachlesen. Danach Z01 bzw. Z02 als Gegenprobe ausführen. |
| E01 liefert 50 statt 37 | Prüfen, ob ein konstanter Wert anstelle von `requested_pct` zurückgegeben wird. |
| Z03 liefert einen positiven Wert | `has_sample` und `is_sample_valid` getrennt prüfen. |
| Test läuft mit unerwartetem Standard | Compilerzeile mit `make -Bn lernen` ansehen. |
| Formatfehler | `make format-check` ausführen und nur die betroffene Datei mit `clang-format -i DATEI` formatieren. |
| Fehlendes Prüfwerkzeug | `clang-format --version`, `clang-tidy --version` und `doxygen --version` prüfen. Den Pfad zu clang-tidy bei Bedarf über `CLANG_TIDY` setzen. |
| PWM bleibt beim ersten Schritt null | P11 und P15 prüfen. Die Stellgröße 0,0402 liegt unter der Totzone von 0,08. |
| Rad dreht im Modell nach der Sperre weiter | Bei 3 200 ms müssen beide PWM-Werte null sein. Die Drehzahl klingt durch Motorträgheit und Filter ab. |
| Beide Radziele sind null | Prüfe `motor_limit_pct`. Die Nullinitialisierung setzt auch das Motorlimit auf 0 %. Prüfe danach den Rückgabewert und K10. |
| Bei einer Linksdrehung ist das rechte Rad langsamer | Prüfe die Reihenfolge der Räder, das Vorzeichen der Gierrate und K04 bis K06. |
| Gierwinkel zählt nach dem Stopp weiter | Mit L14 prüfen, ob die Motor-PWM null ist und die Encoder das Ausrollen erfassen. |
| Fehler im Header | `make doku` ausführen und die gemeldeten Parameter oder Rückgabewerte abgleichen. |

## 5. Lokalen Git-Stand kontrollieren

```sh
git diff --check
git diff --stat
git status --short --untracked-files=all
git diff --cached --check
git diff --cached
```

`git diff` erfasst keine neuen, unversionierten Dateien. Prüfe deshalb immer auch die Statusliste. Wenn eine Änderung später gesichert werden soll, wähle zusammengehörige Quelltexte, Header, Tests, Sollwerte und Leitfäden vor einem lokalen Commit gezielt aus. Prüfe die gesamte vorgemerkte Änderung. Die Prüfungen selbst ändern weder den Git-Index noch die Historie.

Siehe auch die [Namensregeln](namenskonventionen_fahrzeugtechnik_robotik.md) und die [Kommentarregeln](kommentar_konventionen_fahrzeugtechnik_robotik.md).

# Quellen

Alle Webseiten abgerufen am 01.01.2027.

Free Software Foundation (2026): *C Standards Support in GCC.* GNU Project, Stand 21.07.2026. Online unter [gcc.gnu.org](https://gcc.gnu.org/projects/c-status.html).
