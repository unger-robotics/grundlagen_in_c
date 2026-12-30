// ju -- 30-Dez-26 -- diff_drive.h
/** @file
 * @brief KIN-01 und KIN-02 · Inverse Kinematik und Vorwärtskinematik des Differentialantriebs. */
#ifndef GRUNDLAGEN_DIFF_DRIVE_H
#define GRUNDLAGEN_DIFF_DRIVE_H

#include "can_decode.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Offene Stoppschwelle des Fahrknotens für den Geschwindigkeitsbetrag in m/s. */
#define DIFF_DRIVE_STOP_MPS 0.01F
/** Offene Stoppschwelle für den Betrag der Gierrate in rad/s. */
#define DIFF_DRIVE_STOP_RADPS 0.01F

/** Geometrie für zwei gleich große, schlupffrei rollende Räder. */
typedef struct {
  float wheel_radius_m; ///< Wirksamer Radradius in m, endlich und positiv.
  float track_width_m;  ///< Abstand zwischen den Radmitten in m, endlich und positiv.
} DriveGeometry;

/** Fahrzeugfestes System mit x nach vorn, y nach links und z nach oben. */
typedef struct {
  float velocity_x_mps;  ///< Geschwindigkeit der Achsmitte in m/s, vorwärts positiv.
  float yaw_rate_radps;  ///< Gierrate um z in rad/s, gegen den Uhrzeigersinn positiv.
  float motor_limit_pct; ///< Gemeinsamer Faktor in Prozent, 100 bedeutet ungekürzt.
} DriveCommand;

/** Radwünsche vor der Rampe von PID-01. Vorwärts ist für beide Seiten positiv. */
typedef struct {
  float left_target_radps;  ///< Linke Winkelgeschwindigkeit in rad/s.
  float right_target_radps; ///< Rechte Winkelgeschwindigkeit in rad/s.
} WheelTargets;

/** Bewegung der Achsmitte im Fahrzeugkoordinatensystem bei schlupffreiem Rollen. */
typedef struct {
  float velocity_x_mps; ///< Längsgeschwindigkeit in m/s entlang x, vorwärts positiv.
  float yaw_rate_radps; ///< Gierrate in rad/s um z, von oben gesehen links positiv.
} DriveVelocity;

/**
 * @brief Liest die gemeinsame Geometrie von Kinematik und Odometrie.
 * @return AMR mit 32,835 mm Radius und 178 mm Spurweite aus drive_calibration.h.
 */
DriveGeometry diff_drive_amr_geometry(void);

/**
 * @brief Berechnet die reine inverse Kinematik ohne Stoppschwelle oder Motorlimit.
 * @param[in] geometry Endlicher, positiver Radius und endliche, positive Spurweite in m.
 * @param[in] velocity_x_mps Endliche Längsgeschwindigkeit der Achsmitte in m/s, vorwärts positiv.
 * @param[in] yaw_rate_radps Endliche Gierrate in rad/s um die Hochachse, links positiv.
 * @param[out] targets Beide Raddrehzahlen in rad/s. Bei Fehler zwei Nullen, sofern vorhanden.
 * @return true bei gültigem Paar, false bei NULL, ungültigen Eingaben oder Bereichsüberlauf.
 */
bool diff_drive_inverse(DriveGeometry geometry, float velocity_x_mps, float yaw_rate_radps,
                        WheelTargets *targets);

/**
 * @brief Ermittelt die Radziele für PID-01 mit der kalibrierten AMR-Geometrie.
 * @param[in] command Endliche Eingaben. Sind die Beträge kleiner als 0,01 m/s UND
 *                    0,01 rad/s, gilt Stopp. Das Motorlimit wird auf 0 bis 100 % begrenzt.
 * @param[out] targets Beide skalierten Radziele in rad/s, bei Stopp oder Fehler beide null.
 * @return true auch bei gewolltem Stopp. Bei NULL, nicht endlichen Werten, Rechenfehler
 *         oder einem skalierten Ziel außerhalb von ±50 rad/s false. Die äußere Freigabe
 *         und die Messwerte für wheel_control_step() verantwortet der Aufrufer.
 */
bool diff_drive_amr_targets(DriveCommand command, WheelTargets *targets);

/**
 * @brief Berechnet aus gleichzeitigen Radgeschwindigkeiten die momentane Fahrzeugbewegung.
 * @param[in] geometry Endlicher positiver Radius und endliche positive Spurweite in m.
 * @param[in] speeds Endliche Raddrehzahlen in rad/s, vorwärts positiv, ohne AMR-Bereichsgrenze.
 * @param[out] velocity Bewegung der Achsmitte in m/s und rad/s, bei Fehler beide Werte null,
 *                      sofern der Zeiger vorhanden ist.
 * @return true auch bei Stillstand. Bei NULL, ungültigen Werten oder Überlauf false.
 *         Die Berechnung verwendet weder eine Stoppschwelle noch eine Zeitintegration.
 */
bool diff_drive_forward(DriveGeometry geometry, WheelSpeeds speeds, DriveVelocity *velocity);

/**
 * @brief Wendet die kalibrierte AMR-Geometrie und die Bereichsprüfung der Übung an.
 * @param[in] speeds Messpaar in rad/s, je Rad −50 bis +50 einschließlich. Lokale Rohwerte
 *                   oder das bereits gefilterte CAN-Paar nach erfolgreicher Dekodierung.
 * @param[out] velocity Längsgeschwindigkeit und Gierrate, bei Fehler beide null, sofern vorhanden.
 * @return true bei gültigem Paar, false bei NULL, Bereichs- oder Rechenfehler.
 */
bool diff_drive_amr_velocity(WheelSpeeds speeds, DriveVelocity *velocity);

/**
 * @brief Rechnet ein gemeinsames lokales Encoderfenster in ungefilterte Drehzahlen um.
 * @param[in] left_ticks Gerichteter Zuwachs links in Ticks, vorwärts positiv.
 * @param[in] right_ticks Gerichteter Zuwachs rechts im selben Fenster in Ticks.
 * @param[in] elapsed_s Tatsächliche Dauer in s von 0,001 bis 0,1 einschließlich, typisch 0,020.
 * @param[out] speeds Beide Rohwerte in rad/s, bei Fehler beide null, sofern vorhanden.
 * @return false bei NULL, ungültiger Dauer oder einem Betrag über 50 rad/s, sonst true.
 *         Nur vollständige Zählerdifferenzen verwenden. Null Ticks sind ein gültiger Messwert.
 */
bool diff_drive_speeds_from_ticks(int32_t left_ticks, int32_t right_ticks, float elapsed_s,
                                  WheelSpeeds *speeds);

#ifdef __cplusplus
}
#endif

#endif
