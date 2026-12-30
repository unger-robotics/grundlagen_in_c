// ju -- 30-Dez-26 -- motor_model.h
/** @file
 * @brief PID-01 und REG-01 · Simulierte Antriebe mit Trägheit und Encoderquantisierung. */
#ifndef GRUNDLAGEN_MOTOR_MODEL_H
#define GRUNDLAGEN_MOTOR_MODEL_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Ein Modellrad. Vorwärts positiv, Bruchteile über Fenstergrenzen hinweg behalten. */
typedef struct {
  double speed_radps;    ///< Modellierte Drehzahl in rad/s, Betrag höchstens 10.
  double residual_ticks; ///< Rundungsrest in Ticks, Betrag höchstens 0,5.
  int32_t ticks;         ///< Gerichteter Zuwachs im zuletzt abgeschlossenen Fenster.
} MotorWheel;

/** Beide Räder mit {0} initialisieren. Der Modellzustand ist vom Regler getrennt. */
typedef struct {
  MotorWheel left;  ///< Linkes Modellrad mit 748,6 Ticks je Umdrehung.
  MotorWheel right; ///< Rechtes Modellrad mit 747,2 Ticks je Umdrehung.
} MotorModel;

/**
 * @brief Simuliert ein Fenster von 20 ms mit der zuvor angelegten Motor-PWM.
 * @param[in,out] model Zustand beider Räder. Zeitkonstante 0,2 s und 10 rad/s bei voller
 *                      PWM sind Übungswerte. Auch bei PWM null rollen die Räder aus.
 * @param[in] left_pwm Vorige linke Motor-PWM nach Totzone, −255 bis +255 Schritte.
 * @param[in] right_pwm Vorige rechte Motor-PWM nach Totzone, −255 bis +255 Schritte.
 * @param[in] load_right Senkt die rechte Drehzahl bei voller PWM auf 6 rad/s.
 * @return true bei gültigem Schritt. Bei NULL, ungültigem Zustand oder ungültiger PWM
 *         false, der vorhandene Zustand bleibt unverändert. Dann keine Ticks übernehmen.
 */
bool motor_model_step(MotorModel *model, int16_t left_pwm, int16_t right_pwm, bool load_right);

#ifdef __cplusplus
}
#endif

#endif
