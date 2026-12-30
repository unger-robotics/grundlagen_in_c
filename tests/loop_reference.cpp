// ju -- 30-Dez-26 -- loop_reference.cpp
// REG-01 · Gleiche Messfenster an C17 und an die lokalen C++-Bausteine von Drive 4.3.0.
#include "drive_loop.h"
#include "motor_model.h"
#include "diff_drive_kinematics.hpp"
#include "motor_pwm.hpp"
#include "pid_controller.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
constexpr float period_s = amr::timing::control_loop_period_ms / 1000.0F;

struct ReferenceWheel {
  amr::control::PidController pid{amr::pid::kp, amr::pid::ki, amr::pid::kd, amr::pid::output_min,
                                  amr::pid::output_max};
  float measured_radps = 0;
  float setpoint_radps = 0;

  // EMA und Rampe sind in controlTask eingebettet. Für diesen Vergleich separat nachrechnen.
  void observe(std::int32_t ticks, float ticks_per_rev, float target_radps, bool stop) {
    const float raw_radps = static_cast<float>(static_cast<float>(ticks) / ticks_per_rev *
                                               6.283185307179586 / period_s);
    measured_radps = amr::pid::ema_alpha * raw_radps + (1 - amr::pid::ema_alpha) * measured_radps;
    const float change_radps = amr::pid::max_accel_rad_s2 * period_s;
    setpoint_radps = stop ? 0
                          : std::clamp(target_radps, setpoint_radps - change_radps,
                                       setpoint_radps + change_radps);
  }

  bool matches(const WheelLoop &wheel, bool idle) {
    if (idle)
      pid.reset();
    const float ratio = idle ? 0 : pid.compute(setpoint_radps, measured_radps, period_s);
    return std::abs(wheel.measured_radps - measured_radps) < 5e-6F &&
           std::abs(wheel.setpoint_radps - setpoint_radps) < 5e-6F &&
           std::abs(wheel.pid.control_ratio - ratio) < 1e-5F &&
           wheel.pwm.report_counts == amr::control::pid_output_counts(ratio) &&
           wheel.pwm.motor_counts == amr::control::motor_pwm_counts(ratio);
  }
};
} // namespace

int main() {
  const DriveCommand commands[] = {{0.13134F, 0, 100}, {0.178F, 1, 50}, {0, -1, 100},
                                   {-0.1F, 0, 100},    {0, 0, 100},     {0.089F, 1, 100}};
  amr::kinematics::DiffDriveKinematics geometry(amr::kinematics::wheel_radius,
                                                amr::kinematics::wheel_base);
  DriveLoop loop{};
  MotorModel model{};
  ReferenceWheel left, right;
  int count = 0;
  for (const auto &command : commands) {
    for (int step = 0; step < 100; ++step) {
      ++count;
      if (!motor_model_step(&model, loop.wheels.left.pwm.motor_counts,
                            loop.wheels.right.pwm.motor_counts, step >= 40 && step < 70) ||
          !drive_loop_step(&loop,
                           {command, true, true, model.left.ticks, model.right.ticks, period_s}))
        return 1;
      const auto targets =
          geometry.computeMotorSpeeds(command.velocity_x_mps, command.yaw_rate_radps);
      const float scale = command.motor_limit_pct / 100;
      const bool stop = std::abs(command.velocity_x_mps) < amr::pid::hard_stop_threshold &&
                        std::abs(command.yaw_rate_radps) < amr::pid::hard_stop_threshold;
      left.observe(model.left.ticks, amr::kinematics::ticks_per_rev_left,
                   targets.left_rad_s * scale, stop);
      right.observe(model.right.ticks, amr::kinematics::ticks_per_rev_right,
                    targets.right_rad_s * scale, stop);
      const bool idle = std::abs(left.setpoint_radps) < amr::pid::stillstand_threshold &&
                        std::abs(right.setpoint_radps) < amr::pid::stillstand_threshold;
      if (!left.matches(loop.wheels.left, idle) || !right.matches(loop.wheels.right, idle)) {
        std::fprintf(stderr, "Regelkreis weicht in Schritt %d vom Fahrknoten ab.\n", count);
        return 1;
      }
    }
  }
  std::printf("%d Regelschritte, beide Meldewerte und Motor-PWM je Schritt identisch\n", count);
}
