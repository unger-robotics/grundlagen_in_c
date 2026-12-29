# Grundlagen in C · Hinweise zur Entwicklung

[README](README.md) und [Lernweg](docs/lernweg.md) beschreiben die lokalen Übungen. Das Projekt verwendet GNU Make und Apple Clang. Das Makefile ermittelt unter macOS das SDK über `xcrun`.

## Aufbau

- Jede Datei direkt unter `src/c/` oder `src/cpp/` hat eine eigene `main`. Make erkennt sie automatisch. Der Name ohne Endung muss über beide Sprachen hinweg eindeutig sein.
- Eigenständige Module liegen unter `src/` mit ihrer öffentlichen Schnittstelle in `include/`. Die benötigten Quelltexte und Header werden den Programmen im Makefile zugeordnet. C-Module als C übersetzen und die C-Sprachbindung in den Headern erhalten.
- [CAN-01](src/can01.c) verarbeitet simulierte Daten. Die [Zeitdemo](src/c/can01_demo.c) und die [Tests](tests/test_can01.c) benutzen dieselbe Implementierung. Das [Zeitmodell](include/can01.h) leitet den Timeout aus dem Sendezyklus von `0x110`, der Reserve für Jitter, einem tolerierten Ausfall und dem Prüftakt ab. Die [Anforderung](docs/konventionen/Fahrzeugtechnik-Robotik-Software-und-Standards.md) legt Grenzwerte und erwartete Ergebnisse fest.
- `src/funktionen.c` stellt die Rechenbeispiele bereit. Die Programme `verkettete-liste` und `test-speicher` nutzen beide `src/liste.c`.
- Die [Sensordemo](src/c/sensor_demo.c) trennt den gleitenden Median für die Anzeige vom Rohwert für CAN-01. Beide Demos verwenden denselben [C-Decoder](src/can_decode.c) für `0x110` und `0x210`. Die [Odometrie](src/odometry.cpp) trennt lokale Impulsdifferenzen von den bereits kalibrierten CAN-Drehzahlen. Die [AMR-Unterlagen](docs/amr-abgleich.md) belegen Kennungen und Fahrparameter. Demo-Eingaben, Timeout und Abstandsgrenze sind Festlegungen der Übung.

## Prüfungen

```sh
make lernen FALL=T06
make run-can01
make lernen2
make run-sensoren
make run-odometrie
make check
make konventionen
make matrix
make asan
```

Die Grundstände sind C17 und C++17. `make matrix` ergänzt C23 mit C++20 und C++23. Die Grundprogramme liegen direkt unter `bin/`, weitere Profile in Unterordnern. `make run-array` führt ein Programm aus, `make debug-array` startet LLDB. `make clean` entfernt die Build-Ausgaben.

`make test` bündelt die C- und C++-Tests. Neue Selbsttests in die betreffenden Make-Ziele aufnehmen. Ein fehlgeschlagener Test beendet das Programm mit einem Fehlerstatus. Für feste Ausgaben dient `make vergleich`. Nach `make erwartet-<name>` jede neue Soll-Datei von Hand prüfen. Adressen in `array` und `zeiger` wechseln pro Lauf.

`class-person-v02` und `datei-io` schreiben `personen.txt` und `zahlen.txt` in den Arbeitsordner. Die automatisierten Prüfungen benutzen temporäre Ordner. Generierte Dateien sind von Git ausgenommen. Siehe [Testleitfaden](docs/konventionen/Python-C-Cpp-lokal-testen-mit-Git.md).

## Stil

- Kopfzeile `// ju -- <Datum> -- <dateiname>`, UTF-8 und LF beibehalten. C und C++ mit zwei Leerzeichen gemäß [.clang-format](.clang-format) einrücken. Make-Rezepte verwenden Tabs.
- Bestehende Lernnamen erhalten. Neue Fachmodule folgen den [Namensregeln](docs/konventionen/namenskonventionen_fahrzeugtechnik_robotik.md) mit Modulpräfixen, Einheiten und englischen Fachbegriffen. Deutsche Kommentare und Umlaute beibehalten.
- Öffentliche Verträge nach den [Kommentarregeln](docs/konventionen/kommentar_konventionen_fahrzeugtechnik_robotik.md) am Header dokumentieren. Begründungen stehen bei der Entscheidung im Code.
- Warnungsfrei bauen. `make format-check` prüft auch die Testquellen. `make namen` prüft die neuen C- und C++-Module und `make doku` alle öffentlichen Header.
