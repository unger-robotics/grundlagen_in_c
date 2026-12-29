// ju -- 29-Dez-26 -- test_motion.cpp
// Nur für die Gegenprobe folgen beide Räder dem Soll sofort und ohne Schlupf.
#include "diff_drive.h"
#include "odometry.hpp"
#include "cases.h"
#include <cmath>
#include <initializer_list>

namespace {
std::optional<odometry::Pose> ideal_motion(DriveCommand command, double elapsed_s) {
  WheelTargets targets{};
  if (!diff_drive_amr_targets(command, &targets))
    return std::nullopt;
  const WheelSpeeds ideal{targets.left_target_radps, targets.right_target_radps};
  return odometry::integrate_speeds({}, ideal, elapsed_s);
}

bool one_second_arc() {
  // Kreisradius 0,178 m, Drehwinkel 1 rad. Bei halbem Tempo dauert der Bogen doppelt so lange.
  for (const float limit_pct : {100.0F, 50.0F}) {
    const auto pose = ideal_motion({0.178F, 1, limit_pct}, 100.0 / limit_pct);
    CHECK(pose);
    CHECK(std::abs(pose->x_m - 0.1497818353) < 1e-7);
    CHECK(std::abs(pose->y_m - 0.0818261896) < 1e-7);
    CHECK(std::abs(pose->yaw_rad - 1.0) < 1e-6);
  }
  return true;
}

bool motion_grid() {
  // Die Referenz folgt dem Fahrwunsch direkt auf dem Kreis der Achsmitte, ohne Radgrößen.
  constexpr double elapsed_s = 0.8;
  for (int i = -10; i <= 10; ++i) {
    for (int j = -10; j <= 10; ++j) {
      for (const float limit_pct : {25.0F, 50.0F, 100.0F}) {
        const double velocity_mps = i * 0.04;
        const double yaw_rate_radps = j * 0.2;
        const double scaled_time_s = elapsed_s * limit_pct / 100.0;
        const double angle_rad = yaw_rate_radps * scaled_time_s;
        const double radius_m = j == 0 ? 0.0 : velocity_mps / yaw_rate_radps;
        const double x_m = j == 0 ? velocity_mps * scaled_time_s : radius_m * std::sin(angle_rad);
        const double y_m = radius_m * (1.0 - std::cos(angle_rad));
        const auto pose = ideal_motion(
            {static_cast<float>(velocity_mps), static_cast<float>(yaw_rate_radps), limit_pct},
            elapsed_s);
        CHECK(pose);
        CHECK(std::abs(pose->x_m - x_m) < 1e-7);
        CHECK(std::abs(pose->y_m - y_m) < 1e-7);
        CHECK(std::abs(pose->yaw_rad - angle_rad) < 1e-6);
      }
    }
  }
  return true;
}
} // namespace

int main(int argc, char **argv) {
  const TestCase cases[] = {
      {"V01", "Linksbogen in einer Sekunde und mit halbem Tempo in zwei", one_second_arc},
      {"V02", "1323 Bewegungen mit der Odometrie gegen den Fahrwunsch prüfen", motion_grid},
  };
  return run_cases(argc, argv, cases, sizeof cases / sizeof cases[0]);
}
