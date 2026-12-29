// ju -- 17-Jun-26 -- test-speicher.c
/* Das Beispiel verkettete-liste.c und dieser Test nutzen beide src/liste.c. */
#include "liste.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int tests = 0, fehler = 0;

// Einen Einzelwert gegen den Erwartungswert pruefen
static void pruefe(const char *name, long erwartet, long erhalten) {
  tests++;
  if (erwartet == erhalten) {
    printf("[OK]     %s = %ld\n", name, erhalten);
  } else {
    printf("[FEHLER] %s: erwartet %ld, erhalten %ld\n", name, erwartet, erhalten);
    fehler++;
  }
}

int main(void) {
  printf("Test Speicher (malloc/realloc/free, Liste, Puffer):\n\n");

  // 1) malloc -> fuellen -> realloc (waechst) -> alte Werte erhalten -> free
  int n = 5;
  int *feld = malloc((size_t)n * sizeof(int));
  if (feld == NULL) {
    fprintf(stderr, "malloc fehlgeschlagen\n");
    return 1;
  }
  for (int i = 0; i < n; i++)
    feld[i] = (i + 1) * (i + 1); // Quadratzahlen 1,4,9,16,25
  pruefe("feld[0] nach malloc", 1, feld[0]);
  pruefe("feld[4] nach malloc", 25, feld[4]);

  n = 8;
  int *groesser = realloc(feld, (size_t)n * sizeof(int));
  if (groesser == NULL) {
    free(feld); // alten Block bei Fehler freigeben
    fprintf(stderr, "realloc fehlgeschlagen\n");
    return 1;
  }
  feld = groesser;
  for (int i = 5; i < n; i++)
    feld[i] = (i + 1) * (i + 1);
  pruefe("feld[4] nach realloc (erhalten)", 25, feld[4]);
  pruefe("feld[7] nach realloc (neu)", 64, feld[7]);
  free(feld);

  // 2) verkettete Liste: 5 Knoten, Laenge und Summe pruefen, dann freigeben
  Knoten *liste = NULL;
  pruefe("Kopfadresse fehlt", 0, liste_einfuegen(NULL, 1));
  for (int i = 1; i <= 5; i++) {
    if (!liste_einfuegen(&liste, i)) {
      liste_freigeben(liste);
      return 1;
    }
  }
  int laenge = 0, summe = 0;
  for (const Knoten *k = liste; k != NULL; k = k->next) {
    pruefe("Reihenfolge in der Liste", 5 - laenge, k->wert);
    laenge++;
    summe += k->wert;
  }
  pruefe("Listenlaenge", 5, laenge);
  pruefe("Listensumme", 15, summe); // 1+2+3+4+5
  liste_freigeben(liste);
  liste_freigeben(NULL);

  // 3) char-Puffer sicher fuellen (strncpy + manuelles '\0'), kein Ueberlauf
  char puffer[16];
  strncpy(puffer, "Speicher", sizeof(puffer) - 1);
  puffer[sizeof(puffer) - 1] = '\0';
  pruefe("strlen(puffer)", 8, (long)strlen(puffer));
  pruefe("puffer == \"Speicher\"", 0, strcmp(puffer, "Speicher"));

  printf("\n%d von %d Tests bestanden.\n", tests - fehler, tests);
  return fehler != 0;
}
