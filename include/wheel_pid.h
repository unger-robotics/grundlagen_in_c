// ju -- 29-Dez-26 -- wheel_pid.h
/** @file
 * @brief PID-01 · Zeitdiskreter Regler für eine gerichtete Raddrehzahl. */
#ifndef GRUNDLAGEN_WHEEL_PID_H
#define GRUNDLAGEN_WHEEL_PID_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Untere Grenze des Messfensters in Sekunden. */
#define WHEEL_PID_MIN_STEP_S 0.001F
/** Obere Grenze des Messfensters in Sekunden. */
#define WHEEL_PID_MAX_STEP_S 0.1F

/** Parameter für eine dimensionslose Stellgröße. Alle Verstärkungen endlich und ab null. */
typedef struct {
  float kp_s_per_rad;  ///< Proportionalverstärkung in s/rad.
  float ki_per_rad;    ///< Integralverstärkung in 1/rad.
  float kd_s2_per_rad; ///< Differenzialverstärkung in s²/rad.
} WheelPidGains;

/** Ein Zustand pro Rad, zu Beginn mit {0} oder wheel_pid_reset() initialisieren. */
typedef struct {
  float error_radps;          ///< Letzte Abweichung Soll minus Ist in rad/s.
  float filtered_rate_radps2; ///< Tiefpassgefilterte Änderung der Abweichung in rad/s².
  float proportional;         ///< P-Beitrag vor der Ausgangsbegrenzung.
  float integral;             ///< Bereits gewichteter I-Beitrag in [−1, +1].
  float derivative;           ///< D-Beitrag nach der Filterung.
  float control_ratio;        ///< Normierter Ausgang in [−1, +1], vorwärts positiv.
} WheelPid;

/** @brief Liefert die Einstellung des AMR-Fahrknotens aus config_drive.h.
 * @return Kp = 0,4 s/rad, Ki = 0,1/rad und Kd = 0 s²/rad, also PI-Betrieb.
 */
WheelPidGains wheel_pid_amr_gains(void);

/** @brief Prüft die Reglerparameter auch vor einem Schritt mit gesperrtem Antrieb.
 * @param[in] gains Verstärkungen für P, I und D.
 * @return true, wenn alle drei Werte endlich und nicht negativ sind.
 */
bool wheel_pid_valid_gains(WheelPidGains gains);

/** @brief Löscht alle Beiträge und die Historie des D-Filters.
 * @param[out] pid Regler für den Neustart. Bei NULL ohne Wirkung.
 */
void wheel_pid_reset(WheelPid *pid);

/**
 * @brief Verarbeitet eine neue Messung für ein einzelnes Rad.
 * @param[in,out] pid Initialisierter Regler. Nach Erfolg enthält er auch die Einzelbeiträge.
 * @param[in] gains Endliche, nicht negative Verstärkungen. Vor Wechsel den Regler zurücksetzen.
 * @param[in] setpoint_radps Endlicher Sollwert nach der Rampe in rad/s, vorwärts positiv.
 * @param[in] measured_radps Endliche gemessene Drehzahl in rad/s mit gleichem Vorzeichenbezug.
 * @param[in] elapsed_s Tatsächliche Dauer des Messfensters in s, 0,001 bis 0,1 einschließlich.
 * @return true bei gültigem Schritt. Bei NULL, ungültigen Werten oder nicht endlichen
 *         Zwischenergebnissen false und vollständiger Reset, sofern pid vorhanden ist.
 *         Die erste Ableitung verwendet die vorherige Abweichung null wie im Fahrknoten.
 */
bool wheel_pid_step(WheelPid *pid, WheelPidGains gains, float setpoint_radps, float measured_radps,
                    float elapsed_s);

#ifdef __cplusplus
}
#endif

#endif
