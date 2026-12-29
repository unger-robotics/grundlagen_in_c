// ju -- 29-Dez-26 -- liste.h
/** @file
 * @brief Schnittstelle der einfach verketteten Liste für Beispiel und Speichertest. */
#ifndef GRUNDLAGEN_LISTE_H
#define GRUNDLAGEN_LISTE_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Ein Listenelement mit seinem Nachfolger. */
typedef struct Knoten {
  int wert;            ///< Gespeicherte Zahl.
  struct Knoten *next; ///< Nächstes Element oder NULL am Ende.
} Knoten;

/**
 * @brief Stellt der Liste einen neuen Knoten voran.
 * @param[in,out] kopf Adresse des Listenkopfs. *kopf ist für eine leere Liste NULL.
 * @param wert Wert des neuen Knotens.
 * @return true bei Erfolg. Bei fehlender Kopfadresse oder Speichermangel bleibt die Liste unverändert.
 */
bool liste_einfuegen(Knoten **kopf, int wert);

/**
 * @brief Gibt alle Knoten frei. Der Aufrufer darf sie danach nicht mehr verwenden.
 * @param kopf Erstes Element oder NULL bei leerer Liste.
 */
void liste_freigeben(Knoten *kopf);

#ifdef __cplusplus
}
#endif

#endif
