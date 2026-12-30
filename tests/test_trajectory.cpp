// ju -- 30-Dez-26 -- test_trajectory.cpp
// KIN-02: unabhängige Gegenrechnung über die Kreisbahn der Achsmitte ab dem Ursprung.
#include "diff_drive.h"
#include "odometry.hpp"
#include "cases.h"
#include <cmath>
#include <initializer_list>

namespace {
bool matches_arc(odometry::Pose pose, DriveVelocity velocity, double elapsed_s) {
  const double angle_rad = velocity.yaw_rate_radps * elapsed_s;
  double x_m = velocity.velocity_x_mps * elapsed_s;
  double y_m = 0;
  if (angle_rad != 0.0) {
    const double radius_m = static_cast<double>(velocity.velocity_x_mps) / velocity.yaw_rate_radps;
    x_m = radius_m * std::sin(angle_rad);
    y_m = radius_m * (1.0 - std::cos(angle_rad));
  }
  CHECK(std::abs(pose.x_m - x_m) < 1e-7);
  CHECK(std::abs(pose.y_m - y_m) < 1e-7);
  CHECK(std::abs(pose.yaw_rad - angle_rad) < 1e-6);
  return true;
}

bool can_arc() {
  const CanFrame frame{0x210, 8, {0, 0, 0, 0x40, 0, 0, 0xC0, 0x40}, false, false, false};
  WheelSpeeds speeds{};
  CHECK(can_decode_wheels(&frame, &speeds) == CAN_DECODE_OK);
  DriveVelocity velocity{};
  CHECK(diff_drive_amr_velocity(speeds, &velocity));
  // Konstantes Messpaar bis zur nächsten Probe. Nur die Lage braucht das Zeitintervall.
  const auto pose = odometry::integrate_speeds({}, speeds, 0.080);
  CHECK(pose);
  CHECK(std::abs(pose->x_m - 0.0105010991) < 1e-9);
  CHECK(std::abs(pose->y_m - 0.0003100258) < 1e-9);
  CHECK(std::abs(pose->yaw_rad - 0.0590292135) < 1e-9);
  return matches_arc(*pose, velocity, 0.080);
}

bool encoder_arcs() {
  for (int left = -20; left <= 20; ++left) {
    for (int right = -20; right <= 20; ++right) {
      const auto pose = odometry::integrate_ticks({}, {left, right});
      CHECK(pose);
      // Gleiche Radwege in anderer Zeit ergeben eine andere Geschwindigkeit und dieselbe Endlage.
      for (const float elapsed_s : {0.005F, 0.020F, 0.080F}) {
        WheelSpeeds speeds{};
        DriveVelocity velocity{};
        CHECK(diff_drive_speeds_from_ticks(left, right, elapsed_s, &speeds));
        CHECK(diff_drive_amr_velocity(speeds, &velocity));
        CHECK(matches_arc(*pose, velocity, elapsed_s));
      }
    }
  }
  return true;
}
} // namespace

int main(int argc, char **argv) {
  const TestCase cases[] = {
      {"B01", "CAN-Paar über 80 ms mit der Odometrie vergleichen", can_arc},
      {"B02", "5043 Encoderfenster mit der direkten Tickintegration vergleichen", encoder_arcs},
  };
  return run_cases(argc, argv, cases, sizeof cases / sizeof cases[0]);
}
