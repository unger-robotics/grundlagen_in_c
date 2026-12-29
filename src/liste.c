// ju -- 29-Dez-26 -- liste.c
#include "liste.h"
#include <stdlib.h>

bool liste_einfuegen(Knoten **kopf, int wert) {
  if (kopf == NULL)
    return false;
  Knoten *neu = malloc(sizeof *neu);
  if (neu == NULL)
    return false;
  neu->wert = wert;
  neu->next = *kopf;
  *kopf = neu;
  return true;
}

void liste_freigeben(Knoten *kopf) {
  while (kopf != NULL) {
    Knoten *nachfolger = kopf->next;
    free(kopf);
    kopf = nachfolger;
  }
}
