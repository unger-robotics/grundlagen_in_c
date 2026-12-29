// ju -- 29-Dez-26 -- ring_buffer.h
/** @file
 * @brief Fester Ringpuffer für Abstände in Millimetern. */
#ifndef GRUNDLAGEN_RING_BUFFER_H
#define GRUNDLAGEN_RING_BUFFER_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Fenstergröße der Medianübung. */
enum { RING_BUFFER_CAPACITY = 5 };

/** Mit {0} oder ring_buffer_reset initialisieren. Felder nur über das Modul ändern. */
typedef struct {
  int32_t values_mm[RING_BUFFER_CAPACITY]; ///< Speicherplätze, physisch in Ringreihenfolge.
  size_t oldest;                           ///< Speicherplatz des ältesten gültigen Wertes.
  size_t count; ///< Anzahl gespeicherter Werte von 0 bis RING_BUFFER_CAPACITY.
} DistanceRing;

/**
 * @brief Leert den Verlauf für eine neue Messreihe.
 * @param[out] ring Zu initialisierender Puffer. Bei NULL geschieht nichts.
 */
void ring_buffer_reset(DistanceRing *ring);

/**
 * @brief Hängt einen Abstand an und ersetzt bei vollem Puffer genau den ältesten Wert.
 * @param[in,out] ring Initialisierter Puffer.
 * @param distance_mm Abstand in mm ab 0.
 * @return true bei Erfolg. Bei negativem Wert, NULL oder ungültigem Indexzustand bleibt
 *         der Puffer unverändert und die Funktion liefert false.
 */
bool ring_buffer_push_mm(DistanceRing *ring, int32_t distance_mm);

/**
 * @brief Liest einen Wert in zeitlicher Reihenfolge.
 * @param ring Initialisierter Puffer.
 * @param index Position ab 0 für den ältesten Wert, kleiner als count.
 * @param[out] distance_mm Gelesener Abstand in mm. Bei Fehler unverändert.
 * @return false bei NULL, ungültigem Indexzustand oder fehlendem Eintrag, sonst true.
 */
bool ring_buffer_get_mm(const DistanceRing *ring, size_t index, int32_t *distance_mm);

#ifdef __cplusplus
}
#endif

#endif
