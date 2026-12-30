// ju -- 30-Dez-26 -- drive_experiment.h
/** @file
 * @brief REG-01 · Gemeinsamer Lastversuch für Konsole und Fahrsimulator. */
#ifndef GRUNDLAGEN_DRIVE_EXPERIMENT_H
#define GRUNDLAGEN_DRIVE_EXPERIMENT_H

#include "drive_loop.h"
#include "motor_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Ende des Versuchs einschließlich Ausrollen in ms. */
#define DRIVE_EXPERIMENT_DURATION_MS 4000

/** Zustand am Fensterende. Die Motorwerte gelten für das nächste Fenster. */
typedef struct {
  int time_ms;                 ///< Zeit seit dem Start in ms.
  Can01Sample sample;          ///< Letzte simulierte Abstandsnachricht mit aktuellem Alter.
  bool with_load;              ///< Versuch mit Zusatzlast am rechten Rad gewählt.
  bool loaded;                 ///< Zusatzlast im abgeschlossenen Fenster wirksam.
  bool enabled;                ///< Aktuelle Freigabe von CAN-01.
  DriveLoop loop;              ///< Regelung beider Räder.
  MotorModel controlled;       ///< Antrieb mit PI-Reglern einschließlich der letzten Ticks.
  MotorModel open;             ///< Antrieb mit Vorsteuerung einschließlich der letzten Ticks.
  DriveVelocity open_velocity; ///< Bewegung der Vorsteuerung aus den letzten Ticks.
  int16_t open_pwm;            ///< Gemeinsame Motor-PWM der Vorsteuerung in Schritten.
  double yaw_rad;              ///< Gierwinkel aus der Gierrate der geregelten Fahrt in rad.
  double open_yaw_rad;         ///< Gierwinkel der Vorsteuerung in rad.
} DriveExperiment;

/**
 * @brief Beginnt mit zwei ruhenden Antrieben und einem 50 ms alten Telegramm.
 * @param[out] run Speicher für den neuen Versuch. Nur bei Erfolg verwenden.
 * @param[in] with_load Zusatzlast rechts zwischen 1,2 und 2,4 s zuschalten.
 * @return true bei gültigem Startzustand, false bei NULL oder Dekodierfehler.
 */
bool drive_experiment_start(DriveExperiment *run, bool with_load);

/**
 * @brief Prüft CAN-01 alle 10 ms und schließt genau ein Encoderfenster von 20 ms ab.
 * @param[in,out] run Gestarteter Versuch. Nach einem Fehler neu initialisieren.
 * @return true bei neuen Daten, false bei NULL, Versuchsende oder Rechenfehler.
 */
bool drive_experiment_step(DriveExperiment *run);

#ifdef __cplusplus
}
#endif

#endif
