// ju -- 17-Jun-26 -- test-bibliothek.c
#include "funktionen.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>

static int tests = 0, fehler = 0;

// errno sofort nach der Rechnung sichern, bevor eine Ausgabe den Status ändern kann.
static void pruefe(const char *name, long erwartet, long erhalten, int status_erwartet) {
  const int status = errno;
  ++tests;
  if (erwartet == erhalten && status == status_erwartet) {
    printf("[OK]     %s = %ld (errno %d)\n", name, erhalten, status);
  } else {
    printf("[FEHLER] %s: erwartet %ld (errno %d), erhalten %ld (errno %d)\n", name, erwartet,
           status_erwartet, erhalten, status);
    ++fehler;
  }
}

// Der Ausdruck wird genau einmal ausgewertet. #aufruf liefert den Text für das Protokoll.
#define PRUEFE(aufruf, soll, status)                                                               \
  do {                                                                                             \
    errno = 0;                                                                                     \
    pruefe(#aufruf, soll, (long)(aufruf), status);                                                 \
  } while (0)

int main(void) {
  PRUEFE(fac(0), 1, 0);
  PRUEFE(fac(1), 1, 0);
  PRUEFE(fac(5), 120, 0);
  PRUEFE(fac(-3), 1, EDOM);
  PRUEFE(fac(INT_MAX), 0, ERANGE);

  PRUEFE(quersumme(26, 10), 8, 0);
  PRUEFE(quersumme(123, 10), 6, 0);
  PRUEFE(quersumme(7, 2), 3, 0);
  PRUEFE(quersumme(255, 16), 30, 0);
  PRUEFE(quersumme(0, 10), 0, 0);
  PRUEFE(quersumme(7, 0), 0, EDOM);
  PRUEFE(quersumme(7, 1), 0, EDOM);
  PRUEFE(quersumme(7, -2), 0, EDOM);
  PRUEFE(quersumme(-7, 10), 0, EDOM);

  PRUEFE(quadriere(2), 4, 0);
  PRUEFE(quadriere(0), 0, 0);
  PRUEFE(quadriere(-3), 9, 0);
  PRUEFE(quadriere(INT_MIN), 0, ERANGE);
  PRUEFE(drittePotenz(3), 27, 0);
  PRUEFE(drittePotenz(-2), -8, 0);
  PRUEFE(drittePotenz(0), 0, 0);
  PRUEFE(drittePotenz(INT_MIN), 0, ERANGE);

#if INT_MAX == 2147483647
  // Paare direkt an der Grenze eines 32-Bit-int.
  PRUEFE(fac(12), 479001600, 0);
  PRUEFE(fac(13), 0, ERANGE);
  PRUEFE(quadriere(46340), 2147395600, 0);
  PRUEFE(quadriere(46341), 0, ERANGE);
  PRUEFE(quadriere(-46340), 2147395600, 0);
  PRUEFE(quadriere(-46341), 0, ERANGE);
  PRUEFE(drittePotenz(1290), 2146689000, 0);
  PRUEFE(drittePotenz(1291), 0, ERANGE);
  PRUEFE(drittePotenz(-1290), -2146689000, 0);
  PRUEFE(drittePotenz(-1291), 0, ERANGE);
#endif

  PRUEFE(potenziere(3, 4), 81, 0);
  PRUEFE(potenziere(2, 10), 1024, 0);
  PRUEFE(potenziere(5, 0), 1, 0);
  PRUEFE(potenziere(1, 100), 1, 0);
  PRUEFE(potenziere(0, 0), 1, 0);
  PRUEFE(potenziere(0, INT_MAX), 0, 0);
  PRUEFE(potenziere(-2, 2), 0, EDOM);
  PRUEFE(potenziere(5, -1), 0, EDOM);
  PRUEFE(potenziere(2, sizeof(unsigned long) * CHAR_BIT), 0, ERANGE);

  printf("\n%d von %d Tests bestanden.\n", tests - fehler, tests);
  return fehler != 0;
}
