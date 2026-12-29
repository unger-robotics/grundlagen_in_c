// ju -- 29-Dez-26 -- median_filter.h
/** @file
 * @brief Median der letzten fünf Abstände für die Messwertanzeige. */
#ifndef GRUNDLAGEN_MEDIAN_FILTER_H
#define GRUNDLAGEN_MEDIAN_FILTER_H

#include "can01.h"
#include "ring_buffer.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Nimmt eine neue Messung einmalig in den Verlauf auf.
 * @param[in,out] ring Initialisierter Puffer der Messreihe.
 * @param[in] sample Dekodierter Abstand in mm mit aktuellem Alter in ms.
 * @return true bei Aufnahme. Fehlender Empfang, ungültiges Signal, negativer Abstand oder
 *         Alter außerhalb [0, CAN01_TIMEOUT_MS) leeren den Verlauf und liefern false.
 *         NULL liefert false. Zwischen zwei Telegrammen keine Kopien der letzten Probe einfügen.
 *         Bei Timeout den letzten Wert mit aktualisiertem Alter übergeben, um den Verlauf zu leeren.
 */
bool median_filter_record(DistanceRing *ring, Can01Sample sample);

/**
 * @brief Bestimmt den mittleren Rang der fünf letzten Werte ohne Änderung des Zeitverlaufs.
 * @param ring Initialisierter Verlauf mit Abständen in mm.
 * @param[out] median_mm Gefilterter Abstand in mm. Bei Fehler bleibt der Ausgabewert unverändert.
 * @return true bei vollständigem Fenster. Bei Anlauf, ungültigen Indizes oder NULL folgt false.
 */
bool median_filter_read_mm(const DistanceRing *ring, int32_t *median_mm);

#ifdef __cplusplus
}
#endif

#endif
