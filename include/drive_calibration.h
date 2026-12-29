// ju -- 29-Dez-26 -- drive_calibration.h
/** @file
 * @brief Gemeinsame Kalibrierung für Kinematik, Drehzahlregelung und Odometrie des AMR. */
#ifndef GRUNDLAGEN_DRIVE_CALIBRATION_H
#define GRUNDLAGEN_DRIVE_CALIBRATION_H

// Drive 4.3.0, config_drive.h. Die zweifache Quadraturauswertung ist bereits enthalten.
/** Spurweite zwischen den Radmitten in m. */
#define AMR_TRACK_WIDTH_M 0.178
/** Wirksamer Durchmesser beider Räder in m. */
#define AMR_WHEEL_DIAMETER_M 0.06567
/** Kalibrierte Ticks je Umdrehung links. */
#define AMR_LEFT_TICKS_PER_REV 748.6
/** Kalibrierte Ticks je Umdrehung rechts. */
#define AMR_RIGHT_TICKS_PER_REV 747.2

#endif
