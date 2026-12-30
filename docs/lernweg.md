# Lernweg · Vom Messwert zum Sollwert

[Startseite](../README.md) · [Anwenderdokumentation](anwenderdoku.md) · [Entwicklerdokumentation](entwicklerdoku.md) · [Lokale Tests](konventionen/Python-C-Cpp-lokal-testen-mit-Git.md)

**Für die erste Runde** findest du in der [Benutzerinfo](benutzerinfo.md) zwei Startbefehle für CAN-01 und den Lastversuch. Die [einseitige Lernübersicht](Lernübersicht_eine-seite-din-a4.md) enthält zu jeder Übung einen Einzeltest. Vergleiche nach dem Test deine Vorhersage mit dem Rechenweg unten. Für die Arbeit am Code ordnet die [Entwicklerinfo](entwicklerinfo.md) die Prüfungen den Modulen zu.

**Lernziel** — Du kannst erklären, wann ein Vorwärtsfahrwunsch übernommen wird und warum eine Zeitüberschreitung erst beim nächsten Aufruf wirksam wird. Bis einschließlich Abschnitt 6 brauchst du einen C17-Compiler und Make. Die Odometrie in Abschnitt 7 und die Gegenproben in den Abschnitten 9 bis 11 verwenden zusätzlich C++17. Zum Schluss kannst du aus einem Fahrwunsch beide Raddrehzahlen herleiten und erklären, wie das gemessene Radpaar die nächste Motor-PWM beeinflusst.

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

## 8. Zwei Räder unabhängig regeln

Starte `make run-pid`. Verfolge erst die linke Seite, dann die belastete rechte Seite. Der Fahrknoten gewinnt aus den lokalen Zählerdifferenzen alle 20 ms eine Drehzahl. Das CAN-Telegramm `0x210` zeigt nur jede vierte Regelperiode. Eine Nachricht viermal als neue Messung einzutragen würde den Regler mit veralteten Werten versorgen.

### Vom Tick zur Rückführung

Für den Zuwachs $\Delta N_i$ in einem Zeitfenster $\Delta t$ gilt $\omega_i = 2\pi\Delta N_i/(N_i\Delta t)$. Die exponentielle Glättung gewichtet die neue Drehzahl mit 0,3 und den vorherigen Filterwert mit 0,7. Die [Kalibrierung](../include/drive_calibration.h) stammt vom AMR.

Bei einem positiven Tick links in 20 ms ergeben sich 0,419662 rad/s. Ausgehend von null liefert der Filter 0,125899 rad/s. Im nächsten Fenster ohne Bewegung bleiben 0,088129 rad/s übrig. Prüfe mit `make lernen3 FALL=P12` auch das negative Vorzeichen des rechten Encoders.

### Vom Fehler zur Stellgröße

Die Rampe ändert den Sollwert um höchstens $5 \Delta t$ rad/s für die Dauer in Sekunden. Verwende den Rampenwert und den geglätteten Istwert im [Reglerkern](../src/wheel_pid.c). Der Fehler $e$ ist Soll minus Ist. Die Funktion $B$ begrenzt einen Wert auf das Intervall $[-1,1]$.

$$
P_k = K_p e_k,\qquad I_k = B(I_{k-1} + K_i e_k \Delta t),\qquad
\alpha_D = \frac{\Delta t}{0{,}02+\Delta t}.
$$

$$
q_k = (1-\alpha_D)q_{k-1}+\alpha_D \frac{e_k-e_{k-1}}{\Delta t},\qquad
u_k = B(P_k + I_k + K_d q_k).
$$

Vor dem ersten Aufruf sind $I$, $q$ und der alte Fehler null. Der AMR nutzt Kp = 0,4, Ki = 0,1 und Kd = 0. Bei konstantem Fehler wächst der I-Beitrag bis maximal +1 bzw. minimal −1. Diese Begrenzung ist der Windup-Schutz des Fahrknotens. Die Ausgangsbegrenzung allein würde das Anwachsen des I-Beitrags nicht verhindern.

| Versuch | Vorhersage prüfen |
| --- | --- |
| `make lernen3 FALL=P01` | 1 rad/s Abweichung ergibt nach 20 ms den Ausgang 0,4 + 0,002 = 0,402. Nach 40 ms sind es 0,404. |
| `make lernen3 FALL=P05` | Mit Kd = 0,01 steigt der Ausgang im ersten Schritt auf 0,652. Fällt der Fehler auf null, liefert der Filter einen negativen Beitrag und der Ausgang wird −0,123. |
| `make lernen3 FALL=P07` | Bei I = 1 und dem nächsten Fehler −1 rad/s ergibt sich 0,998 − 0,4 = 0,598. |
| `make lernen3 FALL=P11` | Trotz Radwunsch 4 rad/s beginnt die Rampe bei 0,1 rad/s. Die ersten beiden Stellgrößen 0,0402 und 0,0806 führen zu 0 und 35 PWM-Schritten. |
| `make lernen3 FALL=P20` | Bei 210, 230 und 250 ms Abstandsalter entstehen 0, 35 und 0 PWM-Schritte. Bei neuer Freigabe beginnt die Rampe wieder bei 0,1 rad/s. |

**Vergleich am selben Modell.** Mit `make run-pid-d` wiederholst du die Fahrt mit Kd = 0,01 s²/rad. Die Rampe erzeugt im ersten Fenster einen Fehler von 0,1 rad/s. Der D-Beitrag beträgt 0,025. Damit steigt die Stellgröße von 0,0402 auf 0,0652. Beide Werte liegen unter der Totzone. Erst nach 60 ms unterscheiden sich die PWM-Werte beider Versuche. Erkläre anhand der Anlaufschwelle, warum sich die unterschiedlichen Stellgrößen nach 40 ms noch gleich auswirken.

### Von der Stellgröße zur Rückwirkung

Die [Radregelung](../include/wheel_control.h) gibt für die Meldung `0x220` das Produkt $255 u$ als Ganzzahl in Richtung null aus. Bei einem Betrag von 0,08 ergibt das 20. Die Endstufe im Modell verwendet dafür die Anlaufschwelle 35. Unter 0,08 bleibt ihre PWM null. Probiere `make lernen3 FALL=P15`.

![Die zusätzliche Last wirkt nur rechts. Bei der Sperre nach 3,2 s fällt die PWM sofort auf null.](../images/pid-regelverlauf.svg)

Der [Beispielmotor](../src/c/pid_demo.c) verwendet den Motorwert des letzten Schritts. Pro Fenster legt er ein Zehntel der Differenz zwischen aktueller und stationärer Drehzahl zurück. Diese ist der PWM-Wert geteilt durch 255, multipliziert mit 10 rad/s bzw. 6 rad/s unter Last. Der Weg je Fenster ergibt neue Encoderticks. Bruchteile gehen ins nächste Fenster ein.

1. Vergleiche bei 1 200 und 1 400 ms beide Istwerte und die PWM. Warum steigt die PWM rechts, obwohl die Drehzahl sinkt?
2. Vergleiche 3 180, 3 200 und 3 220 ms. Die Freigabe fällt bei 3 200 ms weg. Beide Ausgänge sind null. Messfilter und Motormodell zeigen noch Bewegung.
3. Erzeuge mit `make -s pid-csv` die 200 Datensätze. Prüfe die letzte Zeile gegen das [Sollprotokoll](../tests/erwartet/pid_demo.txt). Die [Modellannahmen](amr-abgleich.md) trennen Firmwareparameter und synthetische Last.

## 9. Inverse Kinematik für den Differentialantrieb

**Aufgabe.** Die Achsmitte soll mit $v = 0{,}178$ m/s fahren. Der Roboter soll sich gleichzeitig mit $\Omega = +1$ rad/s um seine Hochachse drehen. Welches Rad muss schneller drehen? Berechne beide Ziele, bevor du die [Demo](../src/c/kinematics_demo.c) startest.

![Von der Drehung auf der Stelle zum Linksbogen bei gleichbleibender Gierrate.](../images/kinematik-differentialantrieb.svg)

**1. Geschwindigkeit an den Rädern.** Der [AMR](amr-abgleich.md) hat die Spurweite $b = 0{,}178$ m. Jedes Rad liegt 0,089 m von der Achsmitte entfernt. Bei positiver Gierrate und Vorwärtsfahrt fährt das linke Rad innen. Ziehe links $\Omega b/2$ ab und addiere denselben Anteil rechts. Dieser Weg funktioniert auch bei Drehung auf der Stelle und bei Geradeausfahrt, weil keine Division durch die Gierrate nötig ist.

| Größe | Links | Rechts |
| --- | ---: | ---: |
| Geschwindigkeit am Rad in m/s | 0,178 − 0,089 = 0,089 | 0,178 + 0,089 = 0,267 |
| Durch den Radius 0,032835 m teilen | 2,71052 rad/s | 8,13157 rad/s |
| Bei 50 % Motorlimit | 1,35526 rad/s | 4,06578 rad/s |

**2. Drehpunkt verschieben.** Wiederhole die Rechnung bei unveränderter Gierrate mit $v = 0{,}089$ m/s und danach $v = 0$. Im ersten Fall steht das linke Rad still, im zweiten rollen die Räder gegensinnig. Mit 0,05 m/s liegt der Drehpunkt dazwischen. Prüfe K08. Ändere anschließend nur das Vorzeichen von $v$ für den ursprünglichen Bogen und erkläre die beiden negativen Radwerte von K07.

```sh
make run-kinematik
./bin/kinematics_demo 0.178 1 50
./bin/kinematics_demo 0.05 1
make lernen4 FALL=K08
make lernen4 FALL=K19
```

**3. Vom Ziel zum Motor.** Die [Kinematik](../include/diff_drive.h) gibt die Radziele vor der Rampe aus. K19 verwendet links 0 und rechts 5,42104 rad/s. Ohne neue Bewegung steigt der rechte Rampensollwert über 0,1 auf 0,2 rad/s. Nach 40 ms liefert PID-01 rechts 35 PWM-Schritte. Bei K20 führt eine Sperre beide Ausgänge auf null. Die ausgegebene PWM ist keine Drehzahl.

**4. Rückweg über die Odometrie.** Nimm für diese Gegenprobe an, dass beide Räder dem Soll sofort folgen. Aus den Winkelgeschwindigkeiten ergeben sich $v = r(\omega_R + \omega_L)/2$ und $\Omega = r(\omega_R - \omega_L)/b$. K12 halbiert beide Werte. Der Bahnradius $v/\Omega$ bleibt 0,178 m, der Winkel von 1 rad wird nach zwei Sekunden erreicht.

```sh
make lernen4 FALL=V01
make lernen4 FALL=V02
```

[V01](../tests/test_motion.cpp) integriert den Bogen mit der [Odometrie](../src/odometry.cpp) aus Abschnitt 7. Vom Ursprung aus ergibt die Kreisgeometrie $x = 0{,}178 \sin(1) \approx 0{,}149782$ m und $y = 0{,}178 (1-\cos(1)) \approx 0{,}081826$ m. V02 prüft 1 323 Kombinationen gegen die direkt berechnete Bewegung. Für die Schätzung am echten Fahrzeug brauchst du gemessene Drehzahlen oder Ticks.

## 10. Vorwärtskinematik für den Differentialantrieb

**1. Vorhersagen.** Decke die rechte Zeichnung ab. Beide Räder drehen sich zunächst mit 4 rad/s. Jetzt wird das linke um 2 rad/s langsamer, das rechte um 2 rad/s schneller. Was geschieht mit der Geschwindigkeit der Achsmitte? In welche Richtung zeigt die Fahrzeugnase nach einem kurzen Zeitintervall?

![Ein Linksbogen lässt sich in Geradeausfahrt und Linksdrehung zerlegen.](../images/vorwaertskinematik.svg)

**2. Ausführen und nachrechnen.**

```sh
make run-vorwaertskinematik
./bin/forward_demo 2 6
./bin/forward_demo 6 2
make lernen5 FALL=F04
```

Multipliziere die Raddrehzahlen mit dem Radius von 0,032835 m. Links erhältst du 0,065670 m/s, rechts 0,197010 m/s. An der Achsmitte liegt der Mittelwert. Pro Sekunde legt das rechte Rad 0,131340 m mehr zurück als das linke. Die Spurweite beträgt 0,178 m.

$$
v = \frac{0{,}065670+0{,}197010}{2}\,\mathrm{m/s}
= 0{,}131340\,\mathrm{m/s}, \qquad
\Omega = \frac{0{,}197010-0{,}065670}{0{,}178}\,\mathrm{rad/s}
\approx 0{,}737865\,\mathrm{rad/s}.
$$

Beim Vertauschen der beiden Räder bleibt die Summe gleich. Die Differenz wechselt ihr Vorzeichen. Probiere anschließend `-2 2` und `0 4`. Markiere für beide Fälle den Drehpunkt. Für $\Omega \ne 0$ ist sein seitlicher Abstand mit Vorzeichen $v/\Omega$. Bei Geradeausfahrt entfällt die Division.

**3. Den Signalweg verfolgen.** In [F14](../tests/test_forward.c) trägt `0x210` die acht Bytes `00 00 00 40 00 00 C0 40`. Der [Decoder](../src/can_decode.c) liefert nach erfolgreicher Prüfung +2 und +6 rad/s. Damit kannst du die [Vorwärtskinematik](../src/diff_drive.c) direkt aufrufen. Bei einer falschen Länge in F15 löscht der Decoder beide Felder. Woran erkennst du, dass du daraus keinen Stillstand ableiten kannst?

**4. Eine Eingabe ändern.**

```sh
./bin/forward_demo --ticks 10 10 20
./bin/forward_demo --ticks 10 9 20
./bin/forward_demo --ticks 10 9 40
make lernen5 FALL=F20
```

Je Rad teilst du die Tickdifferenz durch die Zahl der Ticks pro Umdrehung, multiplizierst mit $2\pi$ und teilst durch die gemeinsame Zeit in Sekunden. Bei zehn Ticks in 20 ms ergeben sich links $2\pi \cdot 10/(748{,}6 \cdot 0{,}020) \approx 4{,}196624$ rad/s und rechts mit 747,2 Ticks pro Umdrehung etwa 4,204487 rad/s. Das erklärt den kleinen positiven Wert in F16.

| Ticks links und rechts | Dauer | $v$ in m/s | $\Omega$ in rad/s |
| --- | ---: | ---: | ---: |
| 10 und 10 | 20 ms | 0,137925 | +0,001450 |
| 10 und 9 | 20 ms | 0,131023 | −0,076108 |
| 10 und 9 | 40 ms | 0,065511 | −0,038054 |

Wenn du die Tickzahlen beibehältst und die Messzeit verdoppelst, halbieren sich beide Geschwindigkeiten. Die Radwege bleiben gleich. F20 zeigt für die zweite Zeile den ersten Filterschritt von PID-01. Bei einem Startwert von null bleiben zunächst 30 % der beiden Rohwerte. Das ergibt 0,039307 m/s und −0,022832 rad/s. Eine weitere Filterung würde das Ergebnis erneut verändern. Der [Fahrknoten](amr-abgleich.md) sendet auf `0x210` bereits gefilterte Werte.

**5. Eine Gegenprobe entwerfen.** Nimm für den Linksbogen aus Schritt 2 während 80 ms konstante Drehzahlen an. Im Ursprung zeigt die Fahrzeugnase entlang x. Berechne den Gierwinkel $\psi = \Omega \cdot 0{,}080\,\mathrm{s} \approx 0{,}0590292$ rad. Bei $R = v/\Omega = 0{,}178$ m erhältst du $x = R\sin(\psi) \approx 10{,}5011$ mm und $y = R(1-\cos(\psi)) \approx 0{,}3100$ mm. Die 80 ms sind hier ein angenommenes Intervall zwischen zwei Telegrammen. Für die momentane Gierrate allein brauchst du diese Zeit nicht.

Vergleiche das Ergebnis mit `make lernen5 FALL=B01`. Entwirf dann ein eigenes Tickpaar für [B02](../tests/test_trajectory.cpp) und prüfe mit der Demo, ob sich bei geänderter Zeit die gleiche Lage ergibt. Multipliziere dazu die Geschwindigkeiten mit der jeweiligen Dauer und verwende die Bogenrechnung aus Abschnitt 7.

## 11. Den Regelkreis schließen

**1. Vorhersagen.** Beide Räder sollen 4 rad/s erreichen, ab 1,2 s steigt die Last rechts. Zeichne zwei Kurven für die rechte Motor-PWM. Eine Steuerung kennt nur die Sollrampe. Die andere bekommt in jedem Fenster die Ticks zurück. Welche Kurve sollte auf die Last reagieren? Wird der AMR am Ende wieder auf der Startachse stehen?

Öffne den [AMR-Fahrsimulator](amr-fahrsimulator.html) lokal. Klicke auf **1,2 s** und gehe mit → einen Schritt weiter. Welches Fenster erfasst erstmals die Last? Schalte bei **1,40 s** die Zusatzlast aus und wieder ein. Vergleiche anschließend bei **2,40 s** mit **Messpunkte** den Versatz beider Achsmitten. Prüfe bei **3,20 s**, ob null PWM und Stillstand zusammenfallen. Die [Bedienung](amr/README.md) erklärt den Bezug zur C-Demo.

```sh
make run-regelkreis
./bin/drive_loop_demo --no-load
make lernen6 FALL=L03
make lernen6 FALL=L20
```

![Geradeausfahrt mit PI-Regelung und Vorsteuerung. Die Last am rechten Rad verändert den Gierwinkel.](../images/regelkreis-vergleich.svg)

**2. Den ersten Tick nachrechnen.** Der [Regelkreis](../src/drive_loop.c) fragt erst das vergangene Fenster ab. Die [Motoren](../src/motor_model.c) starten aus der Ruhe. Bei 20 ms beträgt die Stellgröße 0,0402. Sie liegt unter der Totzone. Erst bei 40 ms bewirken 0,0806 am Reglerausgang durch die Anlaufschwelle 35 PWM-Schritte.

Für die synthetische Motordrehzahl $\omega$ mit Zeitkonstante $\tau = 0{,}2$ s, Motorschritten $p$ und Drehzahl bei voller PWM $\omega_{\max}$ rechnet die Simulation pro Fenster

$$
\omega_{k+1} = \omega_k + \frac{\Delta t}{\tau}\left(\omega_{\max}\frac{p_k}{255} - \omega_k\right).
$$

| Zeitpunkt | Vorige PWM links | Modelldrehzahl links in rad/s | Ticks links im Fenster | Neue PWM links |
| --- | ---: | ---: | ---: | ---: |
| 20 ms | 0 | 0 | 0 | 0 |
| 40 ms | 0 | 0 | 0 | 35 |
| 60 ms | 35 | 0,137255 | 0 | 35 |
| 80 ms | 35 | 0,260784 | 1 | 35 |

Für das Fenster bis 60 ms ergeben sich links $0{,}137255 \cdot 0{,}020 \cdot 748{,}6/(2\pi) \approx 0{,}327$ Ticks. Der Rest bleibt erhalten. Im nächsten Fenster kommen etwa 0,621 Ticks hinzu. Die Summe wird auf einen Tick gerundet. Der negative Rest geht ins nächste Fenster ein. Lösche gedanklich den Rest nach jedem Schritt. Was passiert dann bei einer konstanten Bewegung von nur 0,1 Tick je Fenster? [L16](../tests/test_drive_loop.c) prüft genau dieses Rundungsproblem.

**3. Die Rückführung finden.** Folge dem grünen Pfeil. In welches Fenster fällt die Wirkung der neuen PWM?

![Zwei Radregelkreise. Die gefilterten Drehzahlen gehen zurück an die PI-Regler, die ungefilterten an KIN-02 zur Auswertung.](../images/regelkreis-signalfluss.svg)

Ein Tick links entspricht bei 20 ms rund 0,41966 rad/s. Bei der ersten von null verschiedenen Messung übernimmt der Filter 30 %, also rund 0,12590 rad/s. Die Rampe steht bei 0,4 rad/s. Der linke Regler verarbeitet den Fehler $0{,}4-0{,}12590=0{,}27410$ rad/s. KIN-02 ermittelt aus dem ungefilterten Radpaar gleichzeitig 0,013793 m/s. Die Berechnung verwendet jedes Fenster genau einmal. Das bereits geglättete Telegramm `0x210` wäre für diesen schnellen Kreis die falsche Quelle.

**4. Die Last variieren.** Erzeuge die zwei Reihen. Vergleiche bei 1 400 ms jeweils die Spalten `right_radps`, `right_pwm` und `open_pwm`.

```sh
make -s regelkreis-csv > bin/mit-last.csv
./bin/drive_loop_demo --csv --no-load > bin/ohne-last.csv
make lernen6 FALL=L08
make lernen6 FALL=S02
```

Die Vorsteuerung nutzt die Rampe geteilt durch 10 rad/s. Bei 4 rad/s sind das 40 % und damit 102 PWM-Schritte. Unter Last strebt das rechte Rad mit dieser PWM nur noch $6 \cdot 102/255 = 2{,}4$ rad/s an. Der Regler erkennt die Abweichung und erhöht rechts die PWM bei 1 400 ms auf 135. Vergleiche auch die linke Seite. In L08 siehst du, warum ein negativer Reglerausgang bei kleiner Abweichung noch keine negative Motor-PWM ergibt.

**5. Die Bahn kontrollieren.** Summiere bis 2 400 ms die Spalten `left_ticks` und `right_ticks` des geregelten Versuchs. Aus 805 und 752 Ticks ergeben sich wie in Abschnitt 7 zwei Radwege. Die Drehung ab dem Start beträgt

$$
\psi = \frac{2\pi \cdot 0{,}032835}{0{,}178}
\left(\frac{752}{747{,}2}-\frac{805}{748{,}6}\right)
\approx -0{,}079877\,\mathrm{rad}.
$$

Die Vorsteuerung liefert im Modell 859 und 663 Ticks und damit −0,301538 rad. Der Winkel folgt direkt aus den Summen. Für den Ort ist die Reihenfolge der Schritte wichtig. [S02](../tests/test_drive_path.cpp) integriert deshalb alle 200 Radwegpaare einzeln. Nach vier Sekunden bleibt die Achsmitte mit Regelung 13,6 mm rechts der Startachse, mit Vorsteuerung 58,4 mm. Die beiden Regler erhalten keine Rückmeldung über die seitliche Position.

**6. Die Sperre untersuchen.** Bei 3 180 ms ist das letzte Abstandstelegramm 230 ms alt. Beim nächsten Regelaufruf greift die Grenze von CAN-01. Prüfe, weshalb die Ticks noch von null abweichen. Vergleiche die gültige Sperre in L13 und das ungültige Encoderfenster in L10. Welche Zustände muss der erste Schritt nach der Freigabe wieder aufbauen?

## 12. Ergebnisse prüfen und weiterlernen

Mit `make lernen2` prüfst du alle 34 Fälle der zweiten Iteration. Mit `make lernen3` folgen die 20 PID-Fälle. `make lernen4` und `make lernen5` ergänzen je 20 C-Fälle und zwei Gegenproben zur inversen Kinematik und zur Vorwärtskinematik. `make lernen6` prüft den Regelkreis in 20 C-Fällen und zwei Fahrversuchen. Führe anschließend `make check` für alle sechs Iterationen und die festen Ausgaben aus. Halte in deiner Notiz jeweils die Eingaben, den selbst berechneten Sollwert, den Istwert und die Begründung fest.

**Vom Versuch zum eigenen Code.** Öffne nach `make doku` die [API-Übersicht](api.md) in der erzeugten Fassung unter `bin/doxygen/html/index.html`. Folge `can_decode_distance()` und `can01_command_pct()` zu den Verträgen. Übersetze dann das C17-Beispiel aus Kapitel 3 der [Entwicklerdokumentation](entwicklerdoku.md). Begründe, warum sich die Ausgabe ändert, obwohl die vier Datenbytes gleich bleiben.

Weitere Übungsideen sind die [binäre Suche](../src/c/suchen.c) mit Kennlinieninterpolation, ein Vergleich verschiedener Filterzeitkonstanten, das kinematische Einspurmodell sowie Pfadplanung und Sensorfusion.
