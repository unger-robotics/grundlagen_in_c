// ju -- 29-Dez-26 -- odometry.hpp
/** @file
 * @brief Ebene Odometrie eines Differenzialantriebs mit zwei unabhängig angetriebenen Rädern. */
#ifndef GRUNDLAGEN_ODOMETRY_HPP
#define GRUNDLAGEN_ODOMETRY_HPP

#include "can_decode.h"
#include "drive_calibration.h"
#include <cstdint>
#include <optional>

/** Bewegung der Achsmitte bei schlupffreiem Rollen. */
namespace odometry {

/** Maße des Differenzialantriebs und kalibrierte Zählung je Radumdrehung. */
struct DriveCalibration {
  double track_width_m;       ///< Abstand der Radmitten in m.
  double wheel_diameter_m;    ///< Effektiver Durchmesser beider Räder in m.
  double left_ticks_per_rev;  ///< Linker Encoder in Ticks pro Radumdrehung.
  double right_ticks_per_rev; ///< Rechter Encoder in Ticks pro Radumdrehung.
};

/** JGA25-370 mit zweifacher Quadraturauswertung, laut config_drive.h des AMR-Fahrknotens. */
inline constexpr DriveCalibration amr_drive{AMR_TRACK_WIDTH_M, AMR_WHEEL_DIAMETER_M,
                                            AMR_LEFT_TICKS_PER_REV, AMR_RIGHT_TICKS_PER_REV};

/** Lokale Encoder-Differenzen im selben Intervall, vorwärts positiv. */
struct WheelTicks {
  std::int32_t left_ticks;  ///< Zuwachs am linken Rad in Ticks.
  std::int32_t right_ticks; ///< Zuwachs am rechten Rad in Ticks.
};

/** Lage der Achsmitte im festen Startkoordinatensystem. */
struct Pose {
  double x_m = 0.0;     ///< x in m, anfangs nach vorn.
  double y_m = 0.0;     ///< y in m, anfangs nach links.
  double yaw_rad = 0.0; ///< Gierwinkel in rad, links positiv, über Umdrehungen fortgeschrieben.
};

/**
 * @brief Integriert einen Schritt mit konstanten Radgeschwindigkeiten auf dem Kreisbogen.
 * @param[in] start Bisherige Lage mit endlichen Koordinaten und endlichem Winkel.
 * @param[in] left_distance_m Weg des linken Rades im Intervall in m, vorwärts positiv.
 * @param[in] right_distance_m Weg des rechten Rades im selben Intervall in m, vorwärts positiv.
 * @param[in] track_width_m Positiver Abstand zwischen den Radmitten in m.
 * @return Neue Lage oder std::nullopt bei nicht positiver Spurweite oder nicht endlichen Werten.
 */
std::optional<Pose> integrate(Pose start, double left_distance_m, double right_distance_m,
                              double track_width_m);

/**
 * @brief Rechnet lokale Impulsdifferenzen mit der Kalibrierung jeder Seite in Radwege um.
 * @param[in] start Bisherige Lage in m und rad.
 * @param[in] ticks Zuwachs je Rad seit dem letzten Schritt, genau einmal verwenden.
 * @param[in] drive Endliche positive Spurweite, Durchmesser und Ticks pro Radumdrehung.
 * @return Neue Lage oder std::nullopt bei ungültigen Parametern oder fehlgeschlagener Integration.
 */
std::optional<Pose> integrate_ticks(Pose start, WheelTicks ticks,
                                    const DriveCalibration &drive = amr_drive);

/**
 * @brief Integriert die Drehzahlen von 0x210 bei konstanter Geschwindigkeit im Intervall.
 * @param[in] start Bisherige Lage in m und rad.
 * @param[in] speeds Gültiges Drehzahlpaar in rad/s aus can_decode_wheels, vorwärts positiv.
 * @param[in] elapsed_s Positive, endliche Dauer in s bis zum nächsten Messzeitpunkt.
 * @param[in] drive Endliche positive Spurweite und Raddurchmesser in m.
 * @return Neue Lage oder std::nullopt bei Drehzahlen außerhalb von −50 bis +50 rad/s,
 *         ungültigen Parametern oder fehlgeschlagener Integration.
 */
std::optional<Pose> integrate_speeds(Pose start, WheelSpeeds speeds, double elapsed_s,
                                     const DriveCalibration &drive = amr_drive);

} // namespace odometry

#endif
