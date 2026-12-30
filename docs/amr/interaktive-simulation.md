# Eine interaktive Simulation für den AMR

[Fahrsimulator REG-01](https://www.messlabor.cloud/amr-fahrsimulator.html) · [Bedienung und Tests](README.md) · [Lernweg](../lernweg.md#11-den-regelkreis-schließen)

**Three.js hat Vorrang für die interaktiven Fahrversuche. Blender soll später den mechanischen Aufbau und ausgewählte Abläufe veranschaulichen.** Die Fahrbewegung berechnen in beiden Fällen die C- und C++-Module des Kurses.

## Warum die Übung mit Three.js beginnt

Warum gibt der Regler bei 1,40 s für das rechte Rad einmal 92 und einmal 135 PWM-Schritte aus, obwohl der Fahrwunsch gleich bleibt? Im [Simulator](../amr-fahrsimulator.html) hältst du die Zeit an, schaltest zwischen den beiden Lastfällen um und siehst gleichzeitig die Fahrspuren, die rechte Motor-PWM und die CAN-Freigabe.

Die Draufsicht behält für x und y denselben Maßstab bei. Für den Vergleich zählt die Mitte der Radachse. Wenn sich die verkleinerten Fahrzeuge überdecken, zeigt **Messpunkte** beide Achsmitten mit ihrem jeweiligen Versatz.

### Ein Versuch in drei Schritten

1. **Vorhersagen.** Beide Räder sollen gleich schnell drehen. Am rechten Rad steigt die Last. Welche Spur wird stärker nach rechts abweichen?
2. **Vergleichen.** Springe zu **1,40 s**. Schalte die Zusatzlast aus und wieder ein. Die rechte PWM der PI-Regelung steigt im Vergleich der Fahrten von 92 auf 135 Schritte. Bei der Vorsteuerung bleibt sie bei 102. Die Radregler erhalten eine Rückmeldung von den Encodern.
3. **Erklären.** Springe mit eingeschalteter Last zu **3,20 s** und gehe mit → ein Fenster weiter. Welche Größe ändert sich trotz gesperrtem Antrieb?

| Zeit | CAN-01 | PWM links / rechts | x der Achsmitte mit PI-Regelung |
| ---: | --- | ---: | ---: |
| 3,18 s | freigegeben | 90 / 92 | 305,8 mm |
| 3,20 s | gesperrt | 0 / 0 | 308,1 mm |
| 3,22 s | gesperrt | 0 / 0 | 310,3 mm |

Die PWM bei 3,20 s gilt für das folgende Fenster. Bis 3,22 s legt der Roboter in x-Richtung noch rund 2,2 mm zurück. Das [Motormodell](../../src/motor_model.c) bildet Trägheit ab. Die Encoder zählen beim Ausrollen weiter.

Nach vier Sekunden liegt die Achsmitte mit PI-Regelung 13,6 mm rechts der Sollgeraden, mit Vorsteuerung 58,4 mm. Die PI-Regler beeinflussen die Raddrehzahlen. Für eine Rückkehr zur Geraden müsste ein zusätzlicher Regler den seitlichen Versatz und die Fahrtrichtung auswerten. Der [Fahrversuch S02](../../tests/test_drive_path.cpp) prüft die beiden Endlagen.

## Wie Rechenmodell und Darstellung zusammenarbeiten

```text
REG-01 in C17
CAN-01, Fahrwunsch, Radregler und Motormodell
  ├── Konsolendemo → Text und CSV
  └── Encoderimpulse je Antrieb und Rad
        ↓
      C++17-Odometrie → Position und Gierwinkel je 20-ms-Fenster
        ↓
      reg01.js → Three.js-Draufsicht, Zeitachse und Messwerte
```

Die [Konsole](../../src/c/drive_loop_demo.c) und der [Export](../../scripts/fahrspuren.cpp) rufen denselben [C-Versuch](../../src/drive_experiment.c) auf. Der Export berechnet mit der [Odometrie](../../src/odometry.cpp) für jede Lastvariante einen Startzustand und 200 Schritte. Die [Zeitsteuerung](simulator.js) wählt einen dieser Zustände aus. Bei halber Wiedergabegeschwindigkeit dauert der Versuch am Bildschirm acht Sekunden. Die simulierten vier Sekunden und alle Messwerte bleiben gleich.

Diese Aufteilung macht die Fahrt offline wiederholbar. Der Lastschalter wechselt zwischen den zwei vollständig berechneten Verläufen. Wer Laststärke, Reglerwerte oder Fahrwunsch ändern möchte, passt den C-Versuch an und erzeugt die Daten mit `make simulator` neu. Die [Prüfanleitung](README.md#daten-aus-c-und-c-erneuern) beschreibt den Vergleich mit dem Modell.

## Wann Blender sinnvoll wird

Eine räumliche Darstellung lohnt sich, wenn eine Frage von der Lage der Bauteile abhängt. Ein Beispiel ist der Abstand zwischen den Radmitten. In einer Explosionsansicht lassen sich Räder, Achsmitte und Encoder am Chassis verorten. Ein kurzer Film kann anschließend zeigen, wie aus zwei unterschiedlichen Radwegen eine Drehung entsteht.

| Aufgabe | Werkzeug | Stand |
| --- | --- | --- |
| Last wechseln, Zeit anhalten und Fahrspuren vergleichen | Three.js mit den Daten von REG-01 | Verfügbar |
| Kurven, Sollbahn und Querabweichung untersuchen | Three.js mit weiteren geprüften C/C++-Versuchen | Möglicher Ausbau zum [Quadratkurs](../iterationsplan.md) |
| Chassis, Räder und Sensoren räumlich erklären | Blender mit einer bearbeitbaren `.blend`-Datei | Spätere Ergänzung |
| Dasselbe Fahrzeug in der Draufsicht und im Lehrfilm zeigen | Modell als `.glb` für Three.js und als Szene für den Film | Spätere Ergänzung |

**Prüfkriterium für das spätere Modell.** Lege den Fahrzeugursprung in die Mitte der Radachse. Prüfe Maßstab, Fahrtrichtung, Drehsinn und Radzuordnung zuerst an einer geraden Fahrt und einer Linksdrehung. Verwende für einen Film des Lastversuchs dieselben Zeitstempel, Positionen und Gierwinkel wie im Browser. Bei 3,20 s muss die Ansteuerung auf null fallen, während das Fahrzeug noch ausrollt.
