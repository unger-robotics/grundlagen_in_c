// ju -- 29-Dez-26 -- wheel_control.c
#include "wheel_control.h"
#include "can_decode.h"
#include "drive_calibration.h"
#include <math.h>
#include <stddef.h>

WheelPwm wheel_control_pwm(float control_ratio) {
  if (!isfinite(control_ratio))
    return (WheelPwm){0};
  const int sign = control_ratio < 0.0F ? -1 : 1;
  const float magnitude = fabsf(control_ratio);
  // 0x220 meldet die Stellgröße vor der Totzone und vor der Anlaufschwelle.
  const int report = (int)((magnitude > 1.0F ? 1.0F : magnitude) * 255.0F);
  const int motor = magnitude < 0.08F ? 0 : (report < 35 ? 35 : report);
  return (WheelPwm){.report_counts = (int16_t)(sign * report),
                    .motor_counts = (int16_t)(sign * motor)};
}

static bool observe_wheel(WheelLoop *wheel, int32_t ticks, float ticks_per_rev, float target_radps,
                          float elapsed_s) {
  const float turn_rad = 6.283185307179586F;
  const float raw_radps = ((float)ticks / ticks_per_rev) * turn_rad / elapsed_s;
  // Plausibilitätsgrenze der Übung aus dem Signalkatalog. Die Quelle bleibt der lokale Encoder.
  if (!isfinite(target_radps) || fabsf(target_radps) > CAN_WHEEL_LIMIT_RADPS ||
      fabsf(raw_radps) > CAN_WHEEL_LIMIT_RADPS || !isfinite(wheel->measured_radps) ||
      !isfinite(wheel->setpoint_radps))
    return false;

  // Die EMA dämpft die Quantisierung der kurzen Zählfenster.
  wheel->measured_radps = 0.3F * raw_radps + 0.7F * wheel->measured_radps;
  const float max_change_radps = 5.0F * elapsed_s;
  const float difference_radps = target_radps - wheel->setpoint_radps;
  if (difference_radps > max_change_radps)
    wheel->setpoint_radps += max_change_radps;
  else if (difference_radps < -max_change_radps)
    wheel->setpoint_radps -= max_change_radps;
  else
    wheel->setpoint_radps = target_radps;
  return true;
}

static void reset_output(WheelLoop *wheel) {
  wheel_pid_reset(&wheel->pid);
  wheel->pwm = (WheelPwm){0};
}

static bool control_wheel(WheelLoop *wheel, WheelPidGains gains, float elapsed_s) {
  if (!wheel_pid_step(&wheel->pid, gains, wheel->setpoint_radps, wheel->measured_radps, elapsed_s))
    return false;
  wheel->pwm = wheel_control_pwm(wheel->pid.control_ratio);
  return true;
}

bool wheel_control_step(WheelControl *drive, WheelPidGains gains, WheelControlInput input) {
  if (drive == NULL)
    return false;
  // Ein ungültiges Rad darf keine halbe Aktualisierung des Antriebs hinterlassen.
  WheelControl next = *drive;
  if (!input.has_ticks || !isfinite(input.elapsed_s) || input.elapsed_s < WHEEL_PID_MIN_STEP_S ||
      input.elapsed_s > WHEEL_PID_MAX_STEP_S || !wheel_pid_valid_gains(gains) ||
      !observe_wheel(&next.left, input.left_ticks, (float)AMR_LEFT_TICKS_PER_REV,
                     input.left_target_radps, input.elapsed_s) ||
      !observe_wheel(&next.right, input.right_ticks, (float)AMR_RIGHT_TICKS_PER_REV,
                     input.right_target_radps, input.elapsed_s)) {
    *drive = (WheelControl){0};
    return false;
  }

  const bool stop =
      !input.enabled || (input.left_target_radps == 0.0F && input.right_target_radps == 0.0F);
  const bool idle =
      fabsf(next.left.setpoint_radps) < 0.01F && fabsf(next.right.setpoint_radps) < 0.01F;
  if (stop) {
    next.left.setpoint_radps = 0.0F;
    next.right.setpoint_radps = 0.0F;
  }
  // Kurze Messfenster erfordern unter Umständen mehrere Rampenschritte bis zum Anlauf.
  if (stop || idle) {
    reset_output(&next.left);
    reset_output(&next.right);
  } else if (!control_wheel(&next.left, gains, input.elapsed_s) ||
             !control_wheel(&next.right, gains, input.elapsed_s)) {
    *drive = (WheelControl){0};
    return false;
  }
  *drive = next;
  return true;
}
