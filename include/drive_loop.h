// ju -- 30-Dez-26 -- drive_loop.h
/** @file
 * @brief REG-01 · Geschlossener Regelkreis des AMR mit Rückführung an beiden Rädern. */
#ifndef GRUNDLAGEN_DRIVE_LOOP_H
#define GRUNDLAGEN_DRIVE_LOOP_H

#include "diff_drive.h"
#include "wheel_control.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Fahrwunsch für das nächste und Encodermessung aus dem vergangenen Intervall. */
typedef struct {
  DriveCommand command; ///< Längsgeschwindigkeit in m/s, Gierrate in rad/s und Motorlimit in %.
  bool enabled;         ///< Äußere Freigabe. Bei false sofort beide Radziele und PWM null.
  bool has_ticks;       ///< Genau ein vollständiges Fenster je Rad, auch bei null Ticks.
  int32_t left_ticks;   ///< Zuwachs links in Ticks, vorwärts positiv.
  int32_t right_ticks;  ///< Zuwachs rechts in Ticks, vorwärts positiv.
  float elapsed_s;      ///< Gemeinsame Dauer in s, 0,001 bis 0,1 einschließlich.
} DriveLoopInput;

/** Mit {0} beginnen. Positive Längsrichtung nach vorn, positive Drehung nach links. */
typedef struct {
  WheelControl wheels;     ///< Beide Regler und ihre Motor-PWM für das nächste Fenster.
  WheelTargets targets;    ///< Freigegebene Radziele vor den Rampen in rad/s.
  DriveVelocity reference; ///< Wirksamer Wunsch nach Stopp und Motorlimit, in m/s und rad/s.
  DriveVelocity measured;  ///< Bewegung aus ungefilterten Encoderdaten, in m/s und rad/s.
  DriveVelocity filtered;  ///< Bewegung aus den geglätteten Rückführwerten, in m/s und rad/s.
} DriveLoop;

/**
 * @brief Verarbeitet ein Encoderfenster mit den PI-Parametern des AMR.
 * @param[in,out] loop Initialisierter Zustand. Für jeden Schritt aufbewahren. Bei Stopp
 *                     werden Rampen, Regler und PWM gelöscht. Die Messung läuft weiter.
 * @param[in] input Auch bei Sperre einen gültigen Fahrwunsch und vollständige Ticks übergeben.
 *                  Radziele nach Skalierung und rohe Drehzahlen jeweils höchstens ±50 rad/s.
 * @return true bei gültigem Schritt einschließlich Stopp und äußerer Sperre. Bei NULL,
 *         ungültigem Wunsch, fehlendem Fenster oder Rechenfehler false. Dabei wird der
 *         gesamte vorhandene Zustand genullt. Die Freigabe verantwortet der Aufrufer.
 */
bool drive_loop_step(DriveLoop *loop, DriveLoopInput input);

#ifdef __cplusplus
}
#endif

#endif
