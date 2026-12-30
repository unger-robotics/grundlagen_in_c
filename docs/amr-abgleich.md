# AMR-Abgleich für die C- und C++-Übungen

[README](../README.md) · [Rechenweg](lernweg.md) · [Anforderungen](konventionen/Fahrzeugtechnik-Robotik-Software-und-Standards.md)

Stand vom 30. Dezember 2026. Die folgenden Pfade beziehen sich auf den lokalen Projektstand `325c98b7ead5` von `amr-autonomy-lab`. Die C- und C++-Übungen laufen eigenständig ohne AMR-Arbeitskopie oder CAN-Adapter.

Die [Anwenderdokumentation](anwenderdoku.md) zeigt den Zeitverlauf und Rechenproben zu Regelung und Kinematik. Die [Entwicklerdokumentation](entwicklerdoku.md) ordnet die Werte aus diesem Abgleich den Schnittstellen im [Datenfluss](../images/amr-datenfluss.svg) zu.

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

## Wie entstehen die Radziele?

Die folgenden Pfade liegen unter `amr/mcu_firmware/drive_node/`. Der lokale Stand des Fahrknotens ist Drive 4.3.0. [KIN-01](../include/diff_drive.h) verarbeitet vorbereitete Eingaben ohne ROS 2 oder Verbindung zum Roboter.

| Schritt | Lokale Quelle | Umsetzung |
| --- | --- | --- |
| Fahrwunsch | `src/main.cpp`, Empfang von `/cmd_vel` | `linear.x` in m/s entlang der Fahrzeugachse, `angular.z` als Gierrate in rad/s um die nach oben gerichtete z-Achse |
| Geometrie | `include/config_drive.h` | `wheel_radius` ist der halbe Durchmesser, `wheel_base` die Spurweite zwischen den Radmitten. Beide Maße stammen im Lernprojekt aus [drive_calibration.h](../include/drive_calibration.h). |
| Kinematik | `include/diff_drive_kinematics.hpp`, `computeMotorSpeeds` | Gierrate mal halbe Spurweite links von der Geschwindigkeit der Achsmitte abziehen, rechts addieren. Beide Ergebnisse durch den Radius teilen. |
| Stopp | `include/config_drive.h`, `src/main.cpp`, `controlTask` | Vor der Skalierung stoppen, falls beide Beträge strikt unter 0,01 m/s bzw. 0,01 rad/s liegen. Eine Drehung auf der Stelle oberhalb der Schwelle bleibt möglich. |
| Motorlimit | `hardware_cmd_callback` und `controlTask` | Das Feld `x` von `/hardware_cmd` auf 0 bis 100 % begrenzen. Beide Raddrehzahlen vor der Rampe mit diesem Anteil multiplizieren. |

**Grenzen der Übertragung.** Bei ungültigem `Twist` ersetzt der Fahrknoten den Wunsch durch null. Ungültige Hardwaremeldungen ignoriert er. Die zustandslose [Übung](../src/diff_drive.c) meldet für jedes nicht endliche Eingabefeld einen Fehler und setzt beide Ziele auf null. Sie prüft zusätzlich nach der Skalierung die Grenze ±50 rad/s aus PID-01. Die externe Freigabe und die Schutzlogik von `DriveSafety` gehören nicht zur inversen Kinematik.

**Motorlimit null.** Der Fahrknoten entscheidet vor der Prozentrechnung über den Sofortstopp. Ein Wechsel allein auf 0 % kann bei weiter bestehendem Fahrwunsch über die Rampe führen. Das lokale PID-01-Modell setzt bei zwei Nullzielen die Rampen und Regler sofort zurück. K20 prüft genau dieses Verhalten der Übung.

## Welche Regelung verwendet der Fahrknoten?

Der Regler in **Drive 4.3.0** läuft auf dem XIAO ESP32-S3 des Antriebs. Den Reglertakt gibt das lokale Encoderfenster vor. Die folgenden Pfade beziehen sich auf `amr/mcu_firmware/drive_node/` im oben genannten AMR-Stand.

| Funktion | Vorgabe des AMR | Lokale Quelle im AMR |
| --- | --- | --- |
| Freigabe und Regelung | Grundtakt 10 ms, Messung und PID alle 20 ms | `include/config_drive.h`, `src/main.cpp` |
| Messung | Je Rad Zählerdifferenz durch Ticks je Umdrehung, mal 2π und geteilt durch die Dauer in s. EMA mit 30 % neuer Messung und 70 % Vorwert | `src/main.cpp`, Funktion `controlTask` |
| Sollwerte | Rampe 5 rad/s² je Rad. Bei beiden Rampenbeträgen unter 0,01 rad/s setzt der Knoten die Regler zurück | `include/config_drive.h`, `src/main.cpp` |
| Regler | Kp = 0,4 s/rad, Ki = 0,1/rad, Kd = 0 s²/rad. I-Beitrag und Ausgang jeweils auf ±1 begrenzt. D-Tiefpass mit 0,02 s Zeitkonstante | `include/pid_controller.hpp`, `include/config_drive.h` |
| 8-Bit-PWM am Cytron MDD3A | Betrag unter 0,08 ergibt null. Sonst mindestens 35, höchstens 255 Schritte pro Richtung. Trägerfrequenz 20 kHz | `include/motor_pwm.hpp`, `include/config_drive.h` |
| Überwachung | `0x210` meldet gefilterte Drehzahlen. `0x220` meldet vor der Totzone links und rechts je eine vorzeichenbehaftete 16-Bit-Zahl in Little Endian. Beide alle 80 ms, mit 20 bzw. 60 ms Versatz | `src/main.cpp`, `include/config_drive.h`, `hardware/can-bus/amr_vehicle.dbc` ab Projektstamm |

**Übergang zwischen den Modulen.** Der [Regler](../src/wheel_control.c) übernimmt die Radziele aus KIN-01. P20 koppelt die getrennte CAN-01-Übung an `enabled` für eine simulierte Vorwärtsfahrt. Die 250 ms beziehen sich ausschließlich auf das Abstandstelegramm.

Die Firmware begrenzt die Rechendauer auf 1 bis 100 ms. Die Übung verwirft Fenster außerhalb dieses Bereichs und überträgt den Bereich von ±50 rad/s aus dem Signalkatalog als Plausibilitätsprüfung auf Radwünsche und rohe Encoderdrehzahlen. Ausbleibende Messungen meldet der Aufrufer mit `has_ticks = false`. Ein Fehler löscht das gesamte Zustandspaar. Diese Prüfungen sind Festlegungen des Lernprojekts.

Der [Lastversuch](../src/c/pid_demo.c) verwendet ein synthetisches Verzögerungsglied erster Ordnung mit 0,2 s Zeitkonstante. Als Geschwindigkeit bei voller Ansteuerung sind 10 rad/s gewählt, für das belastete rechte Rad 6 rad/s. Es gab keine Messfahrt, keine Änderung der Fahrknoten-Parameter und keine Ansteuerung des MDD3A.

## Welche Bewegung ergibt sich aus den Raddrehzahlen?

Im Fahrknoten 4.3.0 berechnet `controlTask` in `drive_node/src/main.cpp` die Winkelgeschwindigkeiten `ml` und `mr` aus dem gemeinsamen Encoderfenster. Der Code nutzt dieselben Kalibrierwerte wie [KIN-02](../include/drive_calibration.h). Danach verzweigt der Datenweg.

| Quelle und Takt laut `config_drive.h` | Bedeutung | Verwendung in KIN-02 |
| --- | --- | --- |
| Encoder und Regelung, nominal 20 ms | `ml` und `mr` vor dem Filter. `shared.ov` enthält den Mittelwert mal Radius, `shared.ow` die Differenz rechts minus links mal Radius durch Spurweite. | `diff_drive_speeds_from_ticks` und dann `diff_drive_amr_velocity` mit den Rohwerten |
| ROS 2 `odom`, nominal 50 ms | `twist.twist.linear.x` und `twist.twist.angular.z` übernehmen die beiden Größen in m/s und rad/s. | Gleiche Bedeutung wie `DriveVelocity`. Das Lernprojekt führt keinen ROS-Knoten aus. |
| CAN `0x210`, 80 ms mit 20 ms Versatz | `sendEncoder` erhält `ml_filt` und `mr_filt` nach dem exponentiellen Filter. | Nach `CAN_DECODE_OK` direkt `diff_drive_amr_velocity` aufrufen. Die Tickkalibrierung ist bereits enthalten. |
| CAN `0x201`, 40 ms | `sendOdomHeading` überträgt den Gierwinkel in rad und die Längsgeschwindigkeit. | Der erste Wert ist ein Winkel. Für die Gierrate verwendet die Übung das Radpaar aus `0x210`. |

**Beispiel für den Filtereinfluss.** [F20](../tests/test_forward.c) verwendet 10 Ticks links und 9 rechts in 20 ms. Roh ergeben sich 0,131023 m/s und −0,076108 rad/s. Der erste Filterschritt ab null ergibt 0,039307 m/s und −0,022832 rad/s. Der Fall demonstriert die Rechenstufe mit simulierten Eingaben. Er legt keine Aussendung zu diesem Zeitpunkt fest.

**Geschwindigkeit und Lage.** Der Fahrknoten übergibt die Rohwerte an `DiffDriveKinematics::updateOdometry` in `include/diff_drive_kinematics.hpp`. Er aktualisiert zuerst den Gierwinkel, führt ihn in den Bereich von −π bis +π zurück und verwendet den Endwinkel für den Wegschritt. Die [C++-Übung](../src/odometry.cpp) integriert bei konstanten Drehzahlen den Kreisbogen und zählt den Winkel fortlaufend. Bei Kurven weichen die Ortskoordinaten der beiden Verfahren daher auch bei gleichen Geschwindigkeiten voneinander ab.

## Wie ist der geschlossene Regelkreis aufgebaut?

**REG-01** verbindet die beiden Radregler über die [Kinematik des Differentialantriebs](../images/regelkreis-signalfluss.svg). Der [Regelschritt](../include/drive_loop.h) akzeptiert eine externe Freigabe und vollständige gerichtete Zählerdifferenzen. Der [C-Versuch](../src/drive_experiment.c) erzeugt diese Eingaben für die [Konsole](../src/c/drive_loop_demo.c) und den [Fahrsimulator](amr-fahrsimulator.html).

| Teil des Regelkreises | Fahrknoten 4.3.0 | Umsetzung im Lernprojekt |
| --- | --- | --- |
| Freigabe | `DriveSafety::inhibit` im Grundtakt, unter anderem Überwachung von `0x120` | CAN-01 mit dem vorbereiteten Frontabstand aus `0x110` als Übung für Geradeausfahrt |
| Fahrwunsch | `computeMotorSpeeds`, gemeinsames Motorlimit, Rampe | KIN-01 und PID-01. Ein Nulllimit oder eine Sperre löscht beide Rampen sofort. |
| Rückführung | Lokale Tickdifferenzen, je Rad ein exponentieller Messfilter und ein unabhängiger PI-Regler | `wheel_control_step` verarbeitet ein neues Paar je Aufruf. `0x210` ist für die Rückführung entbehrlich. |
| Motoren | Die Endstufe setzt die PWM an den realen Motoren um. | [Motormodell](../src/motor_model.c) aus PID-01 mit Trägheit, Resten bei der Tickrundung und zuschaltbarer Last rechts |
| Fahrzeugbewegung | `shared.ov` und `shared.ow` aus Rohwerten | KIN-02 aus Rohwerten und zusätzlich aus geglätteten Werten zur Anzeige. Die PI-Regler vergleichen Soll und Ist je Rad. |

**Zeit und Datenquelle.** Der [Versuch](../src/drive_experiment.c) beginnt mit einem 50 ms alten simulierten Rahmen für 0,5 m. Weitere Rahmen treffen ab 50 ms alle 100 ms bis einschließlich 2 950 ms ein. Im Abstand von 10 ms wird die Freigabe geprüft. Bei 3 200 ms erreicht das Alter 250 ms. Die Sperre fällt in diesem Szenario genau auf den Reglertakt. Die C17-Schnittstelle setzt die Freigabe bei jedem Aufruf um. Die Demo bildet weder die asynchrone Sicherheitslogik noch eine Freigabe für reale Fahrten ab.

**Vergleich ohne Rückführung.** Eine zweite Instanz desselben Modells folgt derselben Geradeausrampe. Die Vorsteuerung normiert die Rampe mit der unbelasteten Modelldrehzahl von 10 rad/s. Die beiden Antriebe starten bei null. Alle 20 ms übernimmt das Modell die Motor-PWM aus dem vorigen Schritt. Im Lastfenster von 1,2 bis 2,4 s sinkt die rechte Modelldrehzahl bei voller PWM auf 6 rad/s. Der Vergleich beschreibt einen simulierten Lastwechsel. Es gab keine neue Messfahrt oder Veränderung der Firmware.

## Was wurde geprüft?

**Vorhandener Prüfstandslauf.** `validation/P-CAN2/20261227_1605_K2b/auswertung.md` weist in 600 s alle 6 000 erwarteten Rahmen für `0x110` und alle 7 500 für `0x210` aus. Laut zugehöriger `README.md` war der Roboter aufgebockt und erhielt keinen Fahrbefehl. Die Messung belegt Kennungen und Sendetakt. Die Kalibrierwerte stammen aus der Fahrkonfiguration. Der Lauf verwendete Drive 4.3.0 und Sensor 3.3.0, die geprüften Konfigurationsdateien tragen 4.3.0 und 3.4.1.

**Lokaler Vergleich.** Für eine einmalige Gegenprobe wurden die zwei Konfigurationsheader und der aus der DBC erzeugte C-Code unter `amr/mcu_firmware/common/can/` separat übersetzt. Alle vier Antriebswerte stimmten in der Genauigkeit der Firmware überein. Mit dem Referenzcode kodierte Nutzdaten lieferten die erwarteten Ergebnisse für 4 011 Millimeterstufen von 0 bis 4 010 mm, 19 999 Echozeiten in Mikrosekunden, Echoausfall und 100 003 Drehzahlpaare.

Zusätzlich wurden 486 Frontabstände aus dem ROS-2-Datensatz `amr-messdaten/amr_bags/20261221_1909_probe` auf `0x110` umkodiert und mit der unabhängigen Rundung auf Millimeter verglichen. Alle stimmten überein. Der Datensatz enthält ROS-Messwerte. Die CAN-Rahmen für diesen Vergleich wurden lokal erzeugt. Es gab keine neue Messfahrt oder Nachmessung der Mechanik.

**Reglervergleich vom 29. Dezember 2026.** Mit `make amr-abgleich` lässt sich der [Vergleich](../tests/pid_reference.cpp) bei vorhandener AMR-Arbeitskopie wiederholen. Dabei wurden die C17-Module mit den C++17-Headern `pid_controller.hpp` und `motor_pwm.hpp` des AMR verbunden. Bei je 50 000 Schritten mit Kd = 0 und dem Testwert 0,01 s²/rad betrug die größte absolute Abweichung der normierten Ausgabe rund 0,000000298. Die Folge verwendete `std::mt19937` mit Startwert 726, Soll- und Istwerten zwischen −7 und +7 rad/s, Zeitfenstern von 1 bis 100 ms und einem Reset alle 317 Schritte. Für 30 001 Stellgrößen von −1,5 bis +1,5 mit Schrittweite 0,0001 stimmten Meldewert und Motorwert jeweils exakt mit den AMR-Funktionen überein. Das prüft den Rechenkern und die PWM-Abbildung. Das Zeitverhalten der Hardware bleibt offen.

Der zweite Lauf `make run-pid-d` der Simulation verwendet Kd = 0,01 s²/rad als Übungswert. Die übrigen Bedingungen sind identisch. Die Diagramm- und CSV-Ausgabe verwendet die PI-Einstellung des AMR.

**Kinematikvergleich vom 29. Dezember 2026.** `make amr-abgleich` ruft zusätzlich den [Kinematiktest](../tests/kinematics_reference.cpp) auf. Er vergleicht 2 025 Paare mit der Originalfunktion `computeMotorSpeeds`. Die 45 Werte je Achse umfassen je 41 gleichmäßig verteilte Werte von −0,5 bis 0,5 m/s bzw. −2 bis 2 rad/s sowie je ±0,009 und ±0,01. Für 10 125 Zielpaare werden Stopp und Motorlimit (−1, 0, 50, 100 und 101 %) anhand von `main.cpp` nachgerechnet. Die Hauptschleife selbst läuft dabei nicht. Die größte absolute Differenz lag bei rund 0,00000191 rad/s, die Prüftoleranz beträgt 0,000005 rad/s. Die C17-Funktion verwendet für Zwischenwerte `double`, der Fahrknoten `float`.

**Vorwärtskinematik vom 30. Dezember 2026.** Der [lokale Vergleich](../tests/kinematics_reference.cpp) prüft alle 10 201 Paare von −50 bis +50 rad/s in ganzzahligen Schritten. Für die nachgerechneten Ausdrücke von `shared.ov` und `shared.ow` aus `main.cpp` betrugen die maximalen Abweichungen 0 m/s und rund 0,00000191 rad/s. Die Toleranzen liegen bei 0,0000002 m/s und 0,000003 rad/s. Für jedes Paar führt der Test zusätzlich die Originalfunktion `updateOdometry` ab dem Ursprung einmal für 20 ms aus. Er vergleicht die Endwinkelrechnung aus KIN-02 mit dem Ergebnis im Header, mit Toleranzen von 0,00000001 m je Koordinate und 0,0000001 rad. Die Firmware-Hauptschleife und die Hardware waren nicht beteiligt.

**Regelkreis vom 30. Dezember 2026.** Der [Vergleich](../tests/loop_reference.cpp) führt in `make amr-abgleich` sechs Abschnitte mit je 100 Schritten aus. Auf Geradeausfahrt folgen Linksbogen bei 50 % Limit, Rechtsdrehung, Rückwärtsfahrt, Stopp und eine Drehung um das linke Rad. Die beiden Berechnungen erhalten dieselben simulierten Tickpaare. Für die Referenz kommen `computeMotorSpeeds`, `PidController::compute`, `pid_output_counts` und `motor_pwm_counts` aus den lokalen Originalheadern zum Einsatz. Filter, Rampe und Stopplogik aus `controlTask` werden separat nachgerechnet. Zulässige absolute Differenzen liegen unter 0,000005 rad/s für Messfilter und Rampe sowie unter 0,00001 für die normierte Stellgröße. In allen 600 Schritten stimmten Meldewert und Motor-PWM auf beiden Seiten exakt überein.

**Unabhängige Kontrolle der Simulation.** Für beide Varianten mit und ohne Zusatzlast wurden je 200 Fenster separat mit Python nachgerechnet. Der Gierwinkel folgt aus der Differenz der Radwege. Für die Ortskoordinaten wurde je Schritt die Sehne in Richtung des mittleren Winkels verwendet. [S02](../tests/test_drive_path.cpp) prüft in der Lastfahrt die Endlagen nach vier Sekunden. Aus der Regelung folgen x = 329,190 mm und y = −13,564 mm, aus der Vorsteuerung x = 324,697 mm und y = −58,424 mm. Diese Werte gelten für die gewählte Modellstrecke und die simulierten Fahrwünsche.

**Wiederholbare Übungen.** `make lernen2` verwendet die im Lernprojekt hinterlegten Testdaten. D05 prüft den Echoausfall, D06 fremde Rahmen, D10 eine ungültige Drehzahl, M07 die Empfangslücke, O09 die CAN-Drehung, O10 und O11 die Kalibrierung und O12 die Zeitabhängigkeit. `make lernen3` prüft zusätzlich die Regelung in P01–P20. `make lernen4` prüft 20 Fälle zur Kinematik und zwei ideale Bewegungsvergleiche. `make lernen5` prüft 20 Fälle zur Vorwärtskinematik und zwei [Bahnvergleiche](../tests/test_trajectory.cpp). `make lernen6` ergänzt [L01–L20](../tests/test_drive_loop.c) und [S01–S02](../tests/test_drive_path.cpp). `make check` vergleicht auch die festen Ausgaben von [PID-01](../tests/erwartet/pid_demo.txt), [KIN-01](../tests/erwartet/kinematics_demo.txt), [KIN-02](../tests/erwartet/forward_demo.txt) und [REG-01](../tests/erwartet/drive_loop_demo.txt).
