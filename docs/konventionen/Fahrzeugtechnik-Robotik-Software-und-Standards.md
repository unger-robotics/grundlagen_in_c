# Fahrzeugtechnik und Robotik – Software, Standards und Lernprioritäten

**Ausgabe 12 · 1. Januar 2027** · [Grundlagen in C](../../README.md) · [Lernweg](../lernweg.md) · [Anwenderdokumentation](../anwenderdoku.md)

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
| ISO/IEC 9899:2018 · C17 (Free Software Foundation o. J.) | Syntax und Verhalten der Sprache C | Datentypen, Zeiger und Ganzzahlarithmetik verstehen | P1 |
| MISRA C:2025 | Regeln und Empfehlungen zur Verwendung von C in kritischen Systemen | Typumwandlungen, Speicherzugriffe und Kontrollfluss prüfen | P2 |
| ISO 26262:2018, besonders Teil 6 | Funktionale Sicherheit bei der Entwicklung von Fahrzeugsoftware | Anforderungen mit Entwurf, Implementierung und Tests verknüpfen | P2 |
| ISO/IEC 9899:2024 · C23 (Free Software Foundation o. J.) | Neuere Ausgabe des C-Sprachstandards | Neue Funktionen getrennt auf Compilerunterstützung prüfen | P3 |

MISRA C:2025 deckt laut Herausgeber C11, C18 und frühere C-Versionen ab (MISRA o. J.). Deshalb ist C17 für die MISRA-Übungen die geeignete Grundlage. Die Einhaltung von Codierregeln allein belegt keine funktionale Sicherheit.

## 3. Was behandelt ISO 26262 Teil 6?

**ISO 26262-6:2018 – Produktentwicklung auf Softwareebene** beschreibt, wie sicherheitsbezogene Anforderungen an Fahrzeugsoftware spezifiziert, umgesetzt und überprüft werden. Funktionale Sicherheit betrifft hier Risiken, die durch Fehlverhalten elektrischer oder elektronischer Fahrzeugsysteme entstehen können.

Gelesen sind nur Inhaltsverzeichnis und Katalogeintrag der Norm. Die Normenreihe richtet sich an sicherheitsbezogene Systeme in Serienstraßenfahrzeugen (ISO 26262-6:2018, Katalogeintrag). Am privaten Prüfstand dient der Ablauf als Lernmethode. Für den Roboter oder den Prüfstand ergibt sich daraus keine automatische Einstufung nach ISO 26262.

### Vom Sicherheitsziel zum Test

Die linke Spalte folgt den Abschnitten 5 bis 11 der Norm (ISO 26262-6:2018, Inhaltsverzeichnis), die Übertragung ist [KI-Ergänzung]:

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

## 6. Vierte Iteration · Inverse Kinematik KIN-01

**Anforderung KIN-01.** Für eine vorgegebene Längsgeschwindigkeit der Achsmitte und eine Gierrate die beiden gerichteten Raddrehzahlen vor der Rampe von PID-01 bestimmen. Beide Radien sind gleich, x zeigt nach vorn, y nach links, z nach oben. Bei positiver Gierrate ist das rechte Ziel größer als das linke, solange das Motorlimit positiv ist und kein Stopp greift.

**Prüfkette** · [Geometrie und Firmware](../amr-abgleich.md) → [Vertrag](../../include/diff_drive.h) → [C17-Berechnung](../../src/diff_drive.c) → [K01–K20](../../tests/test_kinematics.c) und [V01–V02](../../tests/test_motion.cpp) → `make lernen4`.

Zur reinen Umrechnung links die Gierrate mal halbe Spurweite von der Längsgeschwindigkeit abziehen, rechts addieren und durch den Radradius teilen. Die AMR-Variante prüft den Stopp vor dem Motorlimit. Ein gültiger Stopp liefert `true` und zwei Nullen, ein Fehler `false` und, sofern der Ausgabezeiger vorhanden ist, ebenfalls zwei Nullen.

**Leseschlüssel.** Die ersten beiden Befehlswerte stehen für m/s und rad/s. Das Limit ist 100 %, wenn keine andere Angabe folgt. Radziele stehen in rad/s in der Reihenfolge links und rechts. Fest vorgegebene Drehzahlen sind hier gerundet. Die C-Vergleiche mit Referenzwerten verwenden eine absolute Toleranz von 0,000004 rad/s.

| Fall | Eingabe oder Bedingung | Erwartung |
| --- | --- | --- |
| K01 | Maße aus der AMR-Kalibrierung | Radius 0,032835 m und Spurweite 0,178 m |
| K02 | (0, 0) nach alten Radzielen | Gültiges Nullpaar |
| K03 | (±0,13134, 0) | Beide +4 oder beide −4 |
| K04 | (0, ±1) | Links −2,710522 und rechts +2,710522 bei Linksdrehung, bei Rechtsdrehung umgekehrt |
| K05 | (0,178, ±1) | 2,710522 und 8,131567, beim Rechtsbogen vertauscht |
| K06 | (0,089, ±1) | Innenrad steht, Außenrad 5,421045 |
| K07 | (−0,178, ±1) | Bei positiver Gierrate −8,131567 und −2,710522, sonst vertauscht |
| K08 | (0,05, 1) | −1,187757 und +4,233288 |
| K09 | (1, 2), Spurweite 0,4 m, Radien 0,1 m und 0,2 m | Rohwerte 6 und 14 bzw. 3 und 7 |
| K10 | (0,009, −0,009) roh, danach Beträge unmittelbar unter 0,01 | Rohwerte 0,298492 und 0,249703. AMR-Variante stoppt. |
| K11 | Mindestens ein Betrag genau 0,01 | Kein Stopp. Bei (0, −0,01) und 50 % ergeben sich +0,013553 und −0,013553 |
| K12 | (0,178, 1) bei 50 %, dann beide Vorzeichen wechseln | 1,355261 und 4,065783, anschließend beide negativ |
| K13 | (0,13134, 0) bei −1, 0, 12,5 und 101 % | Beide Räder jeweils 0, 0, 0,5 und 4 |
| K14 | (±1,64175, 0), dann nächsthöherer Betrag in `float` | ±50 gültig, darüber Fehler |
| K15 | (1,6, ±1) bei 100 %, dann (2, 0) bei 50 % | Ein zu großes Radziel verwirft beide. Nach Halbierung sind zweimal 30,455307 gültig. |
| K16 | Radius oder Spurweite null, negativ, NaN oder unendlich | Fehler |
| K17 | NaN oder ±∞ in einem der drei Befehlsfelder | Fehler, auch bei Stopp oder Nulllimit |
| K18 | Zu großes Rechenergebnis oder fehlender Ausgabezeiger | Fehler |
| K19 | (0,089, 1), zwei Fenster zu 20 ms mit null Ticks | Nach 40 ms PWM links 0, rechts 35 |
| K20 | Linksdrehung, danach äußere Sperre, kleiner Wunsch, Nulllimit oder NaN | Jeweils von −35 und +35 auf zweimal 0 PWM. Nur NaN ist ein Eingabefehler. |
| V01 | (0,178, 1), 1 s mit 100 %, 2 s mit 50 % | Jeweils x ≈ 0,149782 m, y ≈ 0,081826 m, Gierwinkel 1 rad |
| V02 | 21 Geschwindigkeiten × 21 Gierraten × 3 Limits über 0,8 s | 1 323 ideale Endlagen. Fehler je Koordinate unter 0,0000001 m, Winkelfehler unter 0,000001 rad |

K14 und K15 prüfen die Plausibilitätsgrenze der lokalen Übung. K19 und K20 verwenden ein simuliertes Encoderfenster pro Schritt. Für V01 und V02 folgt die Bewegung den Zielen sofort und schlupffrei. Die [Demo](../../src/c/kinematics_demo.c) und der [Lernweg](../lernweg.md) unterscheiden diese Rechenprobe von einer geregelten Bewegung.

## 7. Fünfte Iteration · Vorwärtskinematik KIN-02

**Anforderung KIN-02.** Bestimme aus zwei zeitgleichen Winkelgeschwindigkeiten in rad/s die Längsgeschwindigkeit der Achsmitte und die Gierrate. Verwende dieselben Achsen und Maße wie KIN-01. Bei schlupffreiem Rollen ergibt der Mittelwert der beiden Umfangsgeschwindigkeiten $v$ in m/s. Ihre Differenz rechts minus links, geteilt durch die Spurweite, ergibt $\Omega$ in rad/s. Die momentane Bewegung bleibt von der Lageintegration getrennt.

**Prüfkette** · [Kalibrierung und Signalquellen](../amr-abgleich.md) → [Vertrag](../../include/diff_drive.h) → [C17-Berechnung](../../src/diff_drive.c) → [F01–F20](../../tests/test_forward.c) und [B01–B02](../../tests/test_trajectory.cpp) → `make lernen5`.

**Eingang.** Wähle genau eine Quelle. Für rohe Zählerdifferenzen sind je Seite die kalibrierten Ticks pro Umdrehung und dieselbe Messdauer in Sekunden anzuwenden. `0x210` liefert bereits gefilterte Drehzahlen. Hier ist vor der Rechnung `CAN_DECODE_OK` erforderlich.

**Leseschlüssel.** Die Eingabe steht in der Reihenfolge links und rechts. Die Ausgabepaare stehen für $v$ und $\Omega$. Ein Schrägstrich trennt die beiden Größen. Die Tabelle rundet die Werte. Die C-Vergleiche mit Referenzwerten erlauben absolut 0,0000002 m/s und 0,000002 rad/s. Bei Fehler `false` liefern und beide Felder der vorhandenen Ausgabe nullen. Ein Stillstand ist gültig.

| Fall | Eingabe oder Bedingung | Erwartung |
| --- | --- | --- |
| F01 | 0 und 0 nach einer Bewegung | `true` und zwei Nullen |
| F02 | Beide +4 oder beide −4 | ±0,131340 / 0 |
| F03 | −2 und +2, danach vertauscht | 0 / +0,737865, danach Gierrate negativ |
| F04 | 2 und 6, 6 und 2, −6 und −2, −2 und 6 | +0,131340 / ±0,737865 für die ersten zwei Paare, dann −0,131340 / +0,737865 und +0,065670 / +1,475730 |
| F05 | 0 und 4, danach vertauscht | +0,065670 / ±0,737865, Drehpunkt am ruhenden Rad |
| F06 | Beide +0,2 | +0,006567 / 0 trotz Stoppschwelle für Fahrwünsche |
| F07 | 6 und 14 mit Radius 0,1 m und Spurweite 0,4 m | 1 / 2, mit doppelter Spurweite 1 / 1, mit doppeltem Radius bei ursprünglicher Spurweite 2 / 4 |
| F08 | Beide +50, dann gegenläufig ±50, nächsthöherer Betrag, beide +60 | 1,64175 / 0, dann 0 / ±18,446629. Beträge über 50 führen in der AMR-Übung zu einem Fehler. Reine Geometrie liefert für +60 und +60 noch 1,9701 / 0. |
| F09 | Radius oder Spurweite null, negativ, NaN oder unendlich | Fehler |
| F10 | NaN oder ±∞ am linken oder rechten Rad | Fehler |
| F11 | Zweimal `FLT_MAX`, Ergebnisüberlauf oder fehlende Ausgabe | Mit Radius 0,5 m noch `FLT_MAX / 2` und Gierrate null. Bei Überlauf oder `NULL` Fehler. |
| F12 | Je Rad alle ganzen Werte von −50 bis +50, vorwärts und rein invers rechnen | 10 201 Paare mit höchstens 0,000005 rad/s Abweichung je Rad |
| F13 | 0,178 m/s und 1 rad/s bei 50 % Limit, Ziele ideal erreicht | 0,089 / 0,5 |
| F14 | `0x210` mit `00 00 00 40 00 00 C0 40` | +2 und +6 rad/s, Ergebnis wie F04 beim Linksbogen |
| F15 | Nutzlänge 7 oder NaN rechts | Decoder meldet Längen- bzw. Signalfehler und löscht das Paar. Keine Weitergabe. |
| F16 | Je +10 Ticks in 20 ms, dann je −10 | +0,137925 / +0,001450, danach beide negativ |
| F17 | 10 und 9 Ticks in 20 und 40 ms, dann null Ticks in 1 und 100 ms | +0,131023 / −0,076108, danach beide halbiert. Beide Zeitgrenzen gültig. |
| F18 | Zeit außerhalb von 1 bis 100 ms, NaN, unendlich oder fehlende Ausgabe | Fehler |
| F19 | 119 und 118 Ticks in 20 ms, dann 119 und 119 oder extreme `int32_t`-Zuwächse | Erst gültig. Danach Fehler, schon 119 Ticks rechts überschreiten 50 rad/s. |
| F20 | 10 und 9 Ticks in 20 ms, PID-01 mit Filterstart bei null | Roh wie F17, nach dem ersten Schritt +0,039307 / −0,022832 |
| B01 | CAN-Paar aus F14 für 80 ms ab dem Ursprung | x ≈ 0,010501099 m, y ≈ 0,000310026 m, Gierwinkel ≈ 0,059029214 rad |
| B02 | Je Rad −20 bis +20 Ticks in 5, 20 und 80 ms | 5 043 Fenster mit gleicher Endlage je Tickpaar für alle drei Zeiten |

B01 und B02 vergleichen die aus $v$ und $\Omega$ berechnete Bahn mit der [Odometrie](../../src/odometry.cpp). Die Abweichung muss je Koordinate unter 0,0000001 m und beim Gierwinkel unter 0,000001 rad liegen. Der [Lernweg](../lernweg.md) zeigt die unabhängige Bogenrechnung.

## 8. Sechste Iteration · Geschlossener Regelkreis REG-01

**Anforderung REG-01.** Verarbeite je Schritt einen Fahrwunsch und ein vollständiges lokales Encoderfenster. KIN-01 liefert die Radziele nach Stopp und Motorlimit. Die beiden PI-Regler aus PID-01 erhalten ihre eigenen geglätteten Messwerte. Die neue Motor-PWM gilt erst im nächsten Fenster. KIN-02 liefert die Bewegung aus ungefilterten Werten sowie die Bewegung aus dem geglätteten Paar. Der Gierwinkel dient zur Auswertung.

**Prüfkette** · [Fahrknoten](../amr-abgleich.md) → [Vertrag](../../include/drive_loop.h) → [Regelschritt](../../src/drive_loop.c) und [Motormodell](../../src/motor_model.c) → [L01–L20](../../tests/test_drive_loop.c) und [S01–S02](../../tests/test_drive_path.cpp) → `make lernen6`.

**Annahmen.** Der Sollwert der Geradeausfahrt beträgt 0,13134 m/s. Die Simulation verwendet 20 ms je Schritt, eine Motorzeitkonstante von 0,2 s und bei voller PWM 10 rad/s, unter Last rechts 6 rad/s. Die Vorsteuerung bildet die gleiche Sollrampe mit der unbelasteten Kennlinie ab. Die Last wirkt von 1,2 bis 2,4 s. Beide Versuche starten aus der Ruhe. CAN-01 sperrt ab 3,2 s. Die [Herleitung](../lernweg.md) trennt Übungswerte von Firmwareparametern.

**Fehler und Stopp.** Bei ungültiger Eingabe liefert der Regelschritt `false` und löscht den gesamten vorhandenen Zustand. Eine Sperre oder zwei Nullziele ergeben `true`. Beide Rampen, Regler und Ausgänge sind dann null. Die Filter laufen weiter. Bei einem Fehler im separaten Motormodell bleibt dessen Zustand unverändert. Alte Zuwächse dürfen nicht erneut verwendet werden.

| Fall | Eingabe oder Bedingung | Erwartung |
| --- | --- | --- |
| L01 | Nullwunsch, 50 Fenster | Null Ticks, keine Bewegung, keine Motor-PWM |
| L02 | Geradeaus, zwei Fenster ohne Ticks | Stellgröße 0,0402 und 0,0806. Motor-PWM 0 und 35. |
| L03 | Gleicher Start mit Motorträgheit | Bei 60 ms Modell in Bewegung, bei 80 ms erster Tick je Rad |
| L04 | 10 und 9 Ticks nach Filterstart | Roh 0,131023 m/s und −0,076108 rad/s, gefiltert 30 % davon. Der linke Regler wirkt stärker entgegen. |
| L05 | 0,178 m/s und 1 rad/s, Motorlimit 50 %, dann 0 % | 0,089 m/s und 0,5 rad/s, dann Stopp |
| L06 | −0,13134 m/s für 80 Fenster | Beide Tickzuwächse und Motorwerte negativ, gefilterte Geschwindigkeit unter −0,10 m/s |
| L07 | 0,089 m/s und 1 rad/s | Links keine Bewegung. Verhältnis Geschwindigkeit zu Gierrate 0,089 m. |
| L08 | Nach zehn Nullfenstern rechts 0, 10 oder 12 Ticks | Motor-PWM rechts positiv, null bzw. negativ. Links in allen drei Fällen gleich. |
| L09 | Fenster von 1, 19, 25, 15 und 100 ms | Rampe wächst um 5 rad/s² mal Dauer, am Ende 0,8 rad/s |
| L10 | Fehlende Messung, 119 Ticks rechts in 20 ms oder `INT32_MIN` links | Fehler, beide Seiten gelöscht, neue Rampe ab 0,1 rad/s |
| L11 | Null, negative Dauer, direkt außerhalb beider Zeitgrenzen, NaN oder unendlich | Fehler mit Neustart wie L10 |
| L12 | Ungültiges Befehlsfeld, Ziel außerhalb ±50 rad/s oder `NULL` | Fehler, auch bei ungültigem Wunsch und äußerer Sperre |
| L13 | 500 mm, Alter 210, 230, 250 und 0 ms, danach 200 mm | Motor-PWM 0, 35, 0, 0. Neue Rampe bei 0,1 rad/s, dann Abstandssperre. |
| L14 | Nach 60 Schritten Wunsch 0,009 m/s | PWM null bei positiver Messung. Im Folgefenster sinkt die Modelldrehzahl auf 90 %. |
| L15 | Volle PWM mit beiden Vorzeichen, dann ungültige PWM, ungültiger Rest oder `NULL` | Zuerst +1 und −1 rad/s, dann Fehler ohne einseitige Aktualisierung |
| L16 | ±1 PWM-Schritt direkt am Modell über 1 000 Fenster | Rundungsrest je Rad höchstens ein halber Tick, links mehr als 90 Ticks |
| L17 | 30 s geradeaus ohne Zusatzlast | Mittel der letzten 2 s weicht weniger als 0,001 m/s und 0,002 rad/s vom Wunsch ab |
| L18 | Gierrate ±1 rad/s auf der Stelle | Gegenläufige Ticks, gefilterte Geschwindigkeit im Betrag unter 0,005 m/s |
| L19 | 200 gültige Fenster mit null Ticks bei Fahrtwunsch, dann Sperre | Sättigung bei PWM 255 und I-Anteil 1, danach beide Regler zurückgesetzt |
| L20 | Ab 1,2 s nur rechts Last | Linke Motor-PWM unverändert gegenüber dem Parallelversuch ohne Last. Rechts bei 1,4 s 135 Schritte. |
| S01 | Geradeaus, Linksbogen, Rechtsdrehung, rückwärts, Stopp je 2 s | Über 500 Schritte Differenz je Koordinate unter 0,000001 m, für den Winkel unter 0,00001 rad |
| S02 | Vier Sekunden wie in der [Demo](../../src/c/drive_loop_demo.c) | Bei 2,4 s Gierwinkel −0,079877 und −0,301538 rad, am Ende y ≈ −13,6 und −58,4 mm mit Regelung bzw. Vorsteuerung |

Die [Aufrufprüfung](../../tests/test_drive_loop_cli.sh) prüft 200 Zeilen pro Versuch, mit und ohne Last. Die Modellwerte sind keine Grenzwerte für den realen Fahrbetrieb.

# Quellen

Alle Webseiten abgerufen am 01.01.2027.

Free Software Foundation (o. J.): *Language Standards Supported by GCC.* Using the GNU Compiler Collection, Abschn. 2. Online unter [gcc.gnu.org](https://gcc.gnu.org/onlinedocs/gcc/Standards.html).

ISO 26262-6:2018: *Road vehicles – Functional safety – Part 6: Product development at the software level.* Gelesen sind nur das Inhaltsverzeichnis, online unter [din.de](https://www.din.de/de/mitwirken/normenausschuesse/naautomobil/veroeffentlichungen/wdc-beuth:din21:300423967/toc-3032791/download), und der Katalogeintrag, online unter [boutique.afnor.org](https://www.boutique.afnor.org/standard/iso-26262-62018/road-vehicles-functional-safety-part-6-product-development-at-the-software-level/article/870323/xs128657).

MISRA (o. J.): *MISRA C.* Online unter [misra.org.uk](https://misra.org.uk/misra-c/).
