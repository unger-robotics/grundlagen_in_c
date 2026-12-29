# Schnittstellen für Fahrzeugtechnik und Robotik

Starte die Befehle im Projektordner. Die Tests verarbeiten vorbereitete Messwerte. Für den Einstieg genügen `make lernen` für CAN-01 und `make lernen2` für Decoder, Puffer, Filter und Odometrie.

## Abstand auswerten

1. Initialisiere Can01Sample mit `{0}`. Übergib einen CanFrame an can_decode_distance(). Ein fehlerhaftes Abstandstelegramm entwertet die alte Messung. Ein fremder Rahmen lässt sie unverändert.
2. Bestimme das Alter bei jeder Prüfung aus derselben monotonen Uhr. can01_has_current_sample() prüft Empfang, Gültigkeit und Alter. Ein nahes Hindernis kann einen aktuellen Messwert liefern.
3. Übergib den Rohwert an can01_command_pct(). Die Funktion sperrt bei höchstens 200 mm Abstand oder ab 250 ms Alter. Vergleiche `make lernen FALL=Z02` mit `make lernen FALL=T06`.

## Fünf Messwerte anzeigen

Initialisiere DistanceRing mit ring_buffer_reset(). Übergib jede neue Probe einmal an median_filter_record(). Beim Timeout leert ein Aufruf mit der gealterten Probe den Verlauf. ring_buffer_get_mm() liest ab dem ältesten Eintrag. median_filter_read_mm() liefert erst bei vollem Fenster einen Median. Prüfe das Verhalten mit `make lernen2 FALL=M07`.

## Lage der Achsmitte berechnen

| Eingang je Intervall | Aufruf | Gegenprobe |
| --- | --- | --- |
| CAN-Rahmen `0x210` | can_decode_wheels() und nur bei CAN_DECODE_OK anschließend odometry::integrate_speeds() | `make lernen2 FALL=O09` |
| Lokale Impulsdifferenzen | odometry::integrate_ticks() mit der Kalibrierung jeder Seite | `make lernen2 FALL=O10` |
| Linker und rechter Radweg in Metern | odometry::integrate() mit positiver Spurweite | `make lernen2 FALL=O05` |

Verwende pro Intervall genau einen der drei Wege. Nur ein gültiges Ergebnis enthält eine neue odometry::Pose. Der Gierwinkel zählt nach links positiv.

## Raddrehzahl regeln

1. Initialisiere WheelControl mit `{0}`. wheel_pid_amr_gains() liefert die PI-Einstellung des AMR. wheel_pid_step() verarbeitet die Abweichung eines Rads. Vergleiche `make lernen3 FALL=P01` und `make lernen3 FALL=P05` für den zusätzlichen D-Anteil.
2. Für den gesamten Antrieb übergib einmal je Encoderfenster die neuen Tickdifferenzen und Sollwerte als WheelControlInput an wheel_control_step(). Die Funktion ruft den Reglerkern für jedes aktive Rad auf. Bei `false` sind beide Ausgänge null. Prüfe den Fehler, bevor du fortsetzt.
3. wheel_control_pwm() trennt den Meldewert vor der Totzone vom Motorwert nach der Anlaufschwelle. Vergleiche `make lernen3 FALL=P15` und `make run-pid`. wheel_pid_reset() löscht die Historie eines einzelnen Kerns. Eine Sperre über `enabled = false` setzt beide Rampen und Regler zurück, die Messfilter erfassen das Ausrollen weiter.

## Vom Fahrwunsch zum Radpaar

1. diff_drive_amr_geometry() liefert den Radius und die Spurweite in Metern. Mit diff_drive_inverse() erhältst du für eine gültige DriveGeometry die reinen Winkelgeschwindigkeiten. K06 prüft ein stehendes Rad, K09 eine andere Geometrie.
2. Für PID-01 übergib einen DriveCommand mit Längsgeschwindigkeit, Gierrate und Motorlimit an diff_drive_amr_targets(). Die Funktion berechnet die Ziele für den AMR, einschließlich Stopp und Skalierung. Ohne Kürzung setze `motor_limit_pct` auf 100. Bei Nullinitialisierung ist das Limit null.
3. Übertrage beide Werte aus WheelTargets in WheelControlInput. Setze `enabled` nur bei äußerer Freigabe und gültigem Ergebnis. Auch bei einer Sperre muss wheel_control_step() aufgerufen werden, um eine alte PWM zurückzusetzen. Vergleiche `make lernen4 FALL=K19` und `make lernen4 FALL=K20`.

`make run-kinematik` zeigt Rohwerte und Ziele in rad/s. V01 und V02 verwenden odometry::integrate_speeds() zur idealisierten Gegenrechnung. Für die tatsächliche Lageschätzung werden weiterhin Messwerte benötigt.

## Rechnen und Speicher verwalten

`make run-test-bibliothek` prüft unter anderem die Fehlergrenzen von fac() und potenziere(). Für die verkettete Liste prüft `make run-test-speicher` das Einfügen mit liste_einfuegen() und die Freigabe mit liste_freigeben().
