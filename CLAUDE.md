# Grundlagen in C · Hinweise zur Entwicklung

[README](README.md) und [Lernweg](docs/lernweg.md) beschreiben die lokalen Übungen. Das Projekt verwendet GNU Make und Apple Clang. Das Makefile ermittelt unter macOS das SDK über `xcrun`.

## Aufbau

- Jede Datei direkt unter `src/c/` oder `src/cpp/` hat eine eigene `main`. Make erkennt sie automatisch. Der Name ohne Endung muss über beide Sprachen hinweg eindeutig sein.
- Eigenständige Module liegen unter `src/` mit ihrer öffentlichen Schnittstelle in `include/`. Die benötigten Quelltexte und Header werden den Programmen im Makefile zugeordnet. C-Module als C übersetzen und die C-Sprachbindung in den Headern erhalten.
- [CAN-01](src/can01.c) verarbeitet simulierte Daten. Die [Zeitdemo](src/c/can01_demo.c) und die [Tests](tests/test_can01.c) benutzen dieselbe Implementierung. Das [Zeitmodell](include/can01.h) leitet den Timeout aus dem Sendezyklus von `0x110`, der Reserve für Jitter, einem tolerierten Ausfall und dem Prüftakt ab. Die [Anforderung](docs/konventionen/Fahrzeugtechnik-Robotik-Software-und-Standards.md) legt Grenzwerte und erwartete Ergebnisse fest.
- `src/funktionen.c` stellt die Rechenbeispiele bereit. Die Programme `verkettete-liste` und `test-speicher` nutzen beide `src/liste.c`.
- Die [Sensordemo](src/c/sensor_demo.c) trennt den gleitenden Median für die Anzeige vom Rohwert für CAN-01. Beide Demos verwenden denselben [C-Decoder](src/can_decode.c) für `0x110` und `0x210`. Die [Odometrie](src/odometry.cpp) trennt lokale Impulsdifferenzen von den bereits kalibrierten CAN-Drehzahlen. Die [AMR-Unterlagen](docs/amr-abgleich.md) belegen Kennungen und Fahrparameter. Demo-Eingaben, Timeout und Abstandsgrenze sind Festlegungen der Übung.
- [PID-01](include/wheel_pid.h) und die [Radregelung](include/wheel_control.h) bilden den 20-ms-Takt des AMR mit lokalen Encoderzuwächsen ab. Die [gemeinsame Kalibrierung](include/drive_calibration.h) gilt auch für die Odometrie. Bei Änderungen an der Simulation die [Sollausgabe](tests/erwartet/pid_demo.txt) unabhängig prüfen und mit `make pid-diagramm` die Abbildung aus den CSV-Werten regenerieren. Die AMR-Vorgabe bleibt PI, der aktive D-Anteil ist ein Vergleichsversuch mit `make run-pid-d`. `make amr-abgleich` setzt die lokale AMR-Arbeitskopie voraus.
- [KIN-01](include/diff_drive.h) übersetzt Längsgeschwindigkeit und Gierrate in zwei Radziele. Die AMR-Variante prüft den Stopp vor dem Motorlimit. Die [C-Fälle](tests/test_kinematics.c) decken auch die Übergabe an PID-01 ab. Die [C++-Gegenprobe](tests/test_motion.cpp) bindet `diff_drive.o` ein und vergleicht die ideale Bewegung mit der Odometrie. Bei Änderungen an der Geometrie die [zehn Manöver](tests/erwartet/kinematics_demo.txt), den [Lastversuch](tests/erwartet/pid_demo.txt) und die [Skizze](images/kinematik-differentialantrieb.svg) prüfen.
- [KIN-02](include/diff_drive.h) übersetzt gemessene Drehzahlen in Längsgeschwindigkeit und Gierrate. Der Tickpfad ist mit PID-01 geteilt. Bei `0x210` den Decoderstatus prüfen und direkt mit dem gefilterten Paar rechnen. Die [C-Fälle](tests/test_forward.c) und die [Bahnvergleiche](tests/test_trajectory.cpp) prüfen beide Quellen. Bei Änderungen auch [Sollausgabe](tests/erwartet/forward_demo.txt), [Skizze](images/vorwaertskinematik.svg) und [Eingabetest](tests/test_forward_cli.sh) abgleichen.
- [REG-01](include/drive_loop.h) berechnet die Ansteuerung für das nächste Fenster aus Fahrwunsch und lokalen Ticks. [Motormodell](src/motor_model.c) und Regelzustand getrennt halten. Die PID-Demo teilt sich das Modell mit dem [Fahrversuch](src/c/drive_loop_demo.c). Nach Änderungen beide Sollausgaben, den Versuch ohne Zusatzlast und die [Bahn](tests/test_drive_path.cpp) gegenprüfen. `make regelkreis-diagramm` zeichnet den Vergleich aus dem CSV neu.

## Prüfungen

```sh
make lernen FALL=T06
make run-can01
make lernen2
make run-sensoren
make run-odometrie
make lernen3
make run-pid
make vergleich-pid_demo
make lernen4
make run-kinematik
make vergleich-kinematics_demo
make lernen5
make run-vorwaertskinematik
make vergleich-forward_demo
make lernen6
make run-regelkreis
make vergleich-drive_loop_demo
make check
make konventionen
make matrix
make asan
```

Die Grundstände sind C17 und C++17. `make matrix` ergänzt C23 mit C++20 und C++23. Die Grundprogramme liegen direkt unter `bin/`, weitere Profile in Unterordnern. `make run-array` führt ein Programm aus, `make debug-array` startet LLDB. `make clean` entfernt `bin/` einschließlich der HTML-Referenz.

`make test` bündelt die C- und C++-Tests. Neue Selbsttests in die betreffenden Make-Ziele aufnehmen. Ein fehlgeschlagener Test beendet das Programm mit einem Fehlerstatus. Für feste Ausgaben dient `make vergleich`. Nach `make erwartet-<name>` jede neue Soll-Datei von Hand prüfen. Adressen in `array` und `zeiger` wechseln pro Lauf.

`class-person-v02` und `datei-io` schreiben `personen.txt` und `zahlen.txt` in den Arbeitsordner. Die automatisierten Prüfungen benutzen temporäre Ordner. Generierte Dateien sind von Git ausgenommen. Siehe [Testleitfaden](docs/konventionen/Python-C-Cpp-lokal-testen-mit-Git.md).

## Dokumentation pflegen

Die [Anwenderdokumentation](docs/anwenderdoku.md) beschreibt Versuche mit erwarteten Ergebnissen. Die [Entwicklerdokumentation](docs/entwicklerdoku.md) erklärt Datenfluss, Schnittstellen und Prüfungen. Bei Änderungen an Grenzwerten, Fall-IDs oder Ausgaben auch die [Grafiken](images/), den [Lernweg](docs/lernweg.md) und die README abgleichen.

`make doku` erzeugt die [API-Startseite](docs/api.md) und die Referenz aus den Headern. `make pdf` baut beide Handbücher, [Benutzerinfo](docs/benutzerinfo.md), [Entwicklerinfo](docs/entwicklerinfo.md) und [Lernübersicht](docs/Lernübersicht_eine-seite-din-a4.md) mit der [separaten Vorlage](https://github.com/unger-robotics/schreiben_md_pdf) in `output/pdf/`. `make lernuebersicht` baut nur die Lernübersicht. Beide Ziele prüfen, dass sie genau eine DIN-A4-Seite im Hochformat belegt. Bei Bedarf `SCHREIBEN_MD_PDF` setzen. Die [Bauanleitung](README.md#handbücher-als-pdf-erzeugen) nennt die Werkzeuge. Vor der Weitergabe alle Seiten auf Umbrüche, Tabellen und lesbare Beschriftungen prüfen. Nur die Quellen gehören ins Repository.

## Stil

- Kopfzeile `// ju -- <Datum> -- <dateiname>`, UTF-8 und LF beibehalten. C und C++ mit zwei Leerzeichen gemäß [.clang-format](.clang-format) einrücken. Make-Rezepte verwenden Tabs.
- Bestehende Lernnamen erhalten. Neue Fachmodule folgen den [Namensregeln](docs/konventionen/namenskonventionen_fahrzeugtechnik_robotik.md) mit Modulpräfixen, Einheiten und englischen Fachbegriffen. Deutsche Kommentare und Umlaute beibehalten.
- Öffentliche Verträge nach den [Kommentarregeln](docs/konventionen/kommentar_konventionen_fahrzeugtechnik_robotik.md) am Header dokumentieren. Begründungen stehen bei der Entscheidung im Code.
- Warnungsfrei bauen. `make format-check` prüft auch die Testquellen. `make namen` prüft die neuen C- und C++-Module und `make doku` alle öffentlichen Header.
