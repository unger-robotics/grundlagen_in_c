// ju -- 17-Jun-26 -- verkettete-liste.c
/* Die Liste wächst vorne. Die Implementierung in src/liste.c nutzt auch der Speichertest. */
#include "liste.h"
#include <stdio.h>

int main(void) {
  Knoten *liste = NULL;
  for (int i = 1; i <= 5; ++i) {
    // Die Funktion erhält die Adresse des Kopfzeigers, damit sie ihn ersetzen kann.
    if (!liste_einfuegen(&liste, i)) {
      fprintf(stderr, "Kein Speicher für einen weiteren Knoten.\n");
      liste_freigeben(liste);
      return 1;
    }
  }
  printf("Liste: ");
  for (const Knoten *k = liste; k != NULL; k = k->next)
    printf("%d -> ", k->wert);
  printf("NULL\n");
  liste_freigeben(liste);
  return 0;
}
