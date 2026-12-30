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

## Vom Radpaar zur Fahrzeugbewegung

1. Bilde pro Messung ein zeitgleiches Paar WheelSpeeds. Verwende entweder can_decode_wheels() für `0x210` mit Ergebnis CAN_DECODE_OK oder diff_drive_speeds_from_ticks() mit zwei Zählerdifferenzen und einer Dauer zwischen 0,001 und 0,1 s. Das CAN-Paar ist bereits kalibriert und gefiltert.
2. diff_drive_amr_velocity() prüft je Rad den Bereich ±50 rad/s und liefert in DriveVelocity die Längsgeschwindigkeit der Achsmitte in m/s und die Gierrate in rad/s. Vorwärts und Linksdrehung sind positiv. Prüfe den Rückgabewert vor der Verwendung. Fehler und gültiger Stillstand ergeben beide ein Nullpaar.
3. diff_drive_forward() rechnet mit einer frei gewählten DriveGeometry ohne AMR-Grenze. Das Ergebnis ist unabhängig von Motorlimit und Stoppschwellen. Für eine Lage über ein Zeitintervall nutze die Odometrie.

`make run-vorwaertskinematik` zeigt beide Signalquellen. Vergleiche `make lernen5 FALL=F16` und `make lernen5 FALL=F20` für die Kalibrierung und den Messfilter. `make test-bahn` prüft die Lage aus Drehzahlen und Ticks.

## Den Regelkreis schließen

1. Initialisiere MotorModel und DriveLoop mit `{0}`. Behalte beide Zustände. In der Simulation schließt motor_model_step() ein 20-ms-Fenster mit den bisherigen Motorwerten ab. Prüfe den Rückgabewert vor dem Lesen der Ticks. Bei einem Modellfehler bleibt der letzte Zustand erhalten.
2. Fülle DriveLoopInput mit Fahrwunsch, äußerer Freigabe und den beiden neuen Tickzuwächsen. Übergib die Dauer in Sekunden. Nur bei einem vollständigen Fenster ist `has_ticks` wahr. Für das Motormodell gilt 0,020 s, für eigene Messungen sind 0,001 bis 0,1 s zulässig.
3. drive_loop_step() verbindet diff_drive_amr_targets(), wheel_control_step() und diff_drive_amr_velocity(). Nutze `wheels.left.pwm.motor_counts` und `wheels.right.pwm.motor_counts` für das nächste Fenster. Eine Sperre ergibt `true` mit PWM null bei fortlaufender Messung. Bei `false` wird der vorhandene Regelzustand gelöscht.
4. `reference` beschreibt den wirksamen Wunsch vor der Rampe. `measured` und `filtered` beschreiben die Bewegung aus ungefilterten bzw. geglätteten Drehzahlen. Die Regler führen das geglättete Radpaar zurück. Übergib zur Lagefortschreibung die Tickdifferenzen einmal pro Fenster an odometry::integrate_ticks().

`make run-regelkreis` vergleicht Regelung und Vorsteuerung. `make lernen6 FALL=L03` prüft die zeitliche Reihenfolge und `make lernen6 FALL=S02` die Querabweichung.

Für den gemeinsamen Lastversuch initialisiert drive_experiment_start() einen DriveExperiment. Wähle die Lastvariante beim Start. Rufe drive_experiment_step() bis DRIVE_EXPERIMENT_DURATION_MS einmal pro Fenster auf. Bei einem Fehler brich den Lauf ab. Für die Draufsicht integriert der C++-Export die Tickpaare aus `controlled` und `open` jeweils in eine eigene Lage. `make simulator` erzeugt beide Varianten für den Browser.

## Rechnen und Speicher verwalten

`make run-test-bibliothek` prüft unter anderem die Fehlergrenzen von fac() und potenziere(). Für die verkettete Liste prüft `make run-test-speicher` das Einfügen mit liste_einfuegen() und die Freigabe mit liste_freigeben().
