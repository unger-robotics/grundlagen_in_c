---
titel: "Benutzerinfo · Der erste Fahrversuch"
untertitel: "Vom einzelnen CAN-Test zur simulierten Fahrt mit und ohne Last"
tags: [C17, C++17, CAN, Robotik]
---

# Benutzerinfo · Der erste Fahrversuch

**KI:** OpenAI Codex (GPT-6) · **Version:** 2026-12-30

**Start auf dem Mac.** Du brauchst die Xcode Command Line Tools mit GNU Make, C17 und C++17. Tippe im Terminal `cd` und ein Leerzeichen, ziehe den Projektordner hinein und drücke die Eingabetaste. Mit `ls` solltest du `Makefile` sehen. Die Übungen laufen lokal ohne CAN-Adapter oder Roboter.

## 1 Wann sperrt der Antrieb?

```sh
make lernen FALL=Z02
make lernen FALL=T06
```

Bei 500 mm Abstand beträgt der Fahrwunsch 50 %. In Z02 ist der Messwert 249 ms alt. Unter `Ist/%` steht 50. In T06 ist er 250 ms alt und du liest 0. **Beide Tests melden OK.** Der zweite Test prüft, ob die Sperre rechtzeitig greift.

## 2 Was ändert die Last am rechten Rad?

```sh
make run-regelkreis
./bin/drive_loop_demo --no-load
make lernen6 FALL=S02
```

Der erste Befehl baut und startet die Simulation. Der zweite wiederholt die Fahrt ohne Zusatzlast. Vergleiche bei `t/ms` die Zeile 2400.

| Versuch | Gier PI | Gier offen |
| --- | ---: | ---: |
| Last rechts | −0,0799 rad | −0,3015 rad |
| Ohne Zusatzlast | +0,0008 rad | +0,0009 rad |

**So liest du die Tabelle.** Ein negativer Winkel bedeutet eine Drehung nach rechts. Unter `Gier PI` gleichen zwei Radregler die Last teilweise aus. Unter `Gier offen` bleibt die Rückmeldung der Räder ungenutzt. S02 prüft zusätzlich die seitliche Abweichung.

**Stopp.** Bei 3200 ms fällt die Motoransteuerung `PWM L/R` auf `0/0`. Die gefilterte Geschwindigkeit `v EMA` sinkt erst allmählich.

**Weiterlernen.** In Kapitel 9 der Anwenderdokumentation wertest du die Fahrt als CSV aus. Öffne `kanban_board.html` im Browser, um Vorhersage und Ergebnis festzuhalten. Dein Fortschritt bleibt im verwendeten Browserprofil.
