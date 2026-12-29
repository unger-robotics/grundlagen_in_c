// ju -- 6-Jan-19 -- zeiger.c
/* & liefert die Adresse, * liest oder ändert das Objekt an dieser Adresse.
   Bei der Ausgabe mit %p erwartet printf einen Zeiger vom Typ void *. */
#include <stdio.h>

int main(void) {
  int wert = 14;
  int *zeiger = &wert;
  printf("Wert: %d, Adresse: %p, über Zeiger gelesen: %d\n", wert, (void *)zeiger, *zeiger);
  *zeiger = 20;
  printf("Nach dem Schreiben über *zeiger: %d\n", wert);

  // Nur im selben Array dürfen wir vom mittleren Element in beide Richtungen gehen.
  int messwerte[] = {7, 10, 15};
  const int *mitte = &messwerte[1];
  for (int versatz = -1; versatz <= 1; ++versatz) {
    const int *element = mitte + versatz;
    printf("Versatz %+d, Adresse %p, Inhalt %d\n", versatz, (void *)element, *element);
  }
  // Ein Schritt im Array führt zum Nachbarn. +1 am gelesenen Wert erhöht die Zahl.
  printf("*(mitte + 1) = %d, *mitte + 1 = %d\n", *(mitte + 1), *mitte + 1);
  return 0;
}
