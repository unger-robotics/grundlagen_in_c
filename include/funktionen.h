// ju -- 5-Jan-19 -- funktionen.h
/** @file
 * Ganzzahlbeispiele. Vor einem Aufruf errno auf 0 setzen und danach prüfen.
 * EDOM meldet ungültige Argumente, ERANGE ein nicht darstellbares Ergebnis.
 */
#ifndef GRUNDLAGEN_FUNKTIONEN_H
#define GRUNDLAGEN_FUNKTIONEN_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Berechnet die Fakultät.
 * @param n Ganze Zahl ab 0.
 * @return n! oder 0 bei Überlauf. Für n < 0 bleibt der bisherige Rückgabewert 1
 *         erhalten, zusätzlich meldet errno den Fehler EDOM.
 */
int fac(int n);

/**
 * @brief Addiert die Ziffern einer nicht negativen Zahl.
 * @param z Zahl ab 0.
 * @param basis Zahlensystem ab Basis 2.
 * @return Quersumme oder 0 mit EDOM bei ungültigen Argumenten.
 */
int quersumme(int z, int basis);

/**
 * @brief Berechnet das Quadrat mit Bereichsprüfung.
 * @param z Ganze Zahl, auch negativ.
 * @return Quadrat oder 0 mit ERANGE bei Überlauf.
 */
int quadriere(int z);

/**
 * @brief Berechnet die dritte Potenz mit Vorzeichen.
 * @param z Ganze Zahl, auch negativ.
 * @return Kubus oder 0 mit ERANGE bei Überlauf.
 */
int drittePotenz(int z);

/**
 * @brief Berechnet eine nicht negative ganzzahlige Potenz.
 * @param x Basis ab 0.
 * @param y Exponent ab 0. Für y = 0 gilt hier auch bei x = 0 das Ergebnis 1.
 * @return Potenz oder 0 mit EDOM bei negativen Eingaben bzw. ERANGE bei Überlauf.
 */
unsigned long potenziere(int x, int y);

#ifdef __cplusplus
}
#endif

#endif
