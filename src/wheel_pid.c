// ju -- 29-Dez-26 -- wheel_pid.c
#include "wheel_pid.h"
#include <math.h>
#include <stddef.h>

WheelPidGains wheel_pid_amr_gains(void) {
  return (WheelPidGains){.kp_s_per_rad = 0.4F, .ki_per_rad = 0.1F, .kd_s2_per_rad = 0.0F};
}

void wheel_pid_reset(WheelPid *pid) {
  if (pid != NULL)
    *pid = (WheelPid){0};
}

static float limit_ratio(float value) {
  if (value > 1.0F)
    return 1.0F;
  if (value < -1.0F)
    return -1.0F;
  return value;
}

bool wheel_pid_valid_gains(WheelPidGains gains) {
  return isfinite(gains.kp_s_per_rad) && gains.kp_s_per_rad >= 0.0F && isfinite(gains.ki_per_rad) &&
         gains.ki_per_rad >= 0.0F && isfinite(gains.kd_s2_per_rad) && gains.kd_s2_per_rad >= 0.0F;
}

bool wheel_pid_step(WheelPid *pid, WheelPidGains gains, float setpoint_radps, float measured_radps,
                    float elapsed_s) {
  if (pid == NULL || !wheel_pid_valid_gains(gains) || !isfinite(setpoint_radps) ||
      !isfinite(measured_radps) || !isfinite(elapsed_s) || elapsed_s < WHEEL_PID_MIN_STEP_S ||
      elapsed_s > WHEEL_PID_MAX_STEP_S) {
    wheel_pid_reset(pid);
    return false;
  }

  const float error_radps = setpoint_radps - measured_radps;
  const float proportional = gains.kp_s_per_rad * error_radps;
  const float sum = pid->integral + error_radps * elapsed_s * gains.ki_per_rad;
  // Der AMR begrenzt den gewichteten I-Anteil separat, auch wenn bereits P allein sättigt.
  const float integral = limit_ratio(sum);
  // Drive 4.3.0 bildet die Ableitung der Regelabweichung mit Tiefpass über 20 ms.
  const float filter_tau_s = 0.02F;
  const float alpha = elapsed_s / (filter_tau_s + elapsed_s);
  const float rate_radps2 = (error_radps - pid->error_radps) / elapsed_s;
  const float filtered_rate_radps2 =
      alpha * rate_radps2 + (1.0F - alpha) * pid->filtered_rate_radps2;
  const float derivative = gains.kd_s2_per_rad * filtered_rate_radps2;
  const float output = proportional + integral + derivative;
  if (!isfinite(sum) || !isfinite(filtered_rate_radps2) || !isfinite(output)) {
    wheel_pid_reset(pid);
    return false;
  }

  *pid = (WheelPid){.error_radps = error_radps,
                    .filtered_rate_radps2 = filtered_rate_radps2,
                    .proportional = proportional,
                    .integral = integral,
                    .derivative = derivative,
                    .control_ratio = limit_ratio(output)};
  return true;
}
