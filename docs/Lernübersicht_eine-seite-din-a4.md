---
titel: "Lernübersicht · Sechs Übungen am AMR"
untertitel: "Vom CAN-Signal zum geschlossenen Regelkreis des Differentialantriebs"
tags: [C17, C++17, CAN, Robotik]
---

# Lernübersicht · Sechs Übungen am AMR

**KI:** OpenAI Codex (GPT-6) · **Version:** 2026-12-30

Decke die rechte Spalte ab. Sage das Ergebnis voraus und prüfe es im [Projekt](https://github.com/unger-robotics/grundlagen_in_c).

| Einzeltest | Welches Ergebnis erwartest du? |
| -------------------------- | --------------------------------------------------------- |
| `make lernen FALL=T06` | **CAN.** Bei 250 ms sperrt CAN-01 trotz 500 mm Abstand. |
| `make lernen2 FALL=O10` | **Odometrie.** 7486 Ticks links und 7472 rechts entsprechen je zehn Radumdrehungen. |
| `make lernen3 FALL=P11` | **Radregler.** PWM nach 20 ms bei 0, nach 40 ms bei 35. |
| `make lernen4 FALL=K06` | **Inverse Kinematik.** Bei 0,089 m/s und +1 rad/s steht das linke Rad. |
| `make lernen5 FALL=F16` | **Vorwärtskinematik.** Zehn Ticks je Rad in 20 ms ergeben einen kleinen Linksbogen. |
| `make lernen6 FALL=S02` | **Regelkreis.** Bei Last rechts beträgt die Querabweichung nach vier Sekunden mit Regelung 13,6 mm statt 58,4 mm. |

## Wie wirkt die Messung auf den nächsten Schritt?

![Der grüne Pfeil führt die gefilterten Drehzahlen zu den beiden Reglern zurück.](../images/regelkreis-signalfluss.svg)

**Selbsttest.** Springe im [Fahrsimulator](https://www.messlabor.cloud/amr-fahrsimulator.html) auf 3,2 s. Bei `make run-regelkreis` zeigt `PWM L/R` dann `0/0`. Warum ist `v EMA` noch positiv?

**Auflösung.** Der AMR rollt aus. Der Messfilter berücksichtigt noch frühere Drehzahlen.

Jan Unger · Text und Grafiken [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) · Code MIT
