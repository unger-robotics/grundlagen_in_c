# AMR-Abgleich für die C- und C++-Übungen

[README](../README.md) · [Rechenweg](lernweg.md) · [Anforderungen](konventionen/Fahrzeugtechnik-Robotik-Software-und-Standards.md)

Stand vom 29. Dezember 2026. Die folgenden Pfade beziehen sich auf den lokalen Projektstand `325c98b7ead5` von `amr-autonomy-lab`. Die C- und C++-Übungen laufen eigenständig ohne AMR-Arbeitskopie oder CAN-Adapter.

Die [Anwenderdokumentation](anwenderdoku.md) zeigt den Zeitverlauf und zwei Rechenproben. Die [Entwicklerdokumentation](entwicklerdoku.md) ordnet die Werte aus diesem Abgleich den Schnittstellen im [Datenfluss](../images/amr-datenfluss.svg) zu.

## Welche Werte gelten?

| Größe | Wert im Lernprojekt | Beleg im AMR-Projekt |
| --- | --- | --- |
| Antrieb und Frontsensor | Zwei JGA25-370 mit Hall-Encodern, HC-SR04 | `docs/reference/hardware-software.md`, Abschnitt 1 |
| Spurweite | 0,178 m von Radmitte zu Radmitte | `amr/mcu_firmware/drive_node/include/config_drive.h`, `wheel_base` |
| Wirksamer Raddurchmesser | 0,06567 m aus der Kalibrierung am Boden | `planung/systemdokumentation.md`, Abschnitt 2.1, und `wheel_diameter` in `config_drive.h` |
| Ticks pro Radumdrehung | 748,6 links und 747,2 rechts bei zweifacher Quadraturauswertung | `docs/robot_parameters.md`, `ticks_per_rev_left` und `ticks_per_rev_right` in `config_drive.h` |
| Abstand | `0x110` / `SENSOR_RANGE`, 4 Byte, 100 ms | `hardware/can-bus/amr_vehicle.dbc`, Nachricht 272, und `sensor_node/include/twai_can.hpp`, `send_range` |
| Raddrehzahlen | `0x210` / `DRIVE_WHEEL_SPEED`, 8 Byte, 80 ms | Dieselbe DBC, Nachricht 528, und `drive_node/include/twai_can.hpp`, `sendEncoder` |

Die beiden Knotenverzeichnisse liegen unter `amr/mcu_firmware/`. Das [Antriebsmodell](../include/odometry.hpp) nutzt die Kalibrierwerte pro Rad. Der Nennwert aus 11 Impulsen pro Motorumdrehung, Getriebeübersetzung 1 zu 34 und zweifacher Auswertung beträgt 748 Ticks pro Radumdrehung. Die gemessenen Faktoren enthalten die zweifache Auswertung bereits.

## Was kommt an der Schnittstelle an?

- **Abstand.** Die DBC beschreibt ein `float32`-Signal in Metern von 0 bis 4. `sensor_node/include/config_sensors.h` nennt für den HC-SR04 0,02 bis 4,00 m. Der [Decoder](../src/can_decode.c) prüft den engeren Sensorbereich vor der Rundung. `sensor_node/include/range_sensor.hpp` liefert bei ausbleibendem oder ungültigem Echo den Maximalwert plus 0,01 m. Dafür gibt es kein eigenes Statusbyte.
- **Räder.** `drive_node/src/main.cpp` rechnet die Zuwächse je Rad in Winkelgeschwindigkeiten um, glättet sie exponentiell und sendet links vor rechts. Beide Werte sind `float32` in Little Endian mit einem Bereich von −50 bis +50 rad/s. Die [Odometrie](../src/odometry.cpp) verwendet für diese Nachricht den Radius und die Zeitdifferenz. Die Tickfaktoren gelten ausschließlich für lokale Zählerdifferenzen. Aus den geglätteten Werten lässt sich die interne Odometrie des Fahrknotens nur annähern.
- **Zeit.** Das Alter seit dem letzten Abstandsempfang und die Zeit zwischen zwei Drehzahlmessungen kommen vom Aufrufer. CAN-01 verwendet die lokale Empfangszeit. Die Laufzeit der Messung vor dem Empfang ist darin nicht enthalten.

## Wie lange darf `0x110` ausbleiben?

Die DBC und `sensor_node/include/config_sensors.h` geben für `slot_range` eine Periode von 100 ms vor. Der Versatz von 15 ms bestimmt die Lage im Sendeplan. Für den Timeout zählt der Abstand zwischen zwei Empfängen. Die CAN-Aufzeichnungen unter `validation/P-CAN2/` liefern dafür zwei Vergleichswerte.

| Lauf und Datei | Empfang | Median | 99. Perzentil | Maximum |
| --- | ---: | ---: | ---: | ---: |
| `20261227_1605_K2b/auswertung.md` | 6 000 von 6 000 | 100,0 ms | 100,1 ms | 100,2 ms |
| `20260903_2014_A2/auswertung.md` | 6 000 von 6 000 | 100,0 ms | 110,1 ms | 120,0 ms |

Für die [Übung CAN-01](../include/can01.h) sind 20 ms je Intervall als Verzögerung angesetzt. Das entspricht der größten beobachteten Verspätung im älteren Lauf. Die Stichproben garantieren keine Obergrenze. In beiden Läufen stimmten die Anzahl der erwarteten und der empfangenen Abstandstelegramme überein. Die Ausfälle in der [Zeitdemo](../src/c/can01_demo.c) sind simuliert.

Ein fehlendes Telegramm verlängert die Wartezeit bis zur nächsten regulären Nachricht auf zwei Perioden. Mit zweimal 20 ms Zuschlag sind das 240 ms (`CAN01_WAIT_MS`). Ein weiterer Prüftakt von 10 ms ergibt **250 ms** (`CAN01_TIMEOUT_MS`). Bei zwei Ausfällen im 100-ms-Raster wäre erst nach 300 ms wieder ein Telegramm fällig. Bis dahin sperrt CAN-01, sofern die Prüfung weiterläuft. Da `0x110` keinen Sequenzzähler enthält, lässt sich die Anzahl der Ausfälle aus dem Alter allein nicht sicher bestimmen.

Die Schwelle gilt für die lokale C-Übung. Der ROS-2-Knoten `amr/scripts/cliff_safety_node.py` hat mit `SENSOR_TIMEOUT_S = 0.5` eine eigene Überwachung für Sensorthemen. Sie bleibt unverändert.

## Was wurde geprüft?

**Vorhandener Prüfstandslauf.** `validation/P-CAN2/20261227_1605_K2b/auswertung.md` weist in 600 s alle 6 000 erwarteten Rahmen für `0x110` und alle 7 500 für `0x210` aus. Laut zugehöriger `README.md` war der Roboter aufgebockt und erhielt keinen Fahrbefehl. Die Messung belegt Kennungen und Sendetakt. Die Kalibrierwerte stammen aus der Fahrkonfiguration. Der Lauf verwendete Drive 4.3.0 und Sensor 3.3.0, die geprüften Konfigurationsdateien tragen 4.3.0 und 3.4.1.

**Lokaler Vergleich.** Für eine einmalige Gegenprobe wurden die zwei Konfigurationsheader und der aus der DBC erzeugte C-Code unter `amr/mcu_firmware/common/can/` separat übersetzt. Alle vier Antriebswerte stimmten in der Genauigkeit der Firmware überein. Mit dem Referenzcode kodierte Nutzdaten lieferten die erwarteten Ergebnisse für 4 011 Millimeterstufen von 0 bis 4 010 mm, 19 999 Echozeiten in Mikrosekunden, Echoausfall und 100 003 Drehzahlpaare.

Zusätzlich wurden 486 Frontabstände aus dem ROS-2-Datensatz `amr-messdaten/amr_bags/20261221_1909_probe` auf `0x110` umkodiert und mit der unabhängigen Rundung auf Millimeter verglichen. Alle stimmten überein. Der Datensatz enthält ROS-Messwerte. Die CAN-Rahmen für diesen Vergleich wurden lokal erzeugt. Es gab keine neue Messfahrt oder Nachmessung der Mechanik.

**Wiederholbare Übungen.** `make lernen2` verwendet die im Lernprojekt hinterlegten Testdaten. D05 prüft den Echoausfall, D06 fremde Rahmen, D10 eine ungültige Drehzahl, M07 die Empfangslücke, O09 die CAN-Drehung, O10 und O11 die Kalibrierung und O12 die Zeitabhängigkeit. `make check` vergleicht zusätzlich die Ausgaben beider Demos.
