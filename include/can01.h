// ju -- 29-Dez-26 -- can01.h
/** @file
 * @brief CAN-01 · Freigabe eines simulierten Vorwärtsfahrwunsches. */
#ifndef GRUNDLAGEN_CAN01_H
#define GRUNDLAGEN_CAN01_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Zeitmodell für SENSOR_RANGE (0x110). Nur der Sendezyklus kommt aus der AMR-DBC. */
enum {
  CAN01_CYCLE_MS = 100,        ///< Nennabstand zweier Telegramme in ms.
  CAN01_JITTER_MARGIN_MS = 20, ///< Zusätzlich erlaubte Verzögerung je Intervall in ms.
  CAN01_TOLERATED_LOSSES = 1,  ///< Für die Berechnung angenommene Zahl fehlender Telegramme.
  CAN01_CHECK_PERIOD_MS = 10,  ///< Prüftakt der Demo in ms, zugleich eine Taktreserve.
  /** Wartezeit in ms bis zum nächsten erwarteten Empfang einschließlich Jitter und Ausfällen. */
  CAN01_WAIT_MS = (CAN01_TOLERATED_LOSSES + 1) * (CAN01_CYCLE_MS + CAN01_JITTER_MARGIN_MS),
  /** Erstes gesperrtes Alter in ms einschließlich eines Prüftakts Reserve. */
  CAN01_TIMEOUT_MS = CAN01_WAIT_MS + CAN01_CHECK_PERIOD_MS
};

/** Eingaben zum Prüfzeitpunkt. Der Aufrufer liefert den zuletzt empfangenen Messwert. */
typedef struct {
  bool has_sample;      ///< Seit dem Start wurde eine Nachricht empfangen.
  bool is_sample_valid; ///< Das Signal der letzten Nachricht ist gültig.
  int32_t distance_mm;  ///< Abstand in mm, gültig ab 0.
  int64_t
      sample_age_ms; ///< Alter seit Empfang in ms, negativ bei einem Zeitstempel in der Zukunft.
} Can01Sample;

/**
 * @brief Prüft Eingang und Alter unabhängig von der Freigabegrenze.
 * @param[in] sample Letzte Abstandsnachricht mit aktuellem Alter in ms und Abstand in mm.
 * @return true bei Empfang, gültigem Signal, nicht negativem Abstand und 0 <= Alter < 250 ms.
 *         Auch ein nahes Hindernis ist ein verwertbarer Messwert.
 */
bool can01_has_current_sample(Can01Sample sample);

/**
 * @brief Prüft CAN-01 bei einem Aufruf, ohne internen Zustand oder Hardwarezugriff.
 *
 * Freigabe genau bei vorhandenem, gültigem Messwert, Abstand > 200 mm und
 * 0 <= Alter < CAN01_TIMEOUT_MS. Alle Felder initialisieren. Der Aufrufer berechnet
 * das Alter bei jeder Prüfung aus derselben monotonen Uhr, auch ohne neuen Empfang.
 * Ein fehlerhaftes Abstandstelegramm sperrt sofort. Ein fremder Rahmen erneuert das Alter nicht.
 *
 * @param[in] sample Letzte Nachricht und ihr aktuelles Alter. Ohne Empfang bleiben die Werte ungenutzt.
 * @param[in] requested_pct Fahrwunsch für Vorwärtsfahrt von 0 bis einschließlich 100 %.
 * @return Angeforderter Sollwert in Prozent bei Freigabe, sonst 0. Auch ein ungültiger
 *         Fahrwunsch ergibt 0. Ein Sollwert von 0 % belegt keinen mechanischen Stillstand.
 */
int can01_command_pct(Can01Sample sample, int requested_pct);

#ifdef __cplusplus
}
#endif

#endif
