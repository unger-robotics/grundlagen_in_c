# Grundlagen in C und C++ für Fahrzeugtechnik und Robotik

Warum fährt ein Roboter trotz gleicher Radbefehle einen Bogen? In sechs Übungen baust du mit C17 und C++17 einen Regelkreis für den Differentialantrieb eines autonomen mobilen Roboters (AMR) auf. Du prüfst CAN-Telegramme, filterst Messwerte, berechnest die Bewegung und regelst die Raddrehzahlen. Alle Beispiele laufen lokal ohne CAN-Adapter, Steuergerät oder Roboter.

**[Fahrsimulator im Messlabor starten](https://www.messlabor.cloud/amr-fahrsimulator.html)** · [Kurs und Downloads](https://www.messlabor.cloud/#grundlagen-in-c) · [Bedienung](docs/amr/README.md)

**Erster Versuch im Browser.** Schalte die Zusatzlast rechts ein und springe auf **4 s**. Wie weit liegt der Roboter neben der Sollbahn? Mit reiner Vorsteuerung sind es im Modell **58,4 mm**, mit PI-Regelung **13,6 mm**. Schalte die Last aus und vergleiche die Spuren zum selben Zeitpunkt. Beide Fahrten stammen aus dem C/C++-Modell. Du kannst sie ohne Installation ausprobieren.

**Zum Ausdrucken** · [Lernübersicht auf einer A4-Seite](https://www.messlabor.cloud/grundlagen-in-c-lernuebersicht.pdf) · [Anwenderhandbuch](https://www.messlabor.cloud/grundlagen-in-c-anwender.pdf) · [Entwicklerhandbuch](https://www.messlabor.cloud/grundlagen-in-c-entwickler.pdf)

**Zum Einstieg in den Code** · [Benutzerinfo mit dem ersten Fahrversuch](docs/benutzerinfo.md) · [Lernübersicht](docs/Lernübersicht_eine-seite-din-a4.md) · [Entwicklerinfo mit Prüfablauf und Werkzeugversionen](docs/entwicklerinfo.md)

| Was möchtest du tun? | Einstieg |
| --- | --- |
| Den Weg von CAN-01 bis zum Quadratkurs planen | [Iterationsplan](docs/iterationsplan.md) · Die Übungen 1 bis 6 sind fertig. Die Bahnregelung bis zum Quadratkurs folgt in den Übungen 7 bis 12. |
| Zwei AMR-Fahrspuren vergleichen | [REG-01 online](https://www.messlabor.cloud/amr-fahrsimulator.html) · [Offline-Anleitung](docs/amr/README.md) |
| Versuche durchführen und Messwerte verstehen | [Anwenderdokumentation](docs/anwenderdoku.md) mit Zeitdiagramm, Median, Odometrie und [CSV-Vergleich](docs/anwenderdoku.md#9-zwei-fahrten-als-csv-vergleichen) |
| Den Antrieb bei einseitiger Last regeln | [REG-01](#sechste-iteration--geschlossener-regelkreis) · `make run-regelkreis` · `make lernen6` |
| Aus Drehzahlen oder Ticks die Bewegung bestimmen | [KIN-02](#fünfte-iteration--vorwärtskinematik) · `make run-vorwaertskinematik` · `make lernen5` |
| Einen Fahrwunsch in Radziele umrechnen | [KIN-01](#vierte-iteration--inverse-kinematik) · `make run-kinematik` · `make lernen4` |
| Die Raddrehzahl regeln | [PID-01](#dritte-iteration--raddrehzahlen-regeln) · `make run-pid` · `make lernen3` |
| Code ändern und testen | [Entwicklerdokumentation](docs/entwicklerdoku.md) mit Datenfluss, C17-Beispiel und Prüfablauf |
| Eine Schnittstelle nachschlagen | [API-Übersicht](docs/api.md) und die mit `make doku` erzeugte Funktionsreferenz |
| Einen Grenzfall selbst nachrechnen | [Lernweg](docs/lernweg.md) · [Testtabelle](docs/konventionen/Fahrzeugtechnik-Robotik-Software-und-Standards.md) · [AMR-Abgleich](docs/amr-abgleich.md) |
| Aufgaben und Fortschritt festhalten | [Lernboard](kanban_board.html) lokal im Browser öffnen |

Auf GitHub kannst du alle fünf Dokumente direkt lesen. Lokal erzeugt `make lernuebersicht` die einzelne A4-Seite und `make pdf` [alle fünf Druckfassungen](#handbücher-als-pdf-erzeugen).

## Einstieg in CAN-01

Im Projektordner mit GNU Make und einem C17-Compiler ausführen. Für die gesamte Sammlung kommt ein C++17-Compiler hinzu. Getestet unter macOS mit Apple Clang und den Xcode Command Line Tools.

```sh
make lernen FALL=Z02
make lernen FALL=T06
make lernen FALL=T12
make lernen
make run-can01
```

**Erster Vergleich.** Z02 und T06 unterscheiden sich um eine Millisekunde. Beide melden `OK`. Bei Z02 übernimmt CAN-01 den Wunsch von 50 %, bei T06 erwartet der Test eine Sperre.

**CAN-01 sperrt ab 250 ms ohne neue Abstandsnachricht.** Der AMR sendet `0x110` alle 100 ms. Die Übung überbrückt ein ausgefallenes Telegramm und lässt je Intervall 20 ms Verzögerung zu. Dazu kommt ein Prüftakt Reserve. So ergibt sich die [Zeitgrenze](include/can01.h) von `2 × (100 + 20) + 10 = 250 ms`. Die [Messprotokolle und Annahmen](docs/amr-abgleich.md) erklären die Wahl.

| Alter seit dem letzten gültigen Empfang | Beispiel bei 500 mm und 50 % Fahrwunsch | Sollwert |
| --- | --- | ---: |
| 100 bis 120 ms | Reguläres Intervall mit möglicher Verzögerung (T09, T10) | 50 % |
| 200 bis 240 ms | Ein Telegramm fehlt, das folgende kann verspätet eintreffen (T11, T12) | 50 % |
| 249 ms | Letzte zulässige Millisekunde (Z02) | 50 % |
| 250 ms und älter | Timeout erreicht (T06, T07, T13) | 0 % |

Ein **ungültiges** Abstandstelegramm sperrt schon beim nächsten Aufruf, auch innerhalb der Frist. Andere CAN-Kennungen verlängern die Frist nicht. Ohne Empfang, bei negativem Alter, bei höchstens 200 mm Abstand oder einem Fahrwunsch außerhalb von 0 bis 100 % bleibt der Sollwert null. Ein neuer gültiger Wert wird sofort wieder nach diesen Regeln geprüft.

Die [Zeitdemo](src/c/can01_demo.c) prüft im festen 10-ms-Takt. Im [Zeitdiagramm](images/can01-zeitverlauf.svg) läuft die Frist bei 713 ms ab, der erste Aufruf danach sperrt bei 720 ms. Je nach Empfangszeitpunkt ist der Wert dann 250 bis 259 ms alt. Die [24 Testfälle](tests/test_can01.c) prüfen die Grenze millisekundengenau. Der Timeout gehört zur lokalen Übung. Ein Sollwert von 0 % belegt keinen mechanischen Stillstand.

## Zweite Iteration · Vom AMR-Telegramm zur Bewegung

```sh
make lernen2
make lernen2 FALL=M05
make lernen2 FALL=M07
make lernen2 FALL=O10
make run-sensoren
make run-odometrie
```

`make lernen2` prüft 34 Fälle. Mit `FALL` wählst du einen einzelnen Test. Die [Testanleitung](docs/konventionen/Python-C-Cpp-lokal-testen-mit-Git.md) beschreibt die Befehle und der [Lernweg](docs/lernweg.md) enthält Rechenproben.

![Der Rohwert bestimmt die Freigabe, der Median dient der Anzeige. Die Odometrie verwendet pro Intervall entweder Raddrehzahlen oder Encoderimpulse.](images/amr-datenfluss.svg)

| Thema | Modul und Vertrag | Tests | Einzelziel |
| --- | --- | --- | --- |
| CAN-Rahmen in C17 | [Decoder](src/can_decode.c) · [Header](include/can_decode.h) | [D01–D10](tests/test_can_decode.c) | `make test-can-decode` |
| Fünf Messwerte in C17 | [Ringpuffer](src/ring_buffer.c) · [Header](include/ring_buffer.h) | [R01–R05](tests/test_ring_buffer.c) | `make test-ringpuffer` |
| Gleitender Median in C17 | [Filter](src/median_filter.c) · [Header](include/median_filter.h) | [M01–M07](tests/test_median_filter.c) | `make test-median` |
| Differenzialantrieb in C++17 | [Odometrie](src/odometry.cpp) · [Header](include/odometry.hpp) | [O01–O12](tests/test_odometry.cpp) | `make test-odometrie` |

### Was kommt über den CAN-Bus?

Die beiden AMR-Nachrichten verwenden klassische CAN-Datenrahmen mit 11-Bit-Kennung. Jedes der drei Signale belegt vier Bytes als `float32` in Little Endian. Die Demos verwenden vorbereitete Beispiele im [dokumentierten AMR-Format](docs/amr-abgleich.md). Sie öffnen keine Busschnittstelle.

| Kennung und Signal | Länge und Zyklus | Beispiel in Hex | Ergebnis |
| --- | --- | --- | --- |
| `0x110` · `SENSOR_RANGE` | 4 Byte alle 100 ms | `F2 D2 4D 3E` | Frontabstand 0,201 m, gerundet 201 mm |
| `0x210` · `DRIVE_WHEEL_SPEED` | 8 Byte alle 80 ms | `00 00 00 C0 00 00 00 40` | links −2 rad/s, rechts +2 rad/s |

Der HC-SR04 liefert Abstände in Metern. Der Decoder akzeptiert 0,02 bis 4,00 m. Bei fehlendem Echo sendet der Sensorknoten 4,01 m. Dieser Wert leert das Medianfenster. In der [Sensordemo](src/c/sensor_demo.c) bleibt der Median beim Sprung auf 100 mm zunächst bei 201 mm. **CAN-01 prüft den Rohwert und sperrt sofort.**

`make lernen2 FALL=M07` zeigt, wie das Fenster eine kurze Empfangslücke übersteht. Die letzte Probe wird dabei nur einmal gezählt. Bei einem Timeout wird das Fenster geleert. Nach der ersten neuen Messung kann CAN-01 wieder freigeben, während die Anzeige noch vier weitere Proben braucht.

### Wie weit fährt der AMR pro Radimpuls?

Der [Fahrantrieb](include/odometry.hpp) hat **178 mm Spurweite** von Radmitte zu Radmitte und **65,67 mm kalibrierten Raddurchmesser**. Die Hall-Encoder der beiden JGA25-370 werden mit zweifacher Quadratur ausgewertet.

| Rad | Ticks pro Radumdrehung | Weg pro Tick |
| --- | ---: | ---: |
| Links | 748,6 | 0,275592 mm |
| Rechts | 747,2 | 0,276109 mm |

Die [Odometrie-Demo](src/cpp/odometry_demo.cpp) rechnet zwei unabhängige Beispiele. `integrate_ticks` ergibt für 7 486 Ticks links und 7 472 rechts genau zehn Umdrehungen je Rad und damit rund **2,063084 m** geradeaus. `integrate_speeds` nutzt die bereits kalibrierten, gefilterten Winkelgeschwindigkeiten aus `0x210` und die Zeit zwischen zwei Proben. Beim Beispiel aus der Tabelle dreht sich der Roboter in 80 ms um rund **0,059029 rad** nach links.

[Quellen und Prüfergebnisse](docs/amr-abgleich.md) · [Rechenweg und Gegenproben](docs/lernweg.md)

## Dritte Iteration · Raddrehzahlen regeln

**PID-01** simuliert zwei unabhängige Regler für die JGA25-370 des AMR. Starte die [Demo](src/c/pid_demo.c) und beobachte, was passiert, wenn nur das rechte Rad stärker belastet wird.

```sh
make run-pid
make run-pid-d
make lernen3
make lernen3 FALL=P05
make lernen3 FALL=P20
```

Die beiden Regler erhalten alle **20 ms** neue Zählerdifferenzen. Der [Fahrknoten](docs/amr-abgleich.md) arbeitet mit **Kp = 0,4, Ki = 0,1 und Kd = 0**. Der PID-Regler läuft damit im PI-Betrieb. `make run-pid-d` wiederholt den Lastversuch mit **Kd = 0,01**. P05 und P11 prüfen den gefilterten D-Anteil. Vergleiche bei 60 ms die Motorwerte von 35 Schritten im PI-Betrieb und 42 mit D-Anteil. `0x210` liefert nur alle 80 ms eine bereits geglättete Drehzahl zur Beobachtung.

![Simulation von 200 Schritten. Zwischen 1,2 und 2,4 Sekunden bremst eine Last das rechte Rad. Bei 3,2 Sekunden sperrt die Freigabe.](images/pid-regelverlauf.svg)

| Zeitpunkt | Beobachtung im [Sollprotokoll](tests/erwartet/pid_demo.txt) |
| --- | --- |
| 20 ms | Beide Rampen erreichen 0,1 rad/s. Die Stellgröße 0,0402 liegt unter der PWM-Totzone. |
| 40 ms | Bei 0,0806 liefert die simulierte Endstufe 35 Schritte je Rad. |
| 1 400 ms | Links 3,357 rad/s bei 87 PWM-Schritten, rechts 2,903 rad/s bei 135. Der rechte Regler gleicht die zusätzliche Last aus. |
| 3 200 ms | Beide PWM-Werte fallen auf null. Die Räder rollen im Modell noch aus. |

Der [Reglerkern](include/wheel_pid.h) begrenzt den I-Anteil und die Stellgröße separat auf ±1. Die [Radregelung](include/wheel_control.h) verbindet Encoder, Messfilter, Sollwertrampe und PWM. Sie nutzt dieselbe [Kalibrierung](include/drive_calibration.h) wie die Odometrie. Der [Lernweg](docs/lernweg.md) erklärt die Rechnung und die [20 Prüffälle](tests/test_pid.c) zeigen unter anderem die Erholung aus der Sättigung und den Wiederanlauf nach einem CAN-01-Timeout.

Die Motorkennlinie und Last sind frei gewählte Simulationswerte. Das Programm steuert keine Hardware an. Die Ergebnisse sind kein Prüfstandsnachweis.

## Vierte Iteration · Inverse Kinematik

**KIN-01** beantwortet die Frage, wie schnell sich beide Räder für einen bestimmten Fahrwunsch drehen sollen. Die [C17-Demo](src/c/kinematics_demo.c) zeigt zehn Manöver. Probiere danach eigene Werte aus.

```sh
make run-kinematik
./bin/kinematics_demo 0.178 1 50
make lernen4
make lernen4 FALL=K06
make lernen4 FALL=V01
```

Die Eingaben sind die vorzeichenbehaftete **Geschwindigkeit der Achsmitte** $v$ in m/s, die **Gierrate** $\Omega$ in rad/s und optional das **Motorlimit** in Prozent (Standard 100). Nutze den Dezimalpunkt. Positive Gierrate bedeutet von oben gesehen eine Linksdrehung. Für die kalibrierte Spurweite $b = 0{,}178$ m und den Radradius $r = 0{,}032835$ m gilt bei schlupffreiem Rollen

$$
\omega_L = \frac{v - \Omega b/2}{r}, \qquad
\omega_R = \frac{v + \Omega b/2}{r}.
$$

![Drei Linksdrehungen bei gleicher Gierrate. Die grünen Punkte markieren den Drehpunkt, die Pfeile die Radziele.](images/kinematik-differentialantrieb.svg)

**Lies die Spalten paarweise.** `Roh L` und `Roh R` zeigen die [reine Rechnung](src/diff_drive.c). `Ziel L` und `Ziel R` stehen vor der Rampe von PID-01. Im eigenen Versuch oben halbiert das Motorlimit die Rohwerte von 2,71052 und 8,13157 rad/s auf 1,35526 und 4,06578 rad/s. Das Verhältnis 1 zu 3 bleibt erhalten. Bei 0,13134 m/s geradeaus entstehen die beiden Ziele von 4 rad/s aus `make run-pid`.

**Stopp und Fehler.** Sind beide Beträge kleiner als 0,01 m/s und 0,01 rad/s, gilt Stopp. Das [Modul](include/diff_drive.h) begrenzt das Motorlimit auf 0 bis 100 %. Ungültige Eingaben oder ein skaliertes Ziel außerhalb von ±50 rad/s liefern `false` und zwei Nullen. Die Grenze stammt aus PID-01 und ist eine Plausibilitätsprüfung der Übung. Die Demo steuert keine Motoren an.

**Gegenprobe.** Die [20 C-Tests](tests/test_kinematics.c) untersuchen unter anderem die Drehrichtung, die Stoppschwellen und den Übergang zu PID-01. [V01 und V02](tests/test_motion.cpp) setzen die Ziele als ideal erreichte Drehzahlen in die Odometrie ein. Der [Lernweg](docs/lernweg.md) erklärt, weshalb ein halbes Motorlimit die Zeit für denselben Bogen verdoppelt.

## Fünfte Iteration · Vorwärtskinematik

**KIN-02** berechnet aus zwei Raddrehzahlen die Längsgeschwindigkeit $v$ der Achsmitte und die Gierrate $\Omega$ des AMR. Die [C17-Demo](src/c/forward_demo.c) zeigt zehn Fahrzustände, ein vorbereitetes CAN-Telegramm und ein Encoderbeispiel. Alle Werte sind simuliert.

```sh
make run-vorwaertskinematik
./bin/forward_demo 2 6
./bin/forward_demo 6 2
./bin/forward_demo --ticks 10 10 20
make lernen5 FALL=F16
make lernen5 FALL=B01
```

![Geradeausfahrt mit 4 und 4 rad/s plus Linksdrehung mit −2 und 2 rad/s ergibt einen Linksbogen mit 2 und 6 rad/s.](images/vorwaertskinematik.svg)

**Mittelwert und Differenz.** Gib links und rechts in rad/s ein. Vorwärts ist positiv. Bei schlupffreiem Rollen mit dem AMR-Radius $r = 0{,}032835$ m und der Spurweite $b = 0{,}178$ m gilt

$$
v = r\,\frac{\omega_L+\omega_R}{2},\qquad
\Omega = r\,\frac{\omega_R-\omega_L}{b}.
$$

| Links und rechts in rad/s | $v$ in m/s | $\Omega$ in rad/s | Bewegung von oben gesehen |
| --- | ---: | ---: | --- |
| +4 und +4 | +0,131340 | 0 | Geradeaus |
| −2 und +2 | 0 | +0,737865 | Auf der Stelle nach links |
| +2 und +6 | +0,131340 | +0,737865 | Linksbogen mit 178 mm Radius |
| +6 und +2 | +0,131340 | −0,737865 | Rechtsbogen mit 178 mm Radius |

**Welches Radpaar liegt vor?** Das [Modul](include/diff_drive.h) verarbeitet bereits dekodierte Drehzahlen aus `0x210` direkt. Der AMR hat sie schon gefiltert. Für lokale Encoder gibst du nach `--ticks` die beiden Zählerdifferenzen und die gemeinsame Messzeit in Millisekunden ein. Zehn Ticks je Seite in 20 ms ergeben **0,137925 m/s und +0,001450 rad/s**. Rechts genügen 747,2 Ticks pro Umdrehung, links sind es 748,6. Der [AMR-Abgleich](docs/amr-abgleich.md) erklärt, wie der Fahrknoten aus den Rohwerten die Bewegung ermittelt.

**Grenzen.** Die AMR-Übung akzeptiert je Rad −50 bis +50 rad/s und für Encoder 1 bis 100 ms. Die [C-Funktionen](include/diff_drive.h) liefern bei einem Fehler `false` und setzen beide Ausgabewerte auf null. Ein gültiger Stillstand liefert `true`. Die Stoppschwellen und das Motorlimit aus KIN-01 gelten nur für Fahrwünsche. Beim Ausrollen bleibt auch eine sehr kleine Geschwindigkeit sichtbar.

**Gegenprobe.** Die [20 C-Fälle](tests/test_forward.c) prüfen unter anderem das Vorzeichen, die Umkehrung durch KIN-01 und den Einfluss des Messfilters. Für die Lage braucht man zusätzlich Zeit. [B01 und B02](tests/test_trajectory.cpp) vergleichen den berechneten Kreisbogen mit der C++17-Odometrie. Der [Lernweg](docs/lernweg.md) führt die Rechnung für 80 ms vor.

## Sechste Iteration · Geschlossener Regelkreis

**REG-01** verbindet den Fahrwunsch mit zwei Radreglern und einem simulierten Differentialantrieb. Der AMR soll mit **0,13134 m/s geradeaus** fahren. Was geschieht, wenn das rechte Rad stärker belastet wird? Die [C17-Demo](src/c/drive_loop_demo.c) lässt zwei identische Antriebsmodelle mit derselben Sollrampe fahren.

**Interaktiver Versuch.** Öffne [REG-01 im Messlabor](https://www.messlabor.cloud/amr-fahrsimulator.html) oder nach dem Herunterladen des Projekts `docs/amr-fahrsimulator.html` per Doppelklick. Die Three.js-Draufsicht zeigt zunächst die vollständigen Spuren. Starte die Fahrt mit ▶. Halte bei 1,40 s an und schalte die Zusatzlast rechts aus und ein. Vergleiche die rechte Motor-PWM. Springe dann zu 3,20 s und gehe mit → jeweils 20 ms weiter. Wie lange ändert sich die Achsposition noch?

Der Browser spielt lokal vorberechnete [Fahrten](docs/amr/README.md) ab. Nach Änderungen am [C-Versuch](src/drive_experiment.c) oder an der [C++-Odometrie](src/odometry.cpp) erneuert `make simulator` beide Reihen. Zum Öffnen brauchst du weder einen Server noch eine Internetverbindung.

[Eine interaktive Simulation für den AMR](docs/amr/interaktive-simulation.md) zeigt am Ausrollen nach der CAN-Sperre, warum Three.js für die Fahrversuche Vorrang hat. Später sollen kurze Lehrfilme aus Blender den mechanischen Aufbau erklären.

```sh
make run-regelkreis
./bin/drive_loop_demo --no-load
make lernen6 FALL=L03
make lernen6 FALL=S02
make -s regelkreis-csv > bin/regelkreis.csv
```

![Gierwinkel und rechte Motor-PWM über vier Sekunden. Bei Last rechts erhöht die Regelung die PWM und verringert die Rechtsdrehung.](images/regelkreis-vergleich.svg)

**Blau · Rückführung.** Im [Regelkreis](images/regelkreis-signalfluss.svg) macht KIN-01 aus dem Fahrwunsch zwei Radziele von je 4 rad/s. Die beiden PI-Regler aus PID-01 vergleichen ihre Rampen mit den gefilterten Encoderdrehzahlen. Die neue Motor-PWM wirkt im **nächsten** 20-ms-Fenster. KIN-02 ermittelt aus den rohen Drehzahlen die Bewegung der Achsmitte.

**Orange · Vorsteuerung.** Beide Motorwerte folgen nur der Rampe. Für 4 rad/s bei unbelasteten 10 rad/s ergeben sich 102 von 255 PWM-Schritten. Während der Last von 1,2 bis 2,4 s bleiben diese Werte konstant. Die Simulation setzt die erreichbare Drehzahl rechts bei voller PWM auf 6 rad/s herab.

| Beobachtung im Lastversuch | Radregelung | Vorsteuerung |
| --- | ---: | ---: |
| Motor-PWM rechts nach 1,4 s | 135 | 102 |
| Gierwinkel nach 2,4 s | −0,0799 rad | −0,3015 rad |
| Seitlicher Versatz nach 4,0 s | 13,6 mm rechts | 58,4 mm rechts |

**Selbst ausprobieren.** Vergleiche bei 1400 ms `right_pwm` mit und ohne Zusatzlast. Der Regler gibt rechts 135 bzw. 92 Schritte aus. In beiden Läufen bleibt `open_pwm` bei 102. [Kapitel 9 der Anwenderdokumentation](docs/anwenderdoku.md#9-zwei-fahrten-als-csv-vergleichen) zeigt, wie du beide CSV-Dateien erzeugst und Winkel, Drehrate und Sperre auswertest.

**Warum bleibt eine Abweichung?** Die Regelung korrigiert die Raddrehzahlen. Der seitliche Versatz geht nicht als Regelgröße ein. [S02](tests/test_drive_path.cpp) berechnet die Lage aus den simulierten Tickzuwächsen. Ohne Zusatzlast bleibt der Betrag des Gierwinkels in beiden Fahrten unter 0,005 rad.

**Stopp bei 3,2 s.** Das letzte simulierte Abstandstelegramm `0x110` traf bei 2,95 s ein. CAN-01 sperrt nach 250 ms. Die Motor-PWM fällt auf beiden Seiten sofort auf null. Die gefilterte Längsgeschwindigkeit beträgt noch 0,1180 m/s. In der Spalte `v EMA` siehst du die Wirkung von Trägheit und Messfilter.

Der [Regelkreis](include/drive_loop.h) akzeptiert auch Kurven, Rückwärtsfahrt und Drehung auf der Stelle. Die [20 C-Fälle](tests/test_drive_loop.c) prüfen unter anderem einseitige Störungen, Messfehler und Wiederanlauf. Die [beiden Fahrversuche](tests/test_drive_path.cpp) prüfen die Bahn. [Lernweg](docs/lernweg.md) und [AMR-Abgleich](docs/amr-abgleich.md) erklären die Modellannahmen. Die Versuche verwenden weder Fahrzeughardware noch eine reale Fahrfreigabe.

**Optionaler Firmwarevergleich.** `make amr-abgleich` prüft [Kinematik](tests/kinematics_reference.cpp), [Regler und PWM](tests/pid_reference.cpp) sowie [600 Regelschritte](tests/loop_reference.cpp) anhand der lokalen C++-Header und der Geschwindigkeitsformeln aus `controlTask` des AMR. Der Standardpfad ist `../../projekts/amr-fahrzeuglabor/amr-autonomy-lab`. Für einen anderen Ort gib `AMR_PROJEKT="/Pfad/zu/amr-autonomy-lab"` an. Der normale Build und alle 144 Fachtests laufen ohne Firmware.

## Bauen und prüfen

| Befehl | Ergebnis |
| --- | --- |
| `make` | Alle Programme mit C17 und C++17 unter `bin/` bauen |
| `make run-array` oder `make debug-array` | Ein Programm ausführen oder mit LLDB untersuchen |
| `make test` | C- und C++-Selbsttests einschließlich CAN-01 und Dateifehlern |
| `make test-pid` oder `make lernen3` | P01–P20 ausführen, wahlweise einzeln mit `FALL=P11` |
| `make lernen4` | K01–K20 und V01–V02 ausführen, wahlweise einzeln mit `FALL=K05` |
| `make test-kinematik` | Nur die 20 C17-Fälle einschließlich PID-01 prüfen |
| `make test-bewegung` | Die Radziele mit der C++17-Odometrie prüfen |
| `make lernen5` | F01–F20 und B01–B02 ausführen, wahlweise einzeln mit `FALL=F16` |
| `make test-vorwaertskinematik` | 20 C17-Fälle zu Radpaaren, Telegrammen und Tickzuwächsen prüfen |
| `make test-bahn` | Zwei Bahnvergleiche mit der C++17-Odometrie prüfen |
| `make lernen6` | L01–L20 und S01–S02, wahlweise einzeln mit `FALL=L20` |
| `make test-regelkreis` | Die 20 C17-Fälle zur geschlossenen Rückführung prüfen |
| `make test-fahrversuch` | Die beiden C++17-Fahrversuche mit der Odometrie prüfen |
| `make -s regelkreis-csv` | 200 Schritte mit Ticks, Drehzahlen, PWM und Gierwinkeln als CSV ausgeben |
| `make regelkreis-diagramm` | [Gierwinkel und Motor-PWM](images/regelkreis-vergleich.svg) mit Python 3 neu zeichnen |
| `make simulator` | Beide Fahrten für den [AMR-Fahrsimulator](docs/amr-fahrsimulator.html) aus dem C/C++-Modell neu erzeugen |
| `make test-simulator` | Beide gespeicherten Fahrten mit dem aktuellen Modell vergleichen, auch in `make check` |
| `make -s pid-csv` | 200 Schritte mit Drehzahlen und Stellgrößen als CSV auf der Standardausgabe ausgeben |
| `make pid-diagramm` | [SVG](images/pid-regelverlauf.svg) mit Python 3 aus der Simulation neu erzeugen |
| `make vergleich` | 33 Programmausgaben byteweise mit [Soll-Dateien](tests/erwartet/) vergleichen |
| **`make check`** | Alle 50 Programme bauen und ausführen, Tests und Vergleiche einschließen |
| `make matrix` | Vollständige Läufe für C17/C++17, C23/C++20 und C23/C++23 |
| `make asan` | Alle Programme mit AddressSanitizer und UndefinedBehaviorSanitizer prüfen |
| `make konventionen` | Format, ausgewählte Namen und öffentliche Header prüfen |
| `make doku` | Die [API-Übersicht](docs/api.md) und die Verträge aus [include/](include/) als HTML unter `bin/doxygen/html/index.html` erzeugen |
| `make lernuebersicht` | [Lernübersicht](docs/Lernübersicht_eine-seite-din-a4.md) erstellen und auf genau eine DIN-A4-Seite im Hochformat prüfen |
| `make pdf` | Beide Handbücher, Benutzerinfo, Entwicklerinfo und Lernübersicht in `output/pdf/` erzeugen |
| `make clean` | `bin/` einschließlich der API-Referenz und dort gespeicherter CSV-Dateien entfernen. Die PDFs bleiben erhalten. |

`make matrix` braucht Compiler mit Unterstützung für die neueren Sprachstände. `make konventionen` benötigt zusätzlich clang-format, clang-tidy und Doxygen. Die [Testanleitung](docs/konventionen/Python-C-Cpp-lokal-testen-mit-Git.md) beschreibt die Einzelziele und eine freiwillige Gegenprobe mit Python 3.

## Handbücher als PDF erzeugen

`make pdf` verwendet das Makefile, die Schriften und den AMR-Stil aus [unger-robotics/schreiben_md_pdf](https://github.com/unger-robotics/schreiben_md_pdf). Der C- und C++-Build bleibt davon unabhängig. Für den PDF-Bau brauchst du GNU Make, Pandoc 3.15, LuaLaTeX aus TeX Live 2026 mit `siunitx` und `pdflscape`, `rsvg-convert`, Python 3, qpdf und `pdfinfo` aus Poppler.

Falls die Vorlage noch fehlt, klone sie aus dem Projektordner einmal als Nachbarverzeichnis. Getestet ist [Stand `76b3b0f`](https://github.com/unger-robotics/schreiben_md_pdf/tree/76b3b0f).

```sh
git clone https://github.com/unger-robotics/schreiben_md_pdf.git ../schreiben_md_pdf
make pdf
```

Bei vorhandener Vorlage genügt `make pdf`. Das Makefile sucht der Reihe nach in `../schreiben_md_pdf`, `../schreiben_md_pdf_github` und `../../latex/schreiben_md_pdf_github`. Für einen anderen Ort gib den Pfad mit `make pdf SCHREIBEN_MD_PDF="/Pfad/zur/Vorlage"` an.

| Markdown-Quelle | Lokale Druckfassung |
| --- | --- |
| [Lernübersicht](docs/Lernübersicht_eine-seite-din-a4.md) | `output/pdf/Lernübersicht_eine-seite-din-a4.pdf` |
| [Benutzerinfo](docs/benutzerinfo.md) | `output/pdf/benutzerinfo.pdf` |
| [Entwicklerinfo](docs/entwicklerinfo.md) | `output/pdf/entwicklerinfo.pdf` |
| [Anwenderdokumentation](docs/anwenderdoku.md) | `output/pdf/anwenderdoku.pdf` |
| [Entwicklerdokumentation](docs/entwicklerdoku.md) | `output/pdf/entwicklerdoku.pdf` |

Bearbeite die Markdown-Quellen und [SVG-Grafiken](images/). Das [Bauskript](scripts/handbuecher.sh) arbeitet in einer temporären Kopie der Vorlage. Es prüft die PDF-Struktur und alle internen Sprungziele. Erst wenn auch die Lernübersicht auf genau eine DIN-A4-Seite im Hochformat passt, ersetzt es die bisherigen Fassungen. Git ignoriert die erzeugten PDFs. Die Lernübersicht und die beiden Handbücher werden separat im [Messlabor](https://www.messlabor.cloud/#grundlagen-in-c) veröffentlicht.

## Projektstruktur

```text
grundlagen_in_c/
├── docs/
│   ├── amr-fahrsimulator.html   Interaktive Draufsicht für REG-01
│   ├── amr/                Fahrspuren, Bedienung und lokale Three.js-Bibliothek
│   ├── amr-abgleich.md     AMR-Parameter, Datenformate und Nachweise
│   ├── benutzerinfo.md     Erster Fahrversuch mit und ohne Last
│   ├── anwenderdoku.md     Einstieg, CSV-Auswertung und Fehlersuche
│   ├── entwicklerinfo.md   Quellcode, Werkzeuge und Prüfablauf
│   ├── entwicklerdoku.md   Architektur, Schnittstellen und Prüfungen
│   ├── api.md              Startseite der Doxygen-Referenz
│   ├── iterationsplan.md   Zwölf Iterationen und Abschlussfahrt im Quadrat
│   ├── Lernübersicht_eine-seite-din-a4.md
│   ├── lernweg.md          Rechenwege und Gegenproben
│   └── konventionen/       Vier Leitfäden für die Übungen
├── images/                 Zeitdiagramme, Kinematik und Datenfluss als SVG
├── include/                Öffentliche Schnittstellen mit Doxygen-Verträgen
├── scripts/
│   ├── fahrspuren.cpp      Tickpaare beider Antriebe in Fahrspuren umrechnen
│   ├── three-offline.sh    Lokale Three.js-Bibliothek bei Bedarf erneuern
│   ├── handbuecher.sh      Druckfassungen bauen und prüfen
│   ├── pid_diagramm.py     Simulierte Drehzahl und PWM zeichnen
│   └── regelkreis_diagramm.py  Regelung und Vorsteuerung vergleichen
├── src/
│   ├── c/                  30 C-Programme mit main
│   ├── cpp/                8 C++-Programme mit main
│   ├── can01.c             Freigabe aus vorbereiteten Eingaben
│   ├── can_decode.c        Abstand und Raddrehzahlen aus CAN-Nutzdaten
│   ├── ring_buffer.c       Messwerte in zeitlicher Reihenfolge
│   ├── median_filter.c     Median aus fünf Messwerten
│   ├── odometry.cpp        Lage der Achsmitte im Startkoordinatensystem
│   ├── diff_drive.c        Vorwärtskinematik, inverse Kinematik und Tickumrechnung
│   ├── drive_loop.c        Freigabe, Kinematik, Radregler und Messwerte
│   ├── drive_experiment.c  Gemeinsamer Lastversuch für Konsole und Browser
│   ├── motor_model.c       Motorträgheit und Encoder für PID-01 und REG-01
│   ├── wheel_pid.c         PID-Kern für ein Rad
│   ├── wheel_control.c     Beide Regelkreise und PWM-Ausgabe
│   ├── funktionen.c        Ganzzahlrechnung und Bereichsprüfungen
│   └── liste.c             Gemeinsame Listenfunktionen
├── tests/
│   ├── test_*.c            CAN-01, Dekodierung, Ringpuffer, Median, PID, Kinematik und Regelkreis
│   ├── test_odometry.cpp   Bewegungsmodell und Radtelegramm
│   ├── test_motion.cpp     Kinematik und Odometrie im Zusammenspiel
│   ├── test_trajectory.cpp Vorwärtskinematik und Bahn der Achsmitte
│   ├── test_drive_path.cpp Fahrversuche mit geregelten Rädern
│   ├── test_simulator.cjs  Optionaler Browsertest für REG-01
│   ├── *_reference.cpp     Optionale Vergleiche mit dem lokalen AMR-Fahrknoten
│   ├── cases.h             Fallauswahl ab der zweiten Iteration
│   ├── test_*_cli.sh       Eingaben und Fehlerstatus der Kinematik- und Regelkreisdemos
│   ├── test_datei.sh       Inhalt und blockierte Schreibziele
│   ├── erwartet/           Sollausgaben
│   └── konventionen/       Regeln für clang-tidy und Doxygen
├── bin/                    Lokale Build-Ausgabe, von Git ignoriert
├── output/pdf/             Lokale Druckfassungen, von Git ignoriert
├── kanban_board.html       Lernfortschritt im Browser
├── Makefile
└── README.md
```

Das [Makefile](Makefile) erkennt Programmdateien direkt in `src/c/` und `src/cpp/`. Beide verwenden denselben Ausgabepfad für gleichnamige Programme. Der Build weist doppelte Namen deshalb zurück. Module ohne `main` liegen in `src/`. Ihre Quellen und Header werden den benötigten Programmen im Makefile zugeordnet.

| Schnittstelle | Verwendung in der ersten Iteration |
| --- | --- |
| [can01.h](include/can01.h) | [Berechnung](src/can01.c), [Demo](src/c/can01_demo.c), [Testfälle](tests/test_can01.c) |
| [funktionen.h](include/funktionen.h) | [Bibliothek](src/funktionen.c), [Rekursion](src/c/rekursion.c), [Grenztests](src/c/test-bibliothek.c) |
| [liste.h](include/liste.h) | [Liste](src/liste.c), [Beispiel](src/c/verkettete-liste.c), [Speichertest](src/c/test-speicher.c) |

## Vier Konventionen

1. Der [Lernplan zu Software und Standards](docs/konventionen/Fahrzeugtechnik-Robotik-Software-und-Standards.md) legt die Anforderungen und Sollwerte aller sechs Iterationen fest.
2. [Namenskonventionen](docs/konventionen/namenskonventionen_fahrzeugtechnik_robotik.md) erklären Modulpräfixe, Einheiten und Vorzeichen.
3. [Kommentarregeln](docs/konventionen/kommentar_konventionen_fahrzeugtechnik_robotik.md) beschreiben Verträge und Fehlerreaktionen.
4. Die [Anleitung zu lokalen Tests und Git](docs/konventionen/Python-C-Cpp-lokal-testen-mit-Git.md) führt durch die Prüfungen im Projekt.

## Themenübersicht

Jedes der folgenden Programme hat eine eigene `main`. Starte es mit `make run-<name>` ohne Dateiendung. `datei-io` und `class-person-v02` schreiben beim direkten Start in das aktuelle Verzeichnis. Die automatisierten Tests verwenden temporäre Ordner.

### C (`src/c/`)

| Programm | Thema |
| --- | --- |
| `hallo-in-c.c`, `halloC-v02.c` | Erstes Programm, Konsolenausgabe |
| `datentypen.c` | Datentypen und Wertebereiche |
| `schleifen.c` | `for` / `while` / `do-while`, `break` & `continue` |
| `rekursion.c` | Rekursion vs. Iteration (Fakultät) |
| `zeiger.c` | Zeiger und Adressen |
| `lokal-global-var.c` | Lokale vs. globale Variablen (Gültigkeitsbereich) |
| `dynamischer-speicher.c` | Heap: `malloc` / `free` / `realloc` |
| `array.c`, `mehrdim-array.c` | Arrays und mehrdimensionale Arrays |
| `string.c`, `string-funktionen.c` | Zeichenketten und `<string.h>`-Funktionen |
| `struct-led.c` | Strukturen (`struct`) |
| `enum.c` | Aufzählungstypen (`enum`) |
| `union-typedef.c` | `union` und `typedef` |
| `bitoperationen.c` | Bitoperatoren und Bitmasken |
| `funktionszeiger.c` | Funktionszeiger |
| `sortieren.c`, `suchen.c` | Sortier- und Suchverfahren |
| `verkettete-liste.c` | Einfach verkettete Liste |
| `datei-io.c` | Datei-Ein-/Ausgabe (schreibt `zahlen.txt`) |
| `dummy.c` | Minimales Programmgerüst |
| `test-bibliothek.c` | Rechenfunktionen, Eingabefehler und Überläufe |
| `test-speicher.c` | Speicher, Liste und Zeichenpuffer |
| `can01_demo.c` | Freigabe und Timeout im simulierten Zeitablauf |
| `sensor_demo.c` | Rohwert und Median im direkten Vergleich |
| `kinematics_demo.c` | Zehn Manöver oder ein eigener Fahrwunsch mit zwei Radzielen |
| `forward_demo.c` | Aus Radpaaren, CAN-Beispieldaten und Ticks die Fahrzeugbewegung bestimmen |
| `drive_loop_demo.c` | Regelkreis, Vorsteuerung, einseitige Last und CAN-01-Sperre |
| `pid_demo.c` | Rückkopplung mit zwei simulierten Antrieben, Lastwechsel und Stopp |

### C++ (`src/cpp/`)

| Programm | Thema |
| --- | --- |
| `odometry_demo.cpp` | Encoderimpulse und CAN-Drehzahlen getrennt in Radwege umrechnen |
| `hallo-in-c++.cpp`, `halloC++-v02.cpp` | Erstes C++-Programm (`std::cout`) |
| `class-person.cpp` | Klasse mit Zugriffsmethoden |
| `class-person-v02.cpp` | Konstruktor mit Initialisierungsliste und Ausgabe auf Bildschirm, in Datei und String |
| `class-led.cpp` | Klasse mit privaten/öffentlichen Membern |
| `vererbung.cpp` | Vererbung & Polymorphismus (`virtual` / `override`) |
| `stl-vector.cpp` | `std::vector`, `<algorithm>` (`sort`/`find`), range-based `for` |

## Eigene Beispiele ergänzen

Für eine feste Ausgabe erstellt `make erwartet-<name>` eine Soll-Datei oder ersetzt sie. Vor der Übernahme den Inhalt von Hand nachrechnen. Die Adressen in `array` und `zeiger` ändern sich pro Lauf. `make check` startet beide ohne festen Ausgabevergleich.

## Nutzungsrechte

[MIT](LICENSE) für C, C++, Skripte und den Simulator. Eigene Lehrgrafiken und Handbücher können auch unter [CC BY 4.0](LICENSES/CC-BY-4.0.txt) genutzt werden.

[Lizenz](LICENSE) · [Nutzungsrechte](docs/nutzungsrechte.md) · [Drittlizenzen und KI-Mitwirkung](DRITTLIZENZEN.md)
