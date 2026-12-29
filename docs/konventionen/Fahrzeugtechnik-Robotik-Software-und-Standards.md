# Fahrzeugtechnik und Robotik – Software, Standards und Lernprioritäten

**Ausgabe 8 · 29. Dezember 2026** · [Grundlagen in C](../../README.md) · [Lernweg](../lernweg.md) · [Anwenderdokumentation](../anwenderdoku.md)

**Wann darf ein simulierter Antrieb den angeforderten Sollwert übernehmen?** Bei CAN-01 prüfst du eine einzige Funktion mit vorbereiteten Messwerten. Für den ersten Versuch reichen ein C17-Compiler und Make.

```sh
make lernen FALL=T03
make lernen FALL=Z01
make lernen
make run-can01
```

T03 und Z01 unterscheiden sich um genau einen Millimeter. Sage die beiden Ergebnisse vorher und prüfe sie anschließend in der Spalte `Ist/%`.

## 1. Werkzeuge und Sprachstände

| Zweck | Lokaler Stand | Prüfung |
| --- | --- | --- |
| Freigabe und Grundlagen in C | C17 | `make test-c` |
| Sprachbeispiele in C++ | C++17 | `make test-cpp` |
| Vollständiger Lauf | C17 und C++17 | `make check` |
| Vergleich der Sprachstände | C17/C++17, C23/C++20 und C23/C++23 | `make matrix` |
| Speicher und undefiniertes Verhalten | Grundstand mit ASan und UBSan | `make asan` |
| Format, Namen und Doxygen | clang-format, clang-tidy und Doxygen | `make konventionen` |

Die Vergleichsläufe übersetzen dieselben Quellen in verschiedenen Sprachmodi. CAN-01 bleibt C-Code. Für die Odometrie bindet C++ den separat als C übersetzten Decoder ein. Der [Testleitfaden](Python-C-Cpp-lokal-testen-mit-Git.md) enthält zusätzlich eine unabhängige Python-Referenz für die 16 gemeinsamen Fälle. Python, ROS 2, MATLAB und ein Mikrocontroller sind für den C-Build entbehrlich.

Die [Namensregeln](namenskonventionen_fahrzeugtechnik_robotik.md) erklären die Eingabefelder. Die [Kommentarregeln](kommentar_konventionen_fahrzeugtechnik_robotik.md) verbinden Anforderung, Vertrag und Prüffälle. Die unten aufgeführten Normen sind Lernstoff. Diese Übung beinhaltet weder eine Normbewertung noch eine Hardwareabnahme.

## 2. Standards und Richtlinien

P1 bedeutet jetzt anwenden, P2 im nächsten Schritt vertiefen und P3 bei Bedarf ergänzen.

| Dokument | Was regelt es? | Praktische Anwendung | Priorität |
|---|---|---|---|
| ISO/IEC 9899:2018 · C17 | Syntax und Verhalten der Sprache C | Datentypen, Zeiger und Ganzzahlarithmetik verstehen | P1 |
| MISRA C:2025 | Regeln und Empfehlungen zur Verwendung von C in kritischen Systemen | Typumwandlungen, Speicherzugriffe und Kontrollfluss prüfen | P2 |
| ISO 26262:2018, besonders Teil 6 | Funktionale Sicherheit bei der Entwicklung von Fahrzeugsoftware | Anforderungen mit Entwurf, Implementierung und Tests verknüpfen | P2 |
| ISO/IEC 9899:2024 · C23 | Neuere Ausgabe des C-Sprachstandards | Neue Funktionen getrennt auf Compilerunterstützung prüfen | P3 |

MISRA C:2025 deckt laut Herausgeber C11, C18 und frühere C-Versionen ab. Deshalb ist C17 für die MISRA-Übungen die geeignete Grundlage. Die Einhaltung von Codierregeln allein belegt keine funktionale Sicherheit.

## 3. Was behandelt ISO 26262 Teil 6?

**ISO 26262-6:2018 – Produktentwicklung auf Softwareebene** beschreibt, wie sicherheitsbezogene Anforderungen an Fahrzeugsoftware spezifiziert, umgesetzt und überprüft werden. Funktionale Sicherheit betrifft hier Risiken, die durch Fehlverhalten elektrischer oder elektronischer Fahrzeugsysteme entstehen können.

Die Normenreihe richtet sich an sicherheitsbezogene Systeme in Serienstraßenfahrzeugen. Am privaten Prüfstand dient der Ablauf als Lernmethode. Für den Roboter oder den Prüfstand ergibt sich daraus keine automatische Einstufung nach ISO 26262.

### Vom Sicherheitsziel zum Test

| Arbeitsschritt nach Teil 6 | Übertragung auf den CAN-Lernprüfstand | Ergebnis für das Laborheft |
|---|---|---|
| Entwicklung vorbereiten | Werkzeuge, Codierregeln und Prüfverfahren festlegen | Prüfplan |
| Software-Sicherheitsanforderungen festlegen | Definieren, wann ein Abstandswert ungültig oder veraltet ist und wie schnell die Software reagieren muss | Nummerierte Anforderung |
| Softwarearchitektur entwerfen | CAN-Empfang, Datenprüfung, Freigabe und Motorausgabe trennen | Blockdiagramm und Schnittstellen |
| Softwareeinheiten entwerfen und implementieren | Freigabefunktion mit Abstand, Gültigkeit und Datenalter als Eingaben entwickeln | [C17-Modul](../../src/can01.c) |
| Einzelne Einheiten verifizieren | Grenzwerte und Fehlerfälle mit vorgegebenen Eingaben testen | [Automatisierte Modultests](../../tests/test_can01.c) |
| Software integrieren und verifizieren | Zusammenspiel von CAN-Empfang, Zeitüberwachung und Freigabe testen | Protokoll mit Zeitstempeln |
| Eingebettete Software testen | Verhalten auf dem ESP32-S3 am abgesicherten Prüfstand überprüfen | Messkurve und Soll-Ist-Vergleich |

**Verifikation** bedeutet hier, anhand von Prüfungen nachzuweisen, dass eine festgelegte Anforderung erfüllt ist. **Rückverfolgbarkeit** bedeutet, vom Testergebnis über den Testfall bis zur ursprünglichen Anforderung zurückgehen zu können.

### CAN-01 · Freigabe für Vorwärtsfahrt

**Anforderung CAN-01.** Bei jedem Aufruf prüft die Funktion die zuletzt empfangene Nachricht. Den Fahrwunsch übernimmt sie nur, wenn alle folgenden Bedingungen erfüllt sind.

- Eine Nachricht liegt vor und ihr Signal ist gültig.
- Der Abstand beträgt mehr als 200 mm.
- Seit dem letzten Empfang von `0x110` sind mindestens 0 ms und weniger als 250 ms vergangen.
- Der Fahrwunsch ist eine ganze Zahl von 0 bis einschließlich 100 %.

In allen anderen Fällen liefert die Funktion 0 %. Start ohne Nachricht, ein ungültiges Signal und ein zu alter Messwert führen folglich zum gleichen Sollwert. Die Ursachen bleiben an den Eingabefeldern erkennbar. Ein neuer ungültiger Messwert ersetzt den vorherigen gültigen Wert. Ein fehlendes Telegramm lässt die Empfangszeit unverändert. Ein frischer gültiger Empfang ermöglicht bei erfüllten Bedingungen die erneute Freigabe.

**Prüfkette** · [Vertrag](../../include/can01.h) → [Berechnung](../../src/can01.c) → [Testtabelle in C](../../tests/test_can01.c) → `make lernen`.

| ID | Empfang | Gültig | Abstand in mm | Alter in ms | Wunsch in % | Soll in % | Prüffrage |
| --- | --- | --- | ---: | ---: | ---: | ---: | --- |
| T01 | nein | nein | 0 | 0 | 50 | 0 | Start ohne Nachricht |
| T02 | ja | ja | 201 | 249 | 50 | 50 | Beide Grenzen knapp eingehalten |
| T03 | ja | ja | 200 | 10 | 50 | 0 | Abstandsgrenze erreicht |
| T04 | ja | ja | 199 | 10 | 50 | 0 | Abstand zu klein |
| T05 | ja | nein | 500 | 10 | 50 | 0 | Fehlerhaftes Signal |
| T06 | ja | ja | 500 | 250 | 50 | 0 | Timeout erreicht |
| T07 | ja | ja | 500 | 251 | 50 | 0 | Eine Millisekunde nach dem Timeout |
| T08 | ja | ja | 500 | 50 | 50 | 50 | Halber Sendezyklus |
| T09 | ja | ja | 500 | 100 | 50 | 50 | Eine Nennperiode |
| T10 | ja | ja | 500 | 120 | 50 | 50 | Eine Periode mit 20 ms Verzögerung |
| T11 | ja | ja | 500 | 200 | 50 | 50 | Ein Telegramm fehlt, zwei Perioden vergangen |
| T12 | ja | ja | 500 | 240 | 50 | 50 | Ein Ausfall und zweimal 20 ms Verzögerung |
| T13 | ja | ja | 500 | 300 | 50 | 0 | Zwei Solltermine verpasst, noch kein neuer Empfang |
| Z01 | ja | ja | 201 | 10 | 50 | 50 | Gegenprobe zu T03 |
| Z02 | ja | ja | 500 | 249 | 50 | 50 | Gegenprobe zu T06 |
| Z03 | nein | ja | 500 | 10 | 50 | 0 | Plausible Restdaten ohne Empfang |
| E01 | ja | ja | 500 | 10 | 37 | 37 | Veränderlicher Fahrwunsch |
| E02 | ja | ja | 500 | −1 | 50 | 0 | Zeitstempel in der Zukunft |
| E03 | ja | ja | 201 | 0 | 100 | 100 | Frisch und voller Fahrwunsch |
| E04 | ja | ja | 500 | 10 | −1 | 0 | Negativer Fahrwunsch |
| E05 | ja | ja | 500 | 10 | 101 | 0 | Fahrwunsch über 100 % |
| E06 | ja | ja | −1 | 10 | 50 | 0 | Negativer Abstand |
| E07 | ja | ja | 500 | 10 | 0 | 0 | Kein Fahrwunsch |
| E08 | ja | ja | 500 | INT64_MAX | 50 | 0 | Sehr großer Alterswert |

Die 16 Grund- und Zusatzfälle T01–T13 und Z01–Z03 sind mit der Python-Referenz vergleichbar. Die acht E-Fälle prüfen ergänzend die lokale Schnittstelle. Beim Start sind die Nullen in T01 nur Initialwerte. Z03 prüft, dass auch günstige Restwerte ohne Empfang wirkungslos bleiben.

### Zeitverhalten der Simulation

Für `0x110` gilt ein Sendezyklus von 100 ms. Die Übung überbrückt ein ausgebliebenes Telegramm, erlaubt pro Intervall 20 ms zusätzliche Verzögerung und reserviert einen Prüftakt von 10 ms. Der [AMR-Abgleich](../amr-abgleich.md) belegt die Messwerte für die Rechnung `2 × (100 + 20) + 10 = 250 ms`.

Die [Demo](../../src/c/can01_demo.c) prüft alle 10 ms mit 37 % Fahrwunsch. Die 240-ms-Lücke zwischen 223 und 463 ms bleibt ohne Unterbrechung der Freigabe. Das [Zeitdiagramm](../../images/can01-zeitverlauf.svg) beginnt bei 463 ms. Zwei Nachrichten bleiben aus. Die Frist endet bei 713 ms. Der Aufruf bei 710 ms erlaubt noch 37 %, bei 720 ms beträgt der Sollwert 0 %. Der gültige Empfang bei 763 ms erlaubt bei 770 ms wieder 37 %. Der fehlerhafte Empfang bei 863 ms sperrt bereits bei 870 ms.

Der Aufrufer berechnet `sample_age_ms` bei jeder Prüfung aus zwei Zeitpunkten derselben monotonen Uhr, auch wenn keine Nachricht eintrifft. Das vorzeichenbehaftete Feld ermöglicht die Prüfung negativer Werte. Das getrennte 30-ms-Beispiel im Namensblatt verwendet eine eingeschlossene Obergrenze. Bei CAN-01 sperrt bereits die Gleichheit mit `CAN01_TIMEOUT_MS`.

Die Zeitreserve, die Anzahl tolerierter Ausfälle und die Abstandsgrenze sind Übungswerte. Die Simulation verarbeitet vorbereitete Signale. Empfang, Telegrammformat, Zeitgeberüberlauf, Aktoransteuerung, mechanischer Stillstand und Wiederanlauf an realer Hardware brauchen eigene Anforderungen und Versuche.

## 4. Zweite Iteration · Messreihen und Bewegung

Der [AMR-Abgleich](../amr-abgleich.md) belegt Kennungen, Signale und Kalibrierung anhand der lokalen Unterlagen. Die Demos verwenden vorbereitete Messreihen und greifen auf keine Hardware zu.

| Aufgabe und Vertrag | Fachliche Anforderung | Prüfgruppe |
| --- | --- | --- |
| [CAN-Dekodierung](../../include/can_decode.h) | Rahmentyp, Kennung und Nutzlänge vor dem Lesen prüfen. Nur endliche Gleitkommazahlen im zulässigen Bereich übernehmen. | [D01–D10](../../tests/test_can_decode.c) |
| [Ringpuffer](../../include/ring_buffer.h) | Fünf Werte in zeitlicher Folge ohne dynamische Speicheranforderung halten. Bei Überlauf genau den ältesten ersetzen. | [R01–R05](../../tests/test_ring_buffer.c) |
| [Medianfilter](../../include/median_filter.h) | Erst bei fünf Werten den dritten Rang ausgeben. Nach ungültiger oder veralteter Messung neu beginnen. | [M01–M07](../../tests/test_median_filter.c) |
| [Odometrie](../../include/odometry.hpp) | Radwege aus lokalen Ticks oder CAN-Drehzahlen bestimmen und die Lage der Achsmitte berechnen. Ungültige Geometrie, Zeitintervalle und nicht endliche Eingaben ablehnen. | [O01–O12](../../tests/test_odometry.cpp) |

### Eingabevertrag

| Eingang | Vertrag | Fehlerreaktion |
| --- | --- | --- |
| `0x110` · `SENSOR_RANGE` | Vier Bytes in Metern. Vor der Rundung auf mm den Sensorbereich 0,02 bis 4,00 m prüfen. Regulärer Zyklus 100 ms. | Falsche Länge, fehlendes Echo (4,01 m) oder ungültiger Wert entwerten die vorige Messung. Die nächste Prüfung von CAN-01 sperrt. |
| `0x210` · `DRIVE_WHEEL_SPEED` | Acht Bytes. Erst links, dann rechts je −50 bis +50 rad/s. Regulärer Zyklus 80 ms. | Bei einem fehlerhaften Rad das ganze Paar verwerfen. Ausschließlich bei `CAN_DECODE_OK` mit der Dauer bis zur Folgeprobe integrieren. |
| Lokale Encoder | Pro Intervall die vorzeichenbehafteten Zuwächse je Rad einmal verwenden. 748,6 Ticks links und 747,2 rechts pro Radumdrehung. | Nicht positive oder nicht endliche Kalibrierwerte führen zu `std::nullopt`. |

Beide AMR-Nachrichten verwenden klassische 11-Bit-Datenrahmen und `float32` in Little Endian. Fremde Kennungen, erweiterte Rahmen, Fernanforderungen und Fehlerrahmen erneuern den Abstand nicht. Der Aufrufer berechnet das Alter bei jeder Prüfung neu. M07 prüft, dass der Median während der Empfangslücke bis zum Timeout verfügbar bleibt. Nach dem Timeout beginnt das Fenster mit der ersten neuen Probe von vorn.

### Drei Gegenproben

- Bei M05 liefern fünf Messungen je 500 mm, dann folgen 100 mm. Der Median bleibt bei 500 mm. CAN-01 liefert schon beim ersten nahen Rohwert 0 %. Das Fenster glättet nur die Anzeige.
- Bei O09 ergeben −2 und +2 rad/s über 80 ms mit 32,835 mm Radradius und 178 mm Spurweite eine Linksdrehung um rund 0,059029 rad ohne Verschiebung der Achsmitte.
- O10 ergibt bei 7 486 Ticks links und 7 472 rechts rund 2,063084 m Geradeausfahrt. O11 zeigt die kleine Linksdrehung bei gleichen Tickzahlen. Beide Rechnungen setzen schlupffreies Rollen voraus.

Im [Lernweg](../lernweg.md) sind die Zwischenschritte zum Nachrechnen aufgeführt. Für ein Protokoll Datum, Sprachmodus, lokale Änderungen, Fall-ID, Eingaben, Sollwert, Istwert und Ergebnis festhalten. Messungen am Prüfstand gesondert kennzeichnen.

## 5. Dritte Iteration · PID-01 für die Raddrehzahlen

**Anforderung PID-01.** Für jedes vollständige Encoderfenster die gerichteten Drehzahlen beider Räder getrennt regeln. Pro Rad eine eigene Sollwertrampe, Messglättung, Fehlerhistorie und I-Summe führen. Nur bei gültigem Paar beide Ausgaben gemeinsam übernehmen. Im Grundstand gelten Kp = 0,4 s/rad, Ki = 0,1/rad und Kd = 0 s²/rad. Die Stellgrößen sind dimensionslos.

**Prüfkette** · [AMR-Parameter](../amr-abgleich.md) → [PID-Vertrag](../../include/wheel_pid.h) und [Radpaar](../../include/wheel_control.h) → [Berechnung](../../src/wheel_pid.c) und [PWM](../../src/wheel_control.c) → [Tests](../../tests/test_pid.c) → `make lernen3`.

| Fall | Eingabe oder Bedingung | Erwartung |
| --- | --- | --- |
| P01 | Zweimal 1 rad/s Abweichung, je 20 ms, AMR-Werte | 0,402 und 0,404 |
| P02 | Nur Kp = 0,25 bei −2, 0 und +1 rad/s | −0,5, 0 und +0,25 |
| P03 | Nur Ki = 2 bei +2 rad/s für 10 und 30 ms, dann Fehler null | 0,04, 0,16 und 0,16 |
| P04 | Nur Kd = 0,02 bei Fehler 1, 1 und 0 rad/s über 20, 20 und 40 ms | 0,5, 0,25 und −0,25 |
| P05 | Kd = 0,01 zusätzlich zum AMR-PI, Fehler 1 und 0 rad/s | 0,652 und −0,123 |
| P06 | Abweichung +4 und −4 rad/s bei 20 ms | Ausgang ±1, I erst 0,008, dann 0 |
| P07 | 500 Schritte mit ±5 rad/s, dann Gegenfehler von 1 rad/s | I begrenzt auf ±1, danach Ausgang ±0,598 |
| P08 | Reset nach aktivem PID | Historie null, erster Schritt wie P05 |
| P09 | Dauer 1 und 100 ms sowie außerhalb, NaN und unendlich | Beide Grenzen gültig, sonst Fehler und Reset |
| P10 | Fehlender Zeiger, unzulässige Verstärkung, Signal- oder Rechenfehler | Fehlerstatus, vorhandener Zustand gelöscht |
| P11 | Sollsprung auf 4 rad/s, zwei Fenster ohne Ticks | Rampe 0,1 und 0,2 rad/s, Motorwert 0 und 35. Mit Kd = 0,01 sind die Stellgrößen 0,0652 und 0,1181 |
| P12 | Links +1 Tick, rechts −1 Tick in 20 ms, dann null | EMA zuerst +0,125899 und −0,126135 rad/s, dann je 70 % |
| P13 | Gegenlauf, anschließend Messänderung nur links | Getrennte I-Summen, rechter Ausgang 0,203 |
| P14 | Sperre, Wiederfreigabe, beide Ziele null | Sofort PWM null bei Sperre und Nullziel, Messfilter läuft weiter |
| P15 | Betrag knapp unter und genau bei 0,08, beide Vorzeichen | Meldung jeweils Betrag 20, Motorwert Betrag 0 bzw. 35 |
| P16 | Fehlende Ticks, falsche Dauer oder unplausibler Wert auf einer Seite | Beide Seiten zurücksetzen |
| P17 | Zwei 1-ms-Fenster, rechts kein Wunsch | Links 0,005 und 0,01 rad/s, Regler erst im zweiten Schritt aktiv |
| P18 | Rechts von 9 auf 4 Ticks, links konstant | Rechts mehr als 50 PWM-Schritte Zuwachs, links Änderung von u unter 0,001 |
| P19 | Nur rechts läuft der P-Anteil über | Gesamte Ausgabe verwerfen, nächster Start wie P11 |
| P20 | CAN-01 bei 210, 230 und 250 ms, danach neuer Empfang | Beide Motorwerte 0, 35, 0 und 0. Die Rampe beginnt neu. |

Der [Lernweg](../lernweg.md) enthält Formeln und Rechenproben. P04, P05 und P11 aktivieren den D-Anteil für den Vergleich. P20 koppelt die lokale Vorwärtsfreigabe an den Antrieb. Die [Demo](../../src/c/pid_demo.c) untersucht einen synthetischen Lastwechsel ohne Hardwarezugriff.

## 6. Weiterführende Quellen

- [ISO 26262-6:2018 – Geltungsbereich und Aufgaben der Softwareentwicklung](https://www.iso.org/standard/68388.html)
- [MISRA – unterstützte C-Sprachversionen](https://misra.org.uk/misra-c/)
- [ISO/IEC 9899:2024 – C23](https://www.iso.org/standard/82075.html) und [GCC – Sprachstandards und Compileroptionen](https://gcc.gnu.org/onlinedocs/gcc/Standards.html)
