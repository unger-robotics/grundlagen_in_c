// ju -- 30-Dez-26 -- wheel_control.c
#include "wheel_control.h"
#include "diff_drive.h"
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

static bool observe_wheel(WheelLoop *wheel, float raw_radps, float target_radps, float elapsed_s) {
  if (!isfinite(target_radps) || fabsf(target_radps) > CAN_WHEEL_LIMIT_RADPS ||
      !isfinite(wheel->measured_radps) || !isfinite(wheel->setpoint_radps))
    return false;

  wheel->raw_radps = raw_radps;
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
  WheelSpeeds raw;
  if (!input.has_ticks || !wheel_pid_valid_gains(gains) ||
      !diff_drive_speeds_from_ticks(input.left_ticks, input.right_ticks, input.elapsed_s, &raw) ||
      !observe_wheel(&next.left, raw.left_radps, input.left_target_radps, input.elapsed_s) ||
      !observe_wheel(&next.right, raw.right_radps, input.right_target_radps, input.elapsed_s)) {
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
