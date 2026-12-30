# AMR-Fahrsimulator · REG-01

[Simulator im Browser starten](https://www.messlabor.cloud/amr-fahrsimulator.html) · [Handbücher](https://www.messlabor.cloud/#grundlagen-in-c) · [Three.js und Blender](interaktive-simulation.md) · [Lernweg](../lernweg.md#11-den-regelkreis-schließen) · [Projekt](../../README.md)

**Offline starten.** Lade das Projekt vollständig herunter und öffne [docs/amr-fahrsimulator.html](../amr-fahrsimulator.html) per Doppelklick. Der Ordner `amr` muss neben dieser Datei liegen. Die beiden Fahrten und Three.js liegen im Projekt. Bei fehlendem WebGL 2 zeigt der Browser dieselben Daten in einer vereinfachten 2D-Ansicht.

## Der erste Versuch

Beim Öffnen siehst du die vollständigen vier Sekunden. ▶ startet wieder am Anfang. Die blaue Linie steht für zwei PI-Radregler, die orange gestrichelte für die Vorsteuerung. Beide Antriebe starten in derselben Lage. Jedes Symbol steht für einen eigenen Versuch.

| Bedienung | Wirkung |
| --- | --- |
| ▶ oder Pause | Am Ende von vorn starten, sonst an der aktuellen Stelle fortsetzen |
| Zeitregler, Zeitmarke oder Klick in die PWM-Kurve | Zu einem abgeschlossenen 20-ms-Fenster springen und anhalten |
| ← und → | Je einen Schritt zurück oder vor |
| Pos1 und Ende | Zum ersten oder letzten Zustand springen |
| Tempoauswahl | 0,25-fache bis doppelte Abspielgeschwindigkeit bei unverändertem Modell |
| Zusatzlast rechts | Bei derselben Zeit zwischen beiden Versuchen wechseln |
| PI-Regelung und Vorsteuerung | Einzelne Spuren ein- oder ausblenden. Die Tabelle zeigt immer beide Versuche. |
| Messpunkte | Die Positionen der Achsmitten mit seitlichem Versatz statt der Fahrzeuge anzeigen |
| −, Einpassen und + | Ausschnitt verändern. Ziehe die vergrößerte Karte zum Verschieben. |

Die Leertaste startet oder pausiert die Wiedergabe. Hat ein Bedienelement den Fokus, gilt dessen übliche Tastaturbelegung.

## Was verraten die Spuren?

1. **Bei 1,40 s** liefert die PI-Regelung rechts 135 PWM-Schritte mit Last und 92 ohne Last. Die Vorsteuerung bleibt bei 102. Die gelbe Fläche markiert die Last am rechten Rad. Das erste belastete Fenster endet bei 1,22 s, das letzte bei 2,40 s.
2. **Bei 3,20 s** ist das letzte Abstandstelegramm 250 ms alt. CAN-01 sperrt. Die neue Motor-PWM ist null, die Ticks stammen aus dem gerade abgeschlossenen Fenster. Gehe weiter und beobachte, wie der Antrieb ausrollt.
3. **Bei 4,00 s** liegt die Achsmitte mit Last und PI-Regelung 13,6 mm rechts der Sollbahn, mit Vorsteuerung 58,4 mm. Die Regler korrigieren die Raddrehzahlen. Die seitliche Position ist keine Eingangsgröße des Reglers.

Die Startachse x verläuft im Bild nach rechts. Positives y und positive Gierwinkel zeigen nach links aus Sicht des Roboters. Für die Vorwärtsfahrt bedeutet ein negatives y eine Abweichung nach unten im Bild. Die Spuren sind maßstäblich, die Fahrzeuge verkleinerte Symbole mit drehenden Rädern. Das Tempo stammt direkt aus den Encoderfenstern. Die Konsolenspalte `v EMA` zeigt den geglätteten Wert.

## Daten aus C und C++ erneuern

Führe die Befehle im Projektstamm aus und lade danach die Seite neu.

```sh
make run-regelkreis
make lernen6 FALL=S02
make simulator
make test-simulator
```

[Konsole](../../src/c/drive_loop_demo.c) und [Export](../../scripts/fahrspuren.cpp) benutzen denselben [C-Versuch](../../src/drive_experiment.c) mit [CAN-01](../../src/can01.c), [Regelkreis](../../src/drive_loop.c) und [Motormodell](../../src/motor_model.c). Der Export integriert die Ticks beider Antriebe mit [odometry::integrate_ticks](../../src/odometry.cpp) und prüft die Winkel gegen die integrierten Gierraten. Der [Test S02](../../tests/test_drive_path.cpp) enthält unabhängige Referenzwerte.

[reg01.js](reg01.js) enthält je Lastvariante einen Startzustand und 200 Fenster. `pi` und `open` enthalten die Lage in mm und rad, die Geschwindigkeit in m/s, kumulierte Ticks und die nächste Motor-PWM. Radpaare stehen in der Reihenfolge links, rechts. [Draufsicht](draufsicht.js) und [Zeitsteuerung](simulator.js) lesen dieselbe Zeile. Der Browser steuert keine Hardware an. Die [Modellannahmen](../amr-abgleich.md) gelten auch hier.

`make test-simulator` vergleicht die gespeicherten Reihen mit einem neuen Lauf, ohne die Projektdatei zu überschreiben. Diese Prüfung gehört zu `make check`. Bei Änderungen am Szenario auch Zeitmarken, Achsen und Lerntexte prüfen.

## Optionaler Browsertest

Der [Browsertest](../../tests/test_simulator.cjs) benötigt Node.js und Playwright mit Chromium. Bei vorhandenem Playwright genügen die letzten beiden Befehle. Mit `CHROMIUM_PATH` kannst du ein vorhandenes Chromium auswählen.

```sh
npm install --prefix bin/browser --no-audit --no-fund playwright
bin/browser/node_modules/.bin/playwright install chromium
make bin/drive_loop_demo test-simulator
NODE_PATH="$PWD/bin/browser/node_modules" node tests/test_simulator.cjs
```

Für den Neuaufbau der lokalen [Three.js-Bibliothek](vendor/three.min.js) mit festgelegten Paketversionen dient `sh scripts/three-offline.sh`. Das Skript benötigt npm und einen gefüllten Paketcache oder Internetzugriff. Die [MIT-Lizenz](vendor/three.LICENSE.txt) liegt neben der Bibliothek.
