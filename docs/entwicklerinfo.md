---
titel: "Entwicklerinfo · Bauen und prüfen"
untertitel: "C17 und C++17 für den Differentialantrieb · Iteration 6"
tags: [C17, C++17, GNU Make, Softwaretests]
---

# Entwicklerinfo · Bauen und prüfen

**KI:** OpenAI Codex (GPT-6) · **Version:** 2026-12-30

**Fehler eingrenzen.** Prüfe mit `make lernen6 FALL=L03` den ersten Encoderimpuls oder mit `make lernen6 FALL=S02` die Abweichung der Bahn unter Last.

| Aufgabe | Einstieg im Quelltext |
| ------------------------ | ---------------------------------------------------- |
| Freigabe und Radziele | `src/can01.c` und `src/diff_drive.c` |
| Rampe, Filter und PI-Regler | `src/wheel_control.c` und `src/wheel_pid.c` |
| Rückführung im 20-ms-Takt | `src/drive_loop.c` und `src/motor_model.c` |
| Fahrweg aus Ticks | `src/odometry.cpp` und `tests/test_drive_path.cpp` |

**Vier Konventionen.** Leite den Sollwert her, prüfe Namen und Einheiten, beschreibe den Vertrag in `include/` und ergänze den Test. Kapitel 10 der Entwicklerdokumentation zeigt das Vorgehen.

## Welche Prüfung passt zur Änderung?

| Befehl | Umfang |
| -------------------------- | --------------------------------------------------------- |
| `make check` | 50 Programme, 33 Sollausgaben, 144 Fachtests |
| `make konventionen` | Format, Namensprüfung und API mit Doxygen |
| `make matrix asan` | Sprachstände, AddressSanitizer und UBSan |
| `make amr-abgleich` | Optionaler Vergleich mit dem lokalen AMR-Projekt |
| `make pdf` | Fünf Druckfassungen in `output/pdf/` samt A4-Prüfung |

**Code `17d86d6`.** macOS 27.3.1 (arm64), SDK 27.3, Apple Clang 21.0.0, GNU Make 3.81, Git 2.54.0, clang-format und clang-tidy 23.1.8, Doxygen 1.18.0.

**Druckwerkzeuge.** Pandoc 3.15, XeLaTeX aus TeX Live 2026, rsvg-convert 2.63.5, Python 3.9.6, qpdf 12.4.4 und pdfinfo aus Poppler 26.12.0.

**GitHub Actions** prüft den Stil mit clang-format 22 unter Linux. Unter macOS laufen Build mit `-Werror`, Programme, Ausgabevergleich und Sanitizer. Die PDFs prüfst du lokal.
