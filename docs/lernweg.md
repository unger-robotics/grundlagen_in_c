# Lernweg · Vom Messwert zum Sollwert

[Startseite](../README.md) · [Anwenderdokumentation](anwenderdoku.md) · [Entwicklerdokumentation](entwicklerdoku.md) · [Lokale Tests](konventionen/Python-C-Cpp-lokal-testen-mit-Git.md)

**Lernziel** — Du kannst erklären, wann ein Vorwärtsfahrwunsch übernommen wird und warum eine Zeitüberschreitung erst beim nächsten Aufruf wirksam wird. Bis einschließlich Abschnitt 6 brauchst du einen C17-Compiler und Make. Die Odometrie in Abschnitt 7 verwendet zusätzlich C++17.

## 1. Was kommt überhaupt an?

| Grundlage | Ausführen | Beobachtung |
| --- | --- | --- |
| [Bitoperationen](../src/c/bitoperationen.c) | `make run-bitoperationen` | Wie lässt sich ein einzelnes Statusbit abfragen? |
| [Strukturen](../src/c/struct-led.c) | `make run-struct-led` | Welche Werte gehören für eine Beobachtung zusammen? |
| [Aufzählungen](../src/c/enum.c) | `make run-enum` | Wie ersetzt ein sprechender Name eine Zahl? |
| [Datentypen](../src/c/datentypen.c) | `make run-datentypen` | Welcher Typ kann auch ein negatives Alter darstellen? |

Öffne jetzt [Can01Sample](../include/can01.h). Empfang und Messwertqualität sind zwei verschiedene Angaben. T05 beschreibt eine vorhandene Nachricht mit ungültigem Inhalt. Z03 beschreibt plausible Restwerte ohne empfangene Nachricht. Führe beide mit `make lernen FALL=T05` und `make lernen FALL=Z03` aus.

## 2. Einen Grenzwert isolieren

Decke zuerst die Ergebnisspalte in der [Testtabelle](konventionen/Fahrzeugtechnik-Robotik-Software-und-Standards.md) ab. Notiere deine Vorhersage. Ändere pro Vergleich genau eine Eingabe.

| Vergleich | Gleich bleibt | Geändert wird |
| --- | --- | --- |
| T03 und Z01 | Alter 10 ms | Abstand von 200 auf 201 mm |
| Z02 und T06 | Abstand 500 mm | Alter von 249 auf 250 ms |
| E01 und E07 | Empfang, Signalqualität, Abstand und Alter | Fahrwunsch von 37 auf 0 % |

```sh
make lernen FALL=T03
make lernen FALL=Z01
make lernen FALL=Z02
make lernen FALL=T06
make lernen FALL=E01
make lernen FALL=E07
```

Lies die Bedingungen in [can01.c](../src/can01.c) und begründe die Vergleichsoperatoren. Eine Lösung, die immer 0 % liefert, besteht 14 von 24 Fällen. E01 erkennt auch eine feste Freigabe von 50 %, weil der Wunsch 37 % beträgt.

## 3. Zeit und Reaktion auseinanderhalten

Starte `make run-can01`. Die [Demo](../src/c/can01_demo.c) prüft den letzten Empfang alle 10 ms und gibt ausgewählte Aufrufe aus. `0x110` kommt nominell alle 100 ms. Die [Zeitgrenze](../include/can01.h) lässt einen Ausfall zu. Zwei Intervalle mit jeweils 20 ms Verzögerung plus ein Prüftakt ergeben 250 ms.

![Zwei ausgefallene Nachrichten nach dem Empfang bei 463 ms. Die Frist endet bei 713 ms, die Prüfung bei 720 ms sperrt.](../images/can01-zeitverlauf.svg)

Decke den unteren Teil des Diagramms ab. Berechne aus dem letzten Empfang und dem 10-ms-Raster, wann der Sollwert auf 0 % fällt und wann er wieder auf 37 % steigt.

| Zeitpunkt | Beobachtung | Sollwert bei 37 % Wunsch |
| --- | --- | ---: |
| 0 ms | Noch kein Empfang | 0 % |
| 10 ms | Erster Empfang bei 3 ms, Alter 7 ms | 37 % |
| 110 ms | Empfang bei 103 ms nach genau 100 ms | 37 % |
| 230 ms | Empfang bei 223 ms nach 120 ms mit Jitter | 37 % |
| 400 ms | Letzter Empfang bei 223 ms, Alter 177 ms | 37 % |
| 470 ms | Empfang bei 463 ms nach 240 ms mit einem ausgefallenen Telegramm | 37 % |
| 710 ms | Zwei Solltermine verpasst, Alter 710 − 463 = 247 ms | 37 % |
| 713 ms | Rechnerische Grenze 463 + 250 ms | Kein Aufruf |
| 720 ms | Erster Aufruf nach dem Timeout, Alter 257 ms | 0 % |
| 770 ms | Neuer gültiger Empfang bei 763 ms | 37 % |
| 870 ms | Ungültiger Empfang bei 863 ms, Alter nur 7 ms | 0 % |

Warum gibt es bei 710 ms noch eine Freigabe? Das Telegramm enthält keinen Sequenzzähler. CAN-01 entscheidet nach dem tatsächlichen Alter. Vergleiche `make lernen FALL=T12` mit `make lernen FALL=T13`. Beide Fälle starten mit einem gültigen Wert. Nach 240 ms gilt er noch, nach 300 ms ist er veraltet.

Mit `make vergleich-can01_demo` prüfst du die [Sollausgabe](../tests/erwartet/can01_demo.txt). Die [Messprotokolle](amr-abgleich.md) belegen die Empfangsabstände. Die Demo simuliert die Telegrammausfälle. Telegrammempfang, Motortreiber und mechanisches Bremsen sind eigene Aufgaben.

## 4. Ergebnis festhalten

Führe `make lernen`, dann `make check` aus. Halte für jeden untersuchten Grenzfall die Eingaben, deine Vorhersage, den Sollwert aus der Tabelle, das gemessene Programmergebnis und die Begründung fest. Für die Weiterarbeit mit dem [Lernboard](../kanban_board.html) kannst du die Fall-IDs in der Notiz der CAN-01-Karte hinterlegen.

## 5. Zwei Telegramme des AMR dekodieren

Der [Decoder](../src/can_decode.c) prüft zuerst Kennung, Rahmentyp und Nutzlänge. Die [Schnittstelle](../include/can_decode.h) legt fest, was bei einem Fehler mit dem vorigen Wert passiert. Beide Nachrichten verwenden IEEE 754 binary32 in Little Endian. Ordne vier Bytes vom niederwertigsten zum höchstwertigen Byte und interpretiere das Bitmuster als Gleitkommazahl.

1. Bei `0x110` ergeben `F2 D2 4D 3E` das Bitmuster `0x3E4DD2F2`. Der Wert beträgt ungefähr 0,201 m. Multipliziere ihn mit 1 000 und runde auf 201 mm. Vergleiche bei `make lernen2 FALL=D01` dieselbe Messung mit drei verschiedenen Alterswerten.
2. Bei `0x210` ergeben `00 00 00 C0` links −2 rad/s und `00 00 00 40` rechts +2 rad/s. Nur das Vorzeichenbit unterscheidet sich. Prüfe mit `make lernen2 FALL=D07` die Radreihenfolge und die Grenzen von ±50 rad/s.
3. Was bedeutet `EC 51 80 40` auf `0x110`? Der Sensorknoten meldet bei fehlendem Echo 4,01 m. Dieser Wert liegt außerhalb des Messbereichs. `make lernen2 FALL=D05` prüft auch Werte knapp unter 0,02 und über 4,00 m.

Eine neue, fehlerhafte Abstandsnachricht verdrängt den zuvor gültigen Wert. Ein anderer Rahmentyp gehört dagegen nicht zu dieser Messreihe. Er darf weder die Gültigkeit auffrischen noch als neuer Wert gezählt werden. Die Zeit seit dem letzten Empfang muss der Aufrufer bei jeder Freigabeprüfung neu bestimmen.

## 6. Den gleitenden Median nachvollziehen

Starte `make run-sensoren`. Lies zuerst die Daten in der [Sensordemo](../src/c/sensor_demo.c), dann die [Sollausgabe](../tests/erwartet/sensor_demo.txt). Wie ändert sich das Fenster beim sechsten Empfang?

| Schritt | Zeitliche Reihenfolge in mm | Sortierte Kopie in mm | Median | Sollwert bei 37 % Wunsch |
| --- | --- | --- | --- | --- |
| 1–4 | 199, 201, 900, 200 | Fenster im Aufbau | Noch keiner | 0 % beim vierten Wert |
| 5 | 199, 201, 900, 200, 202 | 199, 200, **201**, 202, 900 | 201 mm | 37 % |
| 6 | 201, 900, 200, 202, 100 | 100, 200, **201**, 202, 900 | 201 mm | 0 % |
| 7 | Kein Echo (4,01 m) | Fenster geleert | Keiner | 0 % |
| 8 | 500 | Fenster im Aufbau | Noch keiner | 37 % |

Der [Ringpuffer](../src/ring_buffer.c) überschreibt beim sechsten Eintrag den ältesten Wert. Der [Medianfilter](../src/median_filter.c) sortiert eine Kopie. Nur so bleibt erkennbar, welche Probe als Nächstes aus dem Fenster fällt. Die fünf Plätze sind fest reserviert.

Ein neues, gültiges Telegramm wird genau einmal eingetragen. Zwischen zwei Empfängen steigt das Alter der letzten Probe. `make lernen2 FALL=M07` zeigt, dass der Filter bei einer Lücke von 240 ms seine Werte behält. Ab 250 ms muss der Aufrufer den Verlauf zurücksetzen. Beim nächsten gültigen Empfang steht die Anzeige wieder bei 1/5.

Der Filter dient der Anzeige. Die Freigabe hängt weiterhin von der aktuellen Rohmessung ab. `make lernen2 FALL=M05` prüft diesen Unterschied mit einem Sprung von 500 auf 100 mm.

## 7. Aus zwei Radwegen eine Lage berechnen

Starte `make run-odometrie` und vergleiche die [Demo](../src/cpp/odometry_demo.cpp) mit der [Sollausgabe](../tests/erwartet/odometry_demo.txt). Beide Beispiele beginnen bei (0, 0, 0) in der Mitte der Radachse. Die x-Achse zeigt beim Start nach vorn, die y-Achse nach links. Positive Winkel bedeuten Linksdrehung. Jeder Schritt setzt schlupffreies Rollen und konstante Radgeschwindigkeiten im jeweiligen Intervall voraus.

### Weg aus lokalen Encoderimpulsen

Für jede Seite gilt $s_i = \Delta N_i \cdot \pi d / N_i$. Dabei ist $\Delta N_i$ der Zuwachs seit der vorigen Ablesung und $N_i$ die kalibrierte Tickzahl pro Radumdrehung. Der Durchmesser $d$ beträgt 0,06567 m, die Spurweite $b$ beträgt 0,178 m.

- `make lernen2 FALL=O10` prüft zehn Umdrehungen. Links ergeben 7 486 / 748,6 und rechts 7 472 / 747,2 jeweils 10. Das entspricht auf beiden Seiten $10 \pi d \approx 2{,}063084$ m. Die Ausrichtung bleibt gleich.
- `make lernen2 FALL=O11` prüft 748 Ticks auf beiden Seiten. Links sind das rund 206,143 mm, rechts 206,529 mm. Die Differenz von 0,386 mm ergibt rund +0,002170 rad. Ein gemeinsamer Umrechnungsfaktor würde diese Drehung unterschlagen.

### Weg aus einem CAN-Drehzahlpaar

Der Fahrknoten hat die Impulse schon in rad/s umgerechnet. Pro Rad gilt $s_i = \omega_i (d/2) \Delta t$. Die Demo hält die gemeldete Drehzahl bis zum nächsten Zeitstempel konstant. Fünf Zeitstempel begrenzen vier Intervalle. Die Zeit nach dem letzten Empfang geht in keine Rechnung ein.

| Intervall | Links / rechts in rad/s | Erwartung |
| --- | --- | --- |
| 0–80 ms | +5 / +5 | 5 × 0,032835 m × 0,080 = 0,013134 m geradeaus. |
| 80–160 ms | −2 / +2 | Die Räder legen −5,2536 und +5,2536 mm zurück. Die Drehung beträgt 10,5072 / 178 = +0,059029 rad. |
| 160–240 ms | +5 / +5 | Weiter in der neuen Richtung bis ungefähr (0,026245 m, 0,000775 m). |
| 240–320 ms | 0 / +4 | Das linke Rad steht. Die Achsmitte beschreibt einen Bogen mit Radius 0,089 m. |

`make lernen2 FALL=O09` prüft die Drehung mit einem dekodierten CAN-Rahmen. `make lernen2 FALL=O12` halbiert die Zeit bei gleicher Drehzahl. Wie ändert sich der Weg?

### Vom Bogen zur Sehne

Für linken und rechten Radweg $s_L$ und $s_R$ in Metern und Spurweite $b > 0$ in Metern gilt

$$
s = (s_L + s_R) / 2, \qquad \Delta\psi = (s_R - s_L) / b.
$$

Mit dem halben Drehwinkel $a = \Delta\psi/2$ ist die gerichtete Sehnenlänge $c = s \sin(a)/a$. Bei $a=0$ verwendet die [Implementierung](../src/odometry.cpp) den Grenzwert $c=s$. Der alte Gierwinkel $\psi$ und die halbe Drehung bestimmen die Richtung.

$$
x' = x + c\cos(\psi+a), \qquad y' = y + c\sin(\psi+a), \qquad \psi' = \psi + \Delta\psi.
$$

Nach vier Viertelkreisen stimmt die Position wieder mit dem Start überein, der fortgeschriebene Winkel ist $2\pi$ rad. Prüfe den Fall mit `make lernen2 FALL=O05`. Bei ungültiger Geometrie oder nicht endlichen Werten liefert die Schnittstelle `std::nullopt`. Eine unveränderte Lage bei Stillstand ist dagegen ein gültiges Ergebnis.

## 8. Ergebnisse prüfen und weiterlernen

Mit `make lernen2` prüfst du alle 34 Fälle der zweiten Iteration. Führe anschließend `make check` aus, damit auch die erste Iteration und die festen Ausgaben geprüft werden. Halte in deiner Notiz jeweils die Eingaben, den selbst berechneten Sollwert, den Istwert und die Begründung fest.

**Vom Versuch zum eigenen Code.** Öffne nach `make doku` die [API-Übersicht](api.md) in der erzeugten Fassung unter `bin/doxygen/html/index.html`. Folge `can_decode_distance()` und `can01_command_pct()` zu den Verträgen. Übersetze dann das C17-Beispiel aus Kapitel 3 der [Entwicklerdokumentation](entwicklerdoku.md). Begründe, warum sich die Ausgabe ändert, obwohl die vier Datenbytes gleich bleiben.

Weitere Übungsideen sind die [binäre Suche](../src/c/suchen.c) mit Kennlinieninterpolation, PID-Regelung, das kinematische Einspurmodell sowie Pfadplanung und Sensorfusion.
