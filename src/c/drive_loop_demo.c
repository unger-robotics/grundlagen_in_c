// ju -- 30-Dez-26 -- drive_loop_demo.c
// REG-01 · Geradeausfahrt mit und ohne Rückführung bei gleicher Last und gleicher Sollrampe.
#include "drive_loop.h"
#include "motor_model.h"
#include <stdio.h>
#include <string.h>

typedef struct {
  DriveLoop loop;
  MotorModel controlled;
  MotorModel open;
  int16_t open_pwm;
  double yaw_rad;
  double open_yaw_rad;
} Experiment;

static bool step(Experiment *run, bool enabled, bool load_right) {
  // Zuerst beide zurückliegenden Fenster abschließen. Erst danach die nächste PWM bestimmen.
  const WheelControl *wheels = &run->loop.wheels;
  if (!motor_model_step(&run->controlled, wheels->left.pwm.motor_counts,
                        wheels->right.pwm.motor_counts, load_right) ||
      !motor_model_step(&run->open, run->open_pwm, run->open_pwm, load_right))
    return false;

  const DriveLoopInput input = {.command = {.velocity_x_mps = 0.13134F, .motor_limit_pct = 100},
                                .enabled = enabled,
                                .has_ticks = true,
                                .left_ticks = run->controlled.left.ticks,
                                .right_ticks = run->controlled.right.ticks,
                                .elapsed_s = WHEEL_CONTROL_PERIOD_MS / 1000.0F};
  WheelSpeeds speeds;
  DriveVelocity velocity;
  if (!drive_loop_step(&run->loop, input) ||
      !diff_drive_speeds_from_ticks(run->open.left.ticks, run->open.right.ticks, input.elapsed_s,
                                    &speeds) ||
      !diff_drive_amr_velocity(speeds, &velocity))
    return false;

  // Die Vorsteuerung kennt nur die gemeinsame Geradeausrampe und die unbelasteten 10 rad/s.
  run->open_pwm = wheel_control_pwm(wheels->left.setpoint_radps / 10.0F).motor_counts;
  run->yaw_rad += (double)run->loop.measured.yaw_rate_radps * input.elapsed_s;
  run->open_yaw_rad += (double)velocity.yaw_rate_radps * input.elapsed_s;
  return true;
}

static void show_csv(const Experiment *run, int time_ms, int age_ms, bool enabled, bool loaded) {
  const DriveLoop *loop = &run->loop;
  const WheelLoop *left = &loop->wheels.left, *right = &loop->wheels.right;
  printf("%d,%d,%d,%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%d,%d,%.6f,%.6f\n",
         time_ms, age_ms, enabled, loaded, run->controlled.left.ticks, run->controlled.right.ticks,
         left->setpoint_radps, left->measured_radps, right->measured_radps,
         loop->reference.velocity_x_mps, loop->reference.yaw_rate_radps,
         loop->measured.velocity_x_mps, loop->measured.yaw_rate_radps,
         loop->filtered.velocity_x_mps, loop->filtered.yaw_rate_radps, left->pwm.motor_counts,
         right->pwm.motor_counts, run->open_pwm, run->yaw_rad, run->open_yaw_rad);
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

  // SENSOR_RANGE mit 0,5 m. Der Versatz legt den Timeout genau auf einen Reglertakt.
  const CanFrame frame = {.id = CAN_DISTANCE_ID, .length = 4, .data = {0, 0, 0, 0x3F}};
  Can01Sample sample = {0};
  int last_ms = -50;
  if (can_decode_distance(&frame, -last_ms, &sample) != CAN_DECODE_OK)
    return 1;
  Experiment run = {0};
  for (int time_ms = CAN01_CHECK_PERIOD_MS; time_ms <= 4000; time_ms += CAN01_CHECK_PERIOD_MS) {
    if (time_ms <= 2950 && time_ms - last_ms == CAN01_CYCLE_MS) {
      last_ms = time_ms;
      if (can_decode_distance(&frame, 0, &sample) != CAN_DECODE_OK)
        return 1;
    }
    const int age_ms = time_ms - last_ms;
    sample.sample_age_ms = age_ms;
    const bool enabled = can01_command_pct(sample, 100) != 0;
    if (time_ms % WHEEL_CONTROL_PERIOD_MS != 0)
      continue;

    const bool loaded = !no_load && time_ms > 1200 && time_ms <= 2400;
    if (!step(&run, enabled, loaded)) {
      fprintf(stderr, "Ungültiger Regelschritt bei %d ms\n", time_ms);
      return 1;
    }
    if (csv) {
      show_csv(&run, time_ms, age_ms, enabled, loaded);
    } else if (time_ms <= 80 || time_ms % 400 == 0 || time_ms == 1400 || time_ms == 2600 ||
               time_ms == 3180 || time_ms == 3220) {
      const char *phase = !enabled ? "Sperre" : (loaded ? "Last rechts" : "ohne Last");
      printf("%5d  %7.4f %7.4f  %4d/%-4d  %+8.4f   %+9.4f  %s\n", time_ms,
             run.loop.reference.velocity_x_mps, run.loop.filtered.velocity_x_mps,
             run.loop.wheels.left.pwm.motor_counts, run.loop.wheels.right.pwm.motor_counts,
             run.yaw_rad, run.open_yaw_rad, phase);
    }
  }
  return 0;
}
