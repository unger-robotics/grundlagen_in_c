// ju -- 29-Dez-26 -- pid_demo.c
#include "diff_drive.h"
#include "drive_calibration.h"
#include "wheel_control.h"
#include <stdio.h>
#include <string.h>

// Synthetischer Motor erster Ordnung. Die Zahlen sind Übungswerte, keine Kennlinie des JGA25-370.
typedef struct {
  double speed_radps;
  double residual_ticks;
} ModelWheel;

static int32_t advance(ModelWheel *wheel, int16_t motor_counts, double full_speed_radps,
                       double ticks_per_rev) {
  const double elapsed_s = WHEEL_CONTROL_PERIOD_MS / 1000.0;
  const double time_constant_s = 0.2;
  const double steady_radps = full_speed_radps * motor_counts / 255.0;
  wheel->speed_radps += (steady_radps - wheel->speed_radps) * elapsed_s / time_constant_s;

  // Bruchteile bis zum nächsten Fenster mitnehmen. Sonst verschwinden kleine Bewegungen.
  wheel->residual_ticks += wheel->speed_radps * elapsed_s * ticks_per_rev / 6.283185307179586;
  const int32_t ticks = (int32_t)(wheel->residual_ticks + (wheel->residual_ticks < 0 ? -0.5 : 0.5));
  wheel->residual_ticks -= ticks;
  return ticks;
}

int main(int argc, char **argv) {
  const bool csv = argc == 2 && strcmp(argv[1], "--csv") == 0;
  const bool with_d = argc == 2 && strcmp(argv[1], "--with-d") == 0;
  if (argc > 1 && !csv && !with_d) {
    fprintf(stderr, "Aufruf: %s [--csv | --with-d]\n", argv[0]);
    return 2;
  }
  // Der Geradeauswunsch ergibt mit der AMR-Kalibrierung auf beiden Seiten 4 rad/s.
  const DriveCommand command = {.velocity_x_mps = 0.13134F, .motor_limit_pct = 100.0F};
  WheelTargets targets;
  if (!diff_drive_amr_targets(command, &targets))
    return 1;
  ModelWheel left = {0}, right = {0};
  WheelControl drive = {0};
  WheelPidGains gains = wheel_pid_amr_gains();
  if (with_d)
    gains.kd_s2_per_rad = 0.01F; // Vergleichswert, nur für die Simulation.
  if (csv)
    puts("time_ms,target_radps,setpoint_radps,left_radps,right_radps,left_ratio,right_ratio,"
         "left_pwm,right_pwm,load_right");
  else {
    printf("Simulation mit %d ms je Schritt, %s Kp=%g Ki=%g Kd=%g\n", WHEEL_CONTROL_PERIOD_MS,
           with_d ? "D-Versuch" : "AMR-Vorgabe", gains.kp_s_per_rad, gains.ki_per_rad,
           gains.kd_s2_per_rad);
    puts("Drehzahlen in rad/s, PWM in Schritten nach Totzone und Anlaufschwelle");
    puts(" t/ms   Rampe   Ist L   Ist R      u L      u R   PWM L/R   Versuch");
  }

  for (int time_ms = WHEEL_CONTROL_PERIOD_MS; time_ms <= 4000; time_ms += WHEEL_CONTROL_PERIOD_MS) {
    // Das vergangene Fenster gehört zur vorigen PWM. Last rechts von 1,2 bis 2,4 Sekunden.
    const bool loaded = time_ms > 1200 && time_ms <= 2400;
    const bool enabled = time_ms < 3200;
    const WheelControlInput input = {
        .enabled = enabled,
        .has_ticks = true,
        .left_target_radps = enabled ? targets.left_target_radps : 0.0F,
        .right_target_radps = enabled ? targets.right_target_radps : 0.0F,
        .left_ticks = advance(&left, drive.left.pwm.motor_counts, 10.0, AMR_LEFT_TICKS_PER_REV),
        .right_ticks = advance(&right, drive.right.pwm.motor_counts, loaded ? 6.0 : 10.0,
                               AMR_RIGHT_TICKS_PER_REV),
        .elapsed_s = WHEEL_CONTROL_PERIOD_MS / 1000.0F};
    if (!wheel_control_step(&drive, gains, input)) {
      fprintf(stderr, "Ungültiger Regelschritt bei %d ms\n", time_ms);
      return 1;
    }

    const WheelLoop *left_loop = &drive.left, *right_loop = &drive.right;
    if (csv) {
      printf("%d,%.3f,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%d,%d\n", time_ms, input.left_target_radps,
             left_loop->setpoint_radps, left_loop->measured_radps, right_loop->measured_radps,
             left_loop->pid.control_ratio, right_loop->pid.control_ratio,
             left_loop->pwm.motor_counts, right_loop->pwm.motor_counts, loaded);
    } else if (time_ms <= 60 || time_ms % 400 == 0 || time_ms == 1400 || time_ms == 2600 ||
               time_ms == 3180 || time_ms == 3220) {
      const char *phase = !enabled ? "Stopp" : (loaded ? "Last rechts" : "ohne Last");
      printf("%5d  %6.2f  %6.3f  %6.3f  %7.4f  %7.4f  %4d/%-4d  %s\n", time_ms,
             left_loop->setpoint_radps, left_loop->measured_radps, right_loop->measured_radps,
             left_loop->pid.control_ratio, right_loop->pid.control_ratio,
             left_loop->pwm.motor_counts, right_loop->pwm.motor_counts, phase);
    }
  }
  return 0;
}
