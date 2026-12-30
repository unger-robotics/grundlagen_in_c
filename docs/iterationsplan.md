# Iterationsplan · Vom CAN-Telegramm zum Quadratkurs

[README](../README.md) · [Lernweg](lernweg.md) · [Lernübersicht auf einer Seite](Lernübersicht_eine-seite-din-a4.md) · [AMR-Abgleich](amr-abgleich.md)

**Stand 30. Dezember 2026 · 6 von 12 Iterationen abgeschlossen · Als Nächstes folgt die Bahnregelung.**

**Ziel des Grundlagenprojekts.** Du entwickelst in C17 und C++17 einen simulierten autonomen mobilen Roboter (AMR) mit Differentialantrieb. Am Ende fährt er ein Quadrat mit einem Meter Seitenlänge, erreicht vier vorgegebene Positionen und richtet sich am Startpunkt wieder in Fahrtrichtung aus. Anhand der Fahrspur und der Messwerte kannst du erklären, wie das Fahrzeug auf Last und fehlende Telegramme reagiert.

## Abgeschlossen · Iterationen 1 bis 6

| Iteration | Thema | Status |
| ---: | --- | :---: |
| 1 | CAN-Freigabe und Timeout | ✅ |
| 2 | CAN-Dekodierung, Ringpuffer, Medianfilter, Odometrie | ✅ |
| 3 | PID-Regler für Raddrehzahlen | ✅ |
| 4 | Inverse Kinematik | ✅ |
| 5 | Vorwärtskinematik | ✅ |
| 6 | Geschlossener Regelkreis | ✅ |

**Warum folgt jetzt die Bahnregelung?** Im [Fahrversuch S02](../tests/test_drive_path.cpp) wirkt von 1,2 bis 2,4 Sekunden eine Zusatzlast am rechten Rad. Nach vier Sekunden liegt die Achsmitte mit Vorsteuerung **58,4 mm rechts** der Sollgeraden. Die beiden Radregler verringern den Versatz auf **13,6 mm**. Sie kennen die Raddrehzahlen. Wo die Achsmitte liegt und in welche Richtung der AMR zeigt, berechnet bereits die [Odometrie](../include/odometry.hpp). Ab Iteration 7 nutzt der äußere Regler diese Informationen zur Kurskorrektur.

Den Ausgangsversuch kannst du im Projektordner wiederholen.

```sh
make lernen6 FALL=S02
make run-regelkreis
./bin/drive_loop_demo --no-load
```

## Geplant · Iterationen 7 bis 12

| Iteration | Thema | Praktische Aufgabe | Algorithmen und Lernstoff |
| ---: | --- | --- | --- |
| **7** | Bahnregelung | Nach einer Störung zur Geraden zurückkehren | Querabweichung, Winkelfehler, Kaskadenregelung |
| **8** | Kurven- und Pfadverfolgung | Kreis und S-Kurve abfahren | Pure Pursuit, Koordinatentransformation, Trigonometrie |
| **9** | Geschwindigkeitsplanung | Beschleunigen, Kurvenfahrt und Abbremsen | Trapezprofil, Bremsweg, Grenzwerte |
| **10** | Zielpositionsregelung | Eine vorgegebene Position und Orientierung erreichen | Positionsfehler, Winkelnormierung, Zielzustände |
| **11** | Fahrzustandsautomat | Fahren, warten, anhalten, Fehler behandeln | Zustandsautomaten, Ereignisse, Prioritäten |
| **12** | Gesamtsimulation | Quadratkurs mit vier Wegpunkten absolvieren | Integration, Störsimulation, automatisierte Auswertung |

### 7 · Zur Geraden zurückkehren

Der äußere Regler berechnet aus dem seitlichen Abstand zur Sollgeraden und dem Richtungsfehler eine Sollgierrate. Die inverse Kinematik und die beiden Radregler aus den bisherigen Übungen setzen den Fahrwunsch um.

**Prüfversuch.** Fahre mit und ohne Bahnregelung unter gleicher Last. Starte zusätzlich parallel zur Geraden, einmal links und einmal rechts davon. Die erste Kurskorrektur muss jeweils zur Geraden weisen. Lege vorab Toleranzen für Quer- und Winkelfehler sowie ein Zeitfenster fest. Die Rückkehr gelingt, wenn beide Fehler während des gesamten Zeitfensters innerhalb der Toleranzen bleiben. Ein kurzes Überqueren der Linie reicht dafür nicht aus.

**Zwei getrennte Versuche.** Halte die Abstandstelegramme für den Rückkehrversuch aktuell und lasse dem AMR nach dem Lastwechsel Zeit zum Ausregeln. Im bisherigen Versuch greift bei 3,2 s die CAN-Sperre. Sie muss auch bei einer laufenden Kurskorrektur beide Motorwerte auf null setzen.

### 8 · Kreis und S-Kurve verfolgen

Pure Pursuit wählt einen Punkt auf dem Pfad vor dem Fahrzeug. Rechne diesen Punkt in das Fahrzeugkoordinatensystem um und bestimme daraus die Krümmung.

**Prüfversuch.** Bei 0,10 m/s und 0,50 m Radius beträgt die Sollgierrate auf einem idealen Linkskreis +0,20 rad/s. Auf dem gespiegelten Rechtskreis wechselt das Vorzeichen. Vergleiche bei der S-Kurve die größte und die mittlere absolute Querabweichung für zwei Vorschauweiten.

### 9 · Die Geschwindigkeit entlang des Pfads planen

Lege fest, wann der AMR beschleunigt, mit gleichbleibender Geschwindigkeit fährt und vor einer Kurve oder einem Ziel abbremst.

**Prüfversuch.** Starte und ende jeweils im Stillstand. Vergleiche bei konstanter Beschleunigung und Verzögerung eine lange Gerade mit einer Strecke, die für das Erreichen der Höchstgeschwindigkeit zu kurz ist. Im ersten Fall entsteht ein Trapezprofil, im zweiten ein Dreiecksprofil. Prüfe den Bremsbeginn, die Grenzwerte und den Stillstand am Streckenende.

### 10 · Position und Orientierung erreichen

Bewerte den Abstand der Achsmitte zum Ziel und den kleinsten Winkelfehler getrennt. Prüfe bei jedem Wegpunkt beide Größen vor dem Runden.

**Prüfversuch.** Ein Ziel mit richtiger Position und falscher Ausrichtung bleibt offen. Zwischen +179° und −179° beträgt der kleinste Winkelabstand 2°. Prüfe für beide Grenzen aus Iteration 12 je einen Wert knapp unter, genau auf und knapp über der Grenze. Halte den anderen Fehler dabei auf null.

### 11 · Fahrzustände und Unterbrechungen beherrschen

Unterscheide Fahren, Warten, Anhalten, Stillstand, Fehler und Ziel erreicht. Lege für jeden Übergang fest, welches Ereignis ihn auslöst und welcher Befehl bei gleichzeitigen Ereignissen Vorrang hat.

**Prüfversuch.** Kombiniere einen gültigen Fahrwunsch mit einem abgelaufenen Abstandstelegramm. Die Sperre hat Vorrang. Prüfe das Ausrollen anhand der Encoder und den Wiederanlauf nach erneuter Freigabe. Ein Halt wegen einer Störung darf keinen Zielerfolg auslösen.

### 12 · Den Quadratkurs auswerten

Die vier Wegpunkte beziehen sich auf die Startpose. Die positive x-Achse zeigt anfangs nach vorn, die positive y-Achse nach links. Positive Winkel bedeuten eine Linksdrehung.

```text
     y
     ↑
 1 m   WP3 ◄──────────── WP2
        │                 ▲
        │                 │
        ▼                 │
 0 m   WP4 ────────────► WP1  → x
       Start             1 m
```

| Reihenfolge | x | y | Sollausrichtung am Ziel |
| --- | ---: | ---: | ---: |
| WP1 | 1 m | 0 m | 0° |
| WP2 | 1 m | 1 m | 90° |
| WP3 | 0 m | 1 m | 180° |
| WP4 · Startpunkt | 0 m | 0 m | 0° |

**Der letzte Schritt zählt.** Der AMR erreicht WP4 von oben. Nach der letzten Geraden muss er sich wieder in die ursprüngliche Fahrtrichtung drehen.

**Abschlusskriterien für die Simulation**

- Alle vier Wegpunkte werden in der vorgegebenen Reihenfolge erreicht. Ein ausgelassenes Ziel bleibt ein Fehler, auch wenn der AMR wieder am Start steht.
- Pro Wegpunkt betragen der Abstand zur Zielposition höchstens **0,03 m** und der absolute Gierfehler höchstens **0,05 rad**. Der Querfehler unterwegs wird gesondert ausgewertet.
- Für die autonome Fahrt gelten höchstens **0,15 m/s** und eine Drehrate von höchstens **1,0 rad/s** im Betrag.
- Eine automatische Auswertung dokumentiert je Ziel Sollpose, Istpose, beide Fehler und das Ergebnis. Vergleiche eine störungsfreie Fahrt mit einer Fahrt unter einseitiger Last. Prüfe einen Telegrammausfall in einem eigenen Durchlauf und protokolliere den Halt getrennt vom Zielerfolg.

**Herkunft der Vorgaben.** Die Route folgt dem Navigationstest IT-05 in `amr/scripts/nav_test.py`. Die Grenzwerte stammen aus FA-03, NFA-05 und NFA-07 der Anforderungsliste `docs/anforderungsliste-L1.md` im AMR-Projekt `amr-autonomy-lab` (Stand `325c98b7ead5`). Der Quadratkurs schließt die lokale Lernsimulation ab. Die Prüfung am realen Fahrzeug bleibt Teil des AMR-Projekts.

## Arbeitsweise für jede Iteration

1. **Vorhersagen.** Lege Eingaben, Sollwerte und Prüfkriterien vor dem Versuch fest. Begründe neue Toleranzen nach dem Leitfaden [Software und Standards](konventionen/Fahrzeugtechnik-Robotik-Software-und-Standards.md).
2. **Umsetzen.** Beachte die [Namenskonventionen](konventionen/namenskonventionen_fahrzeugtechnik_robotik.md) für Einheiten und Bezugssysteme. Dokumentiere Schnittstellen und Fehlerfälle nach den [Kommentarkonventionen](konventionen/kommentar_konventionen_fahrzeugtechnik_robotik.md).
3. **Prüfen.** Ergänze Makefile und Tests. Vergleiche Soll- und Istwerte nach der [Testanleitung](konventionen/Python-C-Cpp-lokal-testen-mit-Git.md). Führe anschließend `make check` und `make konventionen` aus.
4. **Erklären.** Zeige die Wirkung an einer Fahrspur oder Messreihe. Aktualisiere README, Lernübersicht, Anwender- und Entwicklerdokumentation und trage den erreichten Stand hier ein.

## Vertiefung nach dem Grundlagenprojekt

| Vertiefung | Themen |
| --- | --- |
| Sensorfusion | Encoder, IMU, Komplementärfilter, Kalman-Filter |
| Umfelderfassung | LiDAR, Hinderniserkennung, Belegungskarten |
| Lokalisierung | Positionsschätzung, SLAM |
| Pfadplanung | Dijkstra, A\*, Kostenkarten |
| Verhaltensplanung | Warten, Ausweichen, Umplanen |
| Autonomes Fahren | ROS 2, Nav2, Integration und Validierung |
