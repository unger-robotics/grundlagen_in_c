// ju -- 29-Dez-26 -- odometry_demo.cpp
#include "odometry.hpp"
#include <iomanip>
#include <iostream>
#include <iterator>

namespace {
struct TimedFrame {
  std::int64_t time_ms;
  CanFrame frame;
};

void print_pose(odometry::Pose pose) {
  std::cout << " | x=" << pose.x_m << " m, y=" << pose.y_m << " m, Gierwinkel=" << pose.yaw_rad
            << " rad\n";
}
} // namespace

int main() {
  // Rechenprobe über zehn Umdrehungen mit der Kalibrierung des AMR.
  const odometry::WheelTicks ticks{7486, 7472};
  const auto straight = odometry::integrate_ticks({}, ticks);
  if (!straight)
    return 1;
  std::cout << std::fixed << std::setprecision(6);
  std::cout << "Encoder L/R " << ticks.left_ticks << "/" << ticks.right_ticks << " Ticks";
  print_pose(*straight);

  // Unabhängige Beispielreihe mit neuem Ursprung im 80-ms-Raster von DRIVE_WHEEL_SPEED.
  const TimedFrame samples[] = {
      {0, {CAN_WHEEL_ID, 8, {0, 0, 0xA0, 0x40, 0, 0, 0xA0, 0x40}, false, false, false}},   // +5, +5
      {80, {CAN_WHEEL_ID, 8, {0, 0, 0, 0xC0, 0, 0, 0, 0x40}, false, false, false}},        // −2, +2
      {160, {CAN_WHEEL_ID, 8, {0, 0, 0xA0, 0x40, 0, 0, 0xA0, 0x40}, false, false, false}}, // +5, +5
      {240, {CAN_WHEEL_ID, 8, {0, 0, 0, 0, 0, 0, 0x80, 0x40}, false, false, false}},       // 0, +4
      {320, {CAN_WHEEL_ID, 8, {}, false, false, false}}, // Ende des letzten Intervalls
  };

  odometry::Pose pose;
  // Jede Drehzahl gilt bis zum nächsten Zeitstempel. Nach 320 ms ist kein Intervall bekannt.
  for (std::size_t i = 1; i < std::size(samples); ++i) {
    const auto &start = samples[i - 1];
    const auto &end = samples[i];
    WheelSpeeds speeds{};
    if (can_decode_wheels(&start.frame, &speeds) != CAN_DECODE_OK)
      return 1;
    const double elapsed_s = static_cast<double>(end.time_ms - start.time_ms) / 1000.0;
    const auto next = odometry::integrate_speeds(pose, speeds, elapsed_s);
    if (!next)
      return 1;
    pose = *next;
    std::cout << "CAN " << start.time_ms << " bis " << end.time_ms << " ms, L/R "
              << speeds.left_radps << "/" << speeds.right_radps << " rad/s";
    print_pose(pose);
  }
  return 0;
}
