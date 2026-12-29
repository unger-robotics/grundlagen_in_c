// ju -- 29-Dez-26 -- pid_reference.cpp
// Optionaler Vergleich mit den Originalheadern des lokalen Fahrknotens, ohne Arduino oder GPIO.
#include "drive_calibration.h"
#include "wheel_control.h"
#include "motor_pwm.hpp"
#include "pid_controller.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>

namespace {
bool same_configuration(WheelPidGains gains) {
  return gains.kp_s_per_rad == amr::pid::kp && gains.ki_per_rad == amr::pid::ki &&
         gains.kd_s2_per_rad == amr::pid::kd &&
         WHEEL_CONTROL_PERIOD_MS == amr::timing::control_loop_period_ms &&
         static_cast<float>(AMR_TRACK_WIDTH_M) == amr::kinematics::wheel_base &&
         static_cast<float>(AMR_WHEEL_DIAMETER_M) == amr::kinematics::wheel_diameter &&
         static_cast<float>(AMR_LEFT_TICKS_PER_REV) == amr::kinematics::ticks_per_rev_left &&
         static_cast<float>(AMR_RIGHT_TICKS_PER_REV) == amr::kinematics::ticks_per_rev_right;
}

bool compare_steps(WheelPidGains gains, std::mt19937 &engine, float &max_error) {
  WheelPid pid{};
  amr::control::PidController reference(gains.kp_s_per_rad, gains.ki_per_rad, gains.kd_s2_per_rad,
                                        amr::pid::output_min, amr::pid::output_max);
  std::uniform_real_distribution<float> speed_radps(-7, 7);
  std::uniform_real_distribution<float> duration_s(0.001F, 0.1F);
  for (int step = 0; step < 50000; ++step) {
    if (step % 317 == 0) {
      wheel_pid_reset(&pid);
      reference.reset();
    }
    const float setpoint_radps = speed_radps(engine);
    const float measured_radps = speed_radps(engine);
    const float elapsed_s = duration_s(engine);
    const float expected = reference.compute(setpoint_radps, measured_radps, elapsed_s);
    // Einzelne Rundungen können sich bei zusammengefasster Multiplikation und Addition ändern.
    if (!wheel_pid_step(&pid, gains, setpoint_radps, measured_radps, elapsed_s) ||
        !std::isfinite(expected) || std::abs(pid.control_ratio - expected) > 1e-5F) {
      std::fprintf(stderr, "Schritt %d bei Kd=%g, AMR=%g, C17=%g\n", step, gains.kd_s2_per_rad,
                   expected, pid.control_ratio);
      return false;
    }
    max_error = std::max(max_error, std::abs(pid.control_ratio - expected));
  }
  return true;
}
} // namespace

int main() {
  WheelPidGains gains = wheel_pid_amr_gains();
  if (!same_configuration(gains)) {
    std::fputs("AMR und Lernprojekt unterscheiden sich bei Verstärkung, Takt oder Kalibrierung.\n",
               stderr);
    return 1;
  }
  std::mt19937 engine(726);
  float max_error = 0;
  if (!compare_steps(gains, engine, max_error))
    return 1;
  gains.kd_s2_per_rad = 0.01F;
  if (!compare_steps(gains, engine, max_error))
    return 1;
  std::printf("100000 PID-Schritte, größte absolute Abweichung %.9g\n", max_error);

  for (int i = -15000; i <= 15000; ++i) {
    const float ratio = static_cast<float>(i) / 10000.0F;
    const WheelPwm pwm = wheel_control_pwm(ratio);
    if (pwm.report_counts != amr::control::pid_output_counts(ratio) ||
        pwm.motor_counts != amr::control::motor_pwm_counts(ratio)) {
      std::fprintf(stderr, "Meldewert oder Motorwert weicht bei u=%g ab.\n", ratio);
      return 1;
    }
  }
  std::puts("30001 PWM-Wertepaare stimmen mit dem AMR überein.");
  return 0;
}
