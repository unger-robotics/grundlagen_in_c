// ju -- 30-Dez-26 -- can_decode.h
/** @file
 * @brief AMR-Datenrahmen für den Frontabstand und die Raddrehzahlen. */
#ifndef GRUNDLAGEN_CAN_DECODE_H
#define GRUNDLAGEN_CAN_DECODE_H

#include "can01.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Klassische Standardrahmen laut AMR-Signaldatenbank amr_vehicle.dbc. */
enum {
  CAN_DISTANCE_ID = 0x110, ///< SENSOR_RANGE, 4 Bytes, Zyklus 100 ms.
  CAN_WHEEL_ID = 0x210     ///< DRIVE_WHEEL_SPEED, 8 Bytes, Zyklus 80 ms.
};

/** Größter Betrag einer Raddrehzahl im AMR-Signalkatalog in rad/s. */
#define CAN_WHEEL_LIMIT_RADPS 50.0F

/** Bereits empfangener Rahmen mit der tatsächlich vorliegenden Anzahl Nutzbytes. */
typedef struct {
  uint32_t id;      ///< Numerische Kennung ohne eingebettete Flags.
  size_t length;    ///< Anzahl Nutzbytes. Daten außerhalb der Nutzlänge sind bedeutungslos.
  uint8_t data[8];  ///< Nutzdaten des klassischen CAN-Rahmens.
  bool is_extended; ///< Erweiterte Kennung.
  bool is_remote;   ///< Anforderung ohne Messdaten.
  bool is_error;    ///< Fehlermeldung statt Datenrahmen.
} CanFrame;

/** Synchrones Messpaar. Auf 0x210 bereits geglättet, aus lokalen Ticks zunächst ungefiltert. */
typedef struct {
  float left_radps;  ///< Linkes Rad in rad/s, vorwärts positiv.
  float right_radps; ///< Rechtes Rad in rad/s, vorwärts positiv.
} WheelSpeeds;

/** Ergebnis der Dekodierung vor der fachlichen Prüfung von Alter und Abstand. */
typedef enum {
  CAN_DECODE_OK,             ///< Passender Rahmen mit gültigen Nutzdaten.
  CAN_DECODE_IGNORED,        ///< Andere Kennung oder anderer Rahmentyp.
  CAN_DECODE_BAD_LENGTH,     ///< Passende Kennung, falsche Nutzlänge.
  CAN_DECODE_INVALID_SIGNAL, ///< Wert außerhalb des Messbereichs, NaN oder unendlich.
  CAN_DECODE_NULL            ///< Mindestens ein erforderlicher Zeiger fehlt.
} CanDecodeStatus;

/**
 * @brief Rechnet den Frontabstand des HC-SR04 auf den nächsten ganzen Millimeter um.
 * @param[in] frame Standardrahmen 0x110, vier Bytes, IEEE 754 binary32 Little Endian in m.
 * @param[in] sample_age_ms Alter beim Aufruf in ms, separat ermittelt. CAN-01 prüft die Zeit.
 * @param[in,out] sample Letzter Messwert, beim Start mit Nullen initialisieren.
 * @return CAN_DECODE_OK für endliche 0,02 bis 4,00 m einschließlich beider Grenzen.
 *         Eine falsche Länge oder ein ungültiges Signal (auch 4,01 m bei fehlendem Echo)
 *         entwertet den alten Abstand. Bei CAN_DECODE_IGNORED oder CAN_DECODE_NULL bleibt er erhalten.
 */
CanDecodeStatus can_decode_distance(const CanFrame *frame, int64_t sample_age_ms,
                                    Can01Sample *sample);

/**
 * @brief Dekodiert das Drehzahlpaar des Fahrknotens für ein gemeinsames Zeitintervall.
 * @param[in] frame Standardrahmen 0x210, acht Bytes, zweimal IEEE 754 binary32 Little Endian.
 * @param[out] speeds Links vor rechts, jeweils −50 bis +50 rad/s. Bei Fehler beide null,
 *                    sofern der Ausgabezeiger vorhanden ist.
 * @return CAN_DECODE_OK nur für zwei gültige Werte. Nur dann das Paar verwenden.
 *         Nur für die Lageintegration ist zusätzlich die Zeit zwischen den Proben nötig.
 */
CanDecodeStatus can_decode_wheels(const CanFrame *frame, WheelSpeeds *speeds);

#ifdef __cplusplus
}
#endif

#endif
