// ju -- 17-Jun-26 -- datei-io.c
/* Datei-Ein-/Ausgabe in C: fopen / fprintf / fscanf / fclose */
#include <stdio.h>

int main(void) {
  const char *dateiname = "zahlen.txt";

  // --- Schreiben ---
  FILE *aus = fopen(dateiname, "w");
  if (aus == NULL) {
    perror("Datei zum Schreiben oeffnen");
    return 1;
  }
  for (int i = 1; i <= 5; i++) {
    if (fprintf(aus, "%d %d\n", i, i * i) < 0) {
      perror("Zahlen schreiben");
      fclose(aus);
      return 1;
    }
  }
  if (fclose(aus) != 0) {
    perror("Datei nach dem Schreiben schliessen");
    return 1;
  }
  printf("'%s' geschrieben.\n", dateiname);

  // --- Lesen ---
  FILE *ein = fopen(dateiname, "r");
  if (ein == NULL) {
    perror("Datei zum Lesen oeffnen");
    return 1;
  }
  int zahl, quadrat;
  printf("Inhalt:\n");
  int gelesen;
  while ((gelesen = fscanf(ein, "%d %d", &zahl, &quadrat)) == 2) {
    printf("  %d^2 = %d\n", zahl, quadrat);
  }
  if (gelesen != EOF || ferror(ein)) {
    fprintf(stderr, "Fehler beim Lesen der Zahlenpaare.\n");
    fclose(ein);
    return 1;
  }
  if (fclose(ein) != 0) {
    perror("Datei nach dem Lesen schliessen");
    return 1;
  }
  return 0;
}
