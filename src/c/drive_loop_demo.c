// ju -- 30-Dez-26 -- drive_loop_demo.c
// REG-01 · Geradeausfahrt mit und ohne Rückführung bei gleicher Last und gleicher Sollrampe.
#include "drive_experiment.h"
#include <stdio.h>
#include <string.h>

static void show_csv(const DriveExperiment *run) {
  const DriveLoop *loop = &run->loop;
  const WheelLoop *left = &loop->wheels.left, *right = &loop->wheels.right;
  printf("%d,%d,%d,%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%d,%d,%.6f,%.6f\n",
         run->time_ms, (int)run->sample.sample_age_ms, run->enabled, run->loaded,
         run->controlled.left.ticks, run->controlled.right.ticks, left->setpoint_radps,
         left->measured_radps, right->measured_radps, loop->reference.velocity_x_mps,
         loop->reference.yaw_rate_radps, loop->measured.velocity_x_mps,
         loop->measured.yaw_rate_radps, loop->filtered.velocity_x_mps,
         loop->filtered.yaw_rate_radps, left->pwm.motor_counts, right->pwm.motor_counts,
         run->open_pwm, run->yaw_rad, run->open_yaw_rad);
}

int main(int argc, char **argv) {
  bool csv = false, no_load = false;
  for (int i = 1; i < argc; ++i) {
    if (!csv && strcmp(argv[i], "--csv") == 0)
      csv = true;
    else if (!no_load && strcmp(argv[i], "--no-load") == 0)
      no_load = true;
    else {
      fputs("Aufruf: drive_loop_demo [--csv] [--no-load]\n", stderr);
      return 2;
    }
  }

  if (csv)
    puts("time_ms,age_ms,enabled,load_right,left_ticks,right_ticks,setpoint_radps,"
         "left_radps,right_radps,target_mps,target_yaw_rate_radps,raw_mps,raw_yaw_rate_radps,"
         "filtered_mps,"
         "filtered_yaw_rate_radps,left_pwm,right_pwm,open_pwm,yaw_rad,open_yaw_rad");
  else {
    puts("REG-01 · Simulierte Geradeausfahrt · v in m/s, Winkel ab Start in rad");
    puts(" t/ms   v Soll   v EMA    PWM L/R    Gier PI   Gier offen  Fenster");
  }

  DriveExperiment run;
  if (!drive_experiment_start(&run, !no_load))
    return 1;
  while (run.time_ms < DRIVE_EXPERIMENT_DURATION_MS) {
    if (!drive_experiment_step(&run)) {
      fprintf(stderr, "Ungültiger Regelschritt bei %d ms\n", run.time_ms);
      return 1;
    }
    const int time_ms = run.time_ms;
    if (csv) {
      show_csv(&run);
    } else if (time_ms <= 80 || time_ms % 400 == 0 || time_ms == 1400 || time_ms == 2600 ||
               time_ms == 3180 || time_ms == 3220) {
      const char *phase = !run.enabled ? "Sperre" : (run.loaded ? "Last rechts" : "ohne Last");
      printf("%5d  %7.4f %7.4f  %4d/%-4d  %+8.4f   %+9.4f  %s\n", time_ms,
             run.loop.reference.velocity_x_mps, run.loop.filtered.velocity_x_mps,
             run.loop.wheels.left.pwm.motor_counts, run.loop.wheels.right.pwm.motor_counts,
             run.yaw_rad, run.open_yaw_rad, phase);
    }
  }
  return 0;
}
