// ju -- 29-Dez-26 -- odometry.cpp
#include "odometry.hpp"
#include <cmath>

namespace odometry {

std::optional<Pose> integrate(Pose start, double left_distance_m, double right_distance_m,
                              double track_width_m) {
  if (!std::isfinite(start.x_m) || !std::isfinite(start.y_m) || !std::isfinite(start.yaw_rad) ||
      !std::isfinite(left_distance_m) || !std::isfinite(right_distance_m) ||
      !std::isfinite(track_width_m) || track_width_m <= 0.0)
    return std::nullopt;

  const double distance_m = 0.5 * left_distance_m + 0.5 * right_distance_m;
  const double turn_rad = (right_distance_m - left_distance_m) / track_width_m;
  const double yaw_rad = start.yaw_rad + turn_rad;
  if (!std::isfinite(turn_rad) || !std::isfinite(yaw_rad))
    return std::nullopt;

  // Die Sehne zeigt in die mittlere Fahrtrichtung. Der Faktor sin(a)/a geht für
  // Geradeausfahrt gegen 1 und vermeidet die Differenz fast gleicher Kosinuswerte.
  const double half_turn_rad = 0.5 * turn_rad;
  const double scale = half_turn_rad == 0.0 ? 1.0 : std::sin(half_turn_rad) / half_turn_rad;
  const double chord_m = distance_m * scale;
  const double direction_rad = start.yaw_rad + half_turn_rad;
  const double x_m = start.x_m + chord_m * std::cos(direction_rad);
  const double y_m = start.y_m + chord_m * std::sin(direction_rad);
  if (!std::isfinite(x_m) || !std::isfinite(y_m))
    return std::nullopt;
  return Pose{x_m, y_m, yaw_rad};
}

static bool is_positive_finite(double value) { return std::isfinite(value) && value > 0.0; }

std::optional<Pose> integrate_ticks(Pose start, WheelTicks ticks, const DriveCalibration &drive) {
  if (!is_positive_finite(drive.wheel_diameter_m) ||
      !is_positive_finite(drive.left_ticks_per_rev) ||
      !is_positive_finite(drive.right_ticks_per_rev))
    return std::nullopt;

  // Die beiden Encoder liefern bei gleichem Weg unterschiedlich viele Ticks.
  constexpr double pi = 3.14159265358979323846;
  const double circumference_m = drive.wheel_diameter_m * pi;
  const double left_distance_m = ticks.left_ticks / drive.left_ticks_per_rev * circumference_m;
  const double right_distance_m = ticks.right_ticks / drive.right_ticks_per_rev * circumference_m;
  return integrate(start, left_distance_m, right_distance_m, drive.track_width_m);
}

std::optional<Pose> integrate_speeds(Pose start, WheelSpeeds speeds, double elapsed_s,
                                     const DriveCalibration &drive) {
  if (!is_positive_finite(elapsed_s) || !is_positive_finite(drive.wheel_diameter_m) ||
      !std::isfinite(speeds.left_radps) || !std::isfinite(speeds.right_radps) ||
      std::abs(speeds.left_radps) > CAN_WHEEL_LIMIT_RADPS ||
      std::abs(speeds.right_radps) > CAN_WHEEL_LIMIT_RADPS)
    return std::nullopt;

  // Der Fahrknoten hat die Impulse bereits in rad/s umgerechnet und geglättet.
  const double radius_m = drive.wheel_diameter_m / 2.0;
  return integrate(start, speeds.left_radps * radius_m * elapsed_s,
                   speeds.right_radps * radius_m * elapsed_s, drive.track_width_m);
}

} // namespace odometry
