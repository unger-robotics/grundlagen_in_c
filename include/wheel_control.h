// ju -- 30-Dez-26 -- wheel_control.h
/** @file
 * @brief PID-01 · Lokales Modell beider AMR-Radregler vom Encoder bis zur PWM. */
#ifndef GRUNDLAGEN_WHEEL_CONTROL_H
#define GRUNDLAGEN_WHEEL_CONTROL_H

#include "wheel_pid.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Nennperiode des Encoderfensters und der Regelung in ms. */
#define WHEEL_CONTROL_PERIOD_MS 20

/** Eine neue Beobachtung. Positive Werte bedeuten auf beiden Seiten Vorwärtsfahrt. */
typedef struct {
  bool enabled;             ///< Äußere Freigabe. Bei false sofort beide Ausgänge null.
  bool has_ticks;           ///< Beide Zählerdifferenzen liegen für dasselbe Intervall vor.
  float left_target_radps;  ///< Linker Radwunsch vor der Rampe in rad/s.
  float right_target_radps; ///< Rechter Radwunsch vor der Rampe in rad/s.
  int32_t left_ticks;       ///< Zuwachs links in Ticks seit der vorigen Ablesung.
  int32_t right_ticks;      ///< Zuwachs rechts im selben Fenster in Ticks.
  float elapsed_s;          ///< Gemessene Fensterdauer in s, 0,001 bis 0,1 einschließlich.
} WheelControlInput;

/** Meldung und modellierte Endstufe eines Rads, jeweils vorzeichenbehaftet. */
typedef struct {
  int16_t report_counts; ///< Wert für 0x220 in Schritten von −255 bis +255 vor Totzone.
  int16_t motor_counts;  ///< PWM nach Totzone, null oder Betrag 35 bis 255 Schritte.
} WheelPwm;

/** Rückführung und Ausgabe eines Rads. */
typedef struct {
  float setpoint_radps; ///< Rampensollwert in rad/s.
  float measured_radps; ///< Geglättete Encoderdrehzahl in rad/s.
  WheelPid pid;         ///< Eigene Fehlerhistorie, Beiträge und normierter Ausgang.
  WheelPwm pwm;         ///< Werte für den letzten Aufruf, ohne Hardwarezugriff.
  float raw_radps;      ///< Ungefilterter Encoderwert des aktuellen Fensters in rad/s.
} WheelLoop;

/** Beide Seiten mit {0} initialisieren und nur über wheel_control_step() fortschreiben. */
typedef struct {
  WheelLoop left;  ///< Linkes Antriebsrad.
  WheelLoop right; ///< Rechtes Antriebsrad.
} WheelControl;

/**
 * @brief Bildet die PWM-Kennlinie des Cytron MDD3A im AMR-Modell nach.
 * @param[in] control_ratio Normierte Stellgröße, vorwärts positiv, auf ±1 begrenzt.
 * @return Meldewert und Motorwert. Betrag unter 0,08 ergibt Motorwert null.
 *         Eine nicht endliche Eingabe ergibt zwei Nullen.
 */
WheelPwm wheel_control_pwm(float control_ratio);

/**
 * @brief Verarbeitet die beiden lokalen Tickzuwächse je Regelintervall einmal.
 * @param[in,out] drive Initialisierte Regelkreise. Eine Sperre oder zwei Zielwerte null
 *                      löschen beide Rampen und PID-Zustände. Die Messfilter laufen weiter.
 * @param[in] gains Gleiche feste Parameter für beide unabhängigen Regler.
 * @param[in] input Paar aus Sollwerten und Zuwächsen. Die Übung akzeptiert je Rad
 *                  Wünsche und rohe Messwerte von −50 bis +50 rad/s.
 * @return true bei gültigem Schritt einschließlich beabsichtigtem Stopp.
 *         Bei NULL, fehlenden Ticks, Zeit-, Parameter- oder Wertefehlern false.
 *         Bei Fehler werden beide Seiten einschließlich Filter und PWM genullt,
 *         sofern drive vorhanden ist. Die Freigabe verantwortet der Aufrufer.
 */
bool wheel_control_step(WheelControl *drive, WheelPidGains gains, WheelControlInput input);

#ifdef __cplusplus
}
#endif

#endif
