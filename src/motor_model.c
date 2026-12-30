// ju -- 30-Dez-26 -- motor_model.c
#include "motor_model.h"
#include "drive_calibration.h"
#include "wheel_control.h"
#include <math.h>
#include <stddef.h>

static bool valid_wheel(const MotorWheel *wheel, int16_t pwm) {
  return pwm >= -255 && pwm <= 255 && fabs(wheel->speed_radps) <= 10.0 &&
         fabs(wheel->residual_ticks) <= 0.5;
}

static void advance(MotorWheel *wheel, int16_t motor_counts, double full_speed_radps,
                    double ticks_per_rev) {
  const double elapsed_s = WHEEL_CONTROL_PERIOD_MS / 1000.0;
  const double time_constant_s = 0.2;
  const double steady_radps = full_speed_radps * motor_counts / 255.0;
  wheel->speed_radps += (steady_radps - wheel->speed_radps) * elapsed_s / time_constant_s;

  // Bruchteile bis zum nächsten Fenster mitnehmen. Sonst verschwinden kleine Bewegungen.
  wheel->residual_ticks += wheel->speed_radps * elapsed_s * ticks_per_rev / 6.283185307179586;
  wheel->ticks = (int32_t)round(wheel->residual_ticks);
  wheel->residual_ticks -= wheel->ticks;
}

bool motor_model_step(MotorModel *model, int16_t left_pwm, int16_t right_pwm, bool load_right) {
  if (model == NULL || !valid_wheel(&model->left, left_pwm) ||
      !valid_wheel(&model->right, right_pwm))
    return false;
  advance(&model->left, left_pwm, 10.0, AMR_LEFT_TICKS_PER_REV);
  advance(&model->right, right_pwm, load_right ? 6.0 : 10.0, AMR_RIGHT_TICKS_PER_REV);
  return true;
}
