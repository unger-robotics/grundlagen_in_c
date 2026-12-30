---
titel: "Lernübersicht · Sechs Übungen am AMR"
untertitel: "Vom CAN-Signal zum geschlossenen Regelkreis des Differentialantriebs"
tags: [C17, C++17, CAN, Robotik]
---

# Lernübersicht · Sechs Übungen am AMR

**KI:** OpenAI Codex (GPT-6) · **Version:** 2026-12-30

**Erst vorhersagen, dann testen.** Decke die rechte Spalte ab. Starte den Einzeltest im Projektordner und begründe das Ergebnis. Ohne `FALL` prüfst du die ganze Übung.

| Einzeltest | Welches Ergebnis erwartest du? |
| -------------------------- | --------------------------------------------------------- |
| `make lernen FALL=T06` | **CAN.** Bei 250 ms sperrt CAN-01 trotz 500 mm Abstand. |
| `make lernen2 FALL=O10` | **Odometrie.** 7486 Ticks links und 7472 rechts ergeben je zehn Umdrehungen. |
| `make lernen3 FALL=P11` | **Radregler.** Nach 20 ms beträgt die Motor-PWM noch 0, nach 40 ms schon 35. |
| `make lernen4 FALL=K06` | **Inverse Kinematik.** Bei 0,089 m/s und +1 rad/s steht das linke Rad. |
| `make lernen5 FALL=F16` | **Vorwärtskinematik.** Zehn Ticks je Rad in 20 ms ergeben einen kleinen Linksbogen. |
| `make lernen6 FALL=S02` | **Regelkreis.** Bei Last rechts beträgt die Querabweichung nach vier Sekunden mit Regelung 13,6 mm statt 58,4 mm. |

## Wie wirkt die Messung auf den nächsten Schritt?

![Der grüne Pfeil führt die gefilterten Drehzahlen zu den beiden Reglern zurück.](../images/regelkreis-signalfluss.svg)

**Selbsttest mit `make run-regelkreis`.** Bei 3200 ms zeigt `PWM L/R` den Wert `0/0`. Warum ist `v EMA` noch positiv?

**Auflösung.** CAN-01 sperrt den Antrieb. Das Modell rollt aus und der Messfilter enthält noch frühere Drehzahlen. Vergleiche die Zeilen bei 3200 ms und 4000 ms.
