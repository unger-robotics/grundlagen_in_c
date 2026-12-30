// ju -- 30-Dez-26 -- test_drive_path.cpp
// REG-01 · Die tatsächlich zurückgemeldeten Ticks liefern eine unabhängige Bahn.
#include "drive_loop.h"
#include "motor_model.h"
#include "odometry.hpp"
#include "cases.h"
#include <cmath>

namespace {
bool advance_pose(odometry::Pose &pose, const MotorModel &model) {
  const auto next = odometry::integrate_ticks(pose, {model.left.ticks, model.right.ticks});
  CHECK(next);
  pose = *next;
  return true;
}

bool mixed_maneuvers() {
  DriveLoop loop{};
  MotorModel model{};
  odometry::Pose pose{};
  double x_m = 0, y_m = 0, yaw_rad = 0;
  // Jeder Abschnitt dauert zwei Sekunden. Auch während des Ausrollens integrieren.
  const DriveCommand commands[] = {
      {0.13134F, 0, 100}, {0.178F, 1, 50}, {0, -1, 100}, {-0.1F, 0, 100}, {0, 0, 100}};
  for (const auto &command : commands) {
    for (int step = 0; step < 100; ++step) {
      CHECK(motor_model_step(&model, loop.wheels.left.pwm.motor_counts,
                             loop.wheels.right.pwm.motor_counts, false));
      CHECK(drive_loop_step(&loop,
                            {command, true, true, model.left.ticks, model.right.ticks, 0.02F}));
      CHECK(advance_pose(pose, model));

      // Die C-Rechnung liefert zwei Geschwindigkeiten. Die Kreisbahn unabhängig
      // vom Endpunktverfahren des Fahrknotens aus Bogenradius und Winkel bilden.
      const double v_mps = loop.measured.velocity_x_mps;
      const double rate_radps = loop.measured.yaw_rate_radps;
      const double end_rad = yaw_rad + rate_radps * 0.020;
      if (rate_radps == 0) {
        x_m += v_mps * 0.020 * std::cos(yaw_rad);
        y_m += v_mps * 0.020 * std::sin(yaw_rad);
      } else {
        x_m += v_mps / rate_radps * (std::sin(end_rad) - std::sin(yaw_rad));
        y_m += v_mps / rate_radps * (std::cos(yaw_rad) - std::cos(end_rad));
      }
      yaw_rad = end_rad;
      CHECK(std::abs(x_m - pose.x_m) < 1e-6 && std::abs(y_m - pose.y_m) < 1e-6);
      CHECK(std::abs(yaw_rad - pose.yaw_rad) < 1e-5);
    }
    if (command.yaw_rate_radps > 0)
      CHECK(pose.y_m > 0.02 && pose.yaw_rad > 0.5);
    if (command.yaw_rate_radps < 0)
      CHECK(pose.yaw_rad < 0);
    if (command.velocity_x_mps < 0)
      CHECK(loop.filtered.velocity_x_mps < 0);
  }
  CHECK(loop.wheels.left.pwm.motor_counts == 0 && loop.wheels.right.pwm.motor_counts == 0);
  return true;
}

bool load_comparison() {
  DriveLoop loop{};
  MotorModel controlled{}, open{};
  odometry::Pose feedback_pose{}, open_pose{};
  std::int16_t open_pwm = 0;
  // Gleiche Rampe, Last und Sperre wie in der Demo. Hier bestimmt allein der
  // Radweg pro Tick die Lage. Kein Rückgriff auf die ausgegebene Gierrate.
  for (int time_ms = 20; time_ms <= 4000; time_ms += 20) {
    const bool loaded = time_ms > 1200 && time_ms <= 2400;
    CHECK(motor_model_step(&controlled, loop.wheels.left.pwm.motor_counts,
                           loop.wheels.right.pwm.motor_counts, loaded));
    CHECK(motor_model_step(&open, open_pwm, open_pwm, loaded));
    CHECK(advance_pose(feedback_pose, controlled) && advance_pose(open_pose, open));
    CHECK(drive_loop_step(&loop, {{0.13134F, 0, 100},
                                  time_ms < 3200,
                                  true,
                                  controlled.left.ticks,
                                  controlled.right.ticks,
                                  0.02F}));
    open_pwm = wheel_control_pwm(loop.wheels.left.setpoint_radps / 10.0F).motor_counts;
    if (time_ms == 2400) {
      CHECK(std::abs(feedback_pose.yaw_rad + 0.079877) < 1e-6);
      CHECK(std::abs(open_pose.yaw_rad + 0.301538) < 1e-6);
      CHECK(std::abs(feedback_pose.yaw_rad) < 0.3 * std::abs(open_pose.yaw_rad));
    }
  }
  // Referenz aus den Radwegen und den Mittelpunktswinkeln aller 200 Sehnen.
  CHECK(std::abs(feedback_pose.x_m - 0.329189500) < 1e-6);
  CHECK(std::abs(feedback_pose.y_m + 0.013563647) < 1e-6);
  CHECK(std::abs(open_pose.x_m - 0.324697370) < 1e-6);
  CHECK(std::abs(open_pose.y_m + 0.058424175) < 1e-6);
  CHECK(feedback_pose.y_m < 0 && open_pose.y_m < 0);
  CHECK(std::abs(feedback_pose.y_m) < 0.3 * std::abs(open_pose.y_m));
  return true;
}
} // namespace

int main(int argc, char **argv) {
  const TestCase cases[] = {
      {"S01", "Fünf Manöver aus 500 Encoderfenstern integrieren", mixed_maneuvers},
      {"S02", "Gierwinkel und Querabweichung mit und ohne Radregelung", load_comparison},
  };
  return run_cases(argc, argv, cases, sizeof cases / sizeof cases[0]);
}
