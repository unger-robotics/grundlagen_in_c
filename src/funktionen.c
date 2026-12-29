// ju -- 5-Jan-19 -- funktionen.c
#include "funktionen.h"
#include <errno.h>
#include <limits.h>

int fac(int n) {
  if (n < 0) {
    errno = EDOM;
    return 1; // Der ursprüngliche Lernfall fac(-3) erwartet diesen Wert.
  }
  int produkt = 1;
  for (int faktor = 2; faktor <= n; ++faktor) {
    // Aufsteigend rechnen, damit selbst große Eingaben früh und ohne Rekursion enden.
    if (produkt > INT_MAX / faktor) {
      errno = ERANGE;
      return 0;
    }
    produkt *= faktor;
  }
  return produkt;
}

int quersumme(int z, int basis) {
  if (z < 0 || basis < 2) {
    errno = EDOM;
    return 0;
  }
  int summe = 0;
  while (z > 0) {
    summe += z % basis;
    z /= basis;
  }
  return summe;
}

int quadriere(int z) {
  // Auch INT_MIN ist erlaubt als Eingabe. Schon sein Betrag könnte überlaufen.
  if ((z > 0 && z > INT_MAX / z) || (z < 0 && z < INT_MAX / z)) {
    errno = ERANGE;
    return 0;
  }
  return z * z;
}

int drittePotenz(int z) {
  const int quadrat = quadriere(z);
  if (quadrat == 0)
    return 0; // Null oder bereits gemeldeter Überlauf.
  if (z < INT_MIN / quadrat || z > INT_MAX / quadrat) {
    errno = ERANGE;
    return 0;
  }
  return quadrat * z;
}

unsigned long potenziere(int x, int y) {
  if (x < 0 || y < 0) {
    errno = EDOM;
    return 0;
  }
  if (y == 0 || x == 1)
    return 1;
  if (x == 0)
    return 0;

  const unsigned long basis = (unsigned long)x;
  unsigned long produkt = 1;
  for (int i = 0; i < y; ++i) {
    if (produkt > ULONG_MAX / basis) {
      errno = ERANGE;
      return 0;
    }
    produkt *= basis;
  }
  return produkt;
}
