// ju -- 30-Dez-26 -- drive_experiment.c
#include "drive_experiment.h"

// SENSOR_RANGE mit 0,5 m. Der Versatz legt den Timeout genau auf einen Reglertakt.
static const CanFrame frame = {.id = CAN_DISTANCE_ID, .length = 4, .data = {0, 0, 0, 0x3F}};

bool drive_experiment_start(DriveExperiment *run, bool with_load) {
  if (!run)
    return false;
  *run = (DriveExperiment){.with_load = with_load};
  if (can_decode_distance(&frame, 50, &run->sample) != CAN_DECODE_OK)
    return false;
  run->enabled = can01_command_pct(run->sample, 100) != 0;
  return true;
}

bool drive_experiment_step(DriveExperiment *run) {
  if (!run || run->time_ms >= DRIVE_EXPERIMENT_DURATION_MS)
    return false;

  // Bis 2 950 ms alle 100 ms ein Telegramm, danach nur noch das Alter fortschreiben.
  do {
    run->time_ms += CAN01_CHECK_PERIOD_MS;
    run->sample.sample_age_ms += CAN01_CHECK_PERIOD_MS;
    if (run->time_ms <= 2950 && run->sample.sample_age_ms == CAN01_CYCLE_MS &&
        can_decode_distance(&frame, 0, &run->sample) != CAN_DECODE_OK)
      return false;
    run->enabled = can01_command_pct(run->sample, 100) != 0;
  } while (run->time_ms % WHEEL_CONTROL_PERIOD_MS != 0);

  run->loaded = run->with_load && run->time_ms > 1200 && run->time_ms <= 2400;
  // Zuerst beide zurückliegenden Fenster abschließen. Erst danach die nächste PWM bestimmen.
  const WheelControl *wheels = &run->loop.wheels;
  if (!motor_model_step(&run->controlled, wheels->left.pwm.motor_counts,
                        wheels->right.pwm.motor_counts, run->loaded) ||
      !motor_model_step(&run->open, run->open_pwm, run->open_pwm, run->loaded))
    return false;

  const DriveLoopInput input = {.command = {.velocity_x_mps = 0.13134F, .motor_limit_pct = 100},
                                .enabled = run->enabled,
                                .has_ticks = true,
                                .left_ticks = run->controlled.left.ticks,
                                .right_ticks = run->controlled.right.ticks,
                                .elapsed_s = WHEEL_CONTROL_PERIOD_MS / 1000.0F};
  WheelSpeeds speeds;
  if (!drive_loop_step(&run->loop, input) ||
      !diff_drive_speeds_from_ticks(run->open.left.ticks, run->open.right.ticks, input.elapsed_s,
                                    &speeds) ||
      !diff_drive_amr_velocity(speeds, &run->open_velocity))
    return false;

  // Die Vorsteuerung kennt nur die gemeinsame Geradeausrampe und die unbelasteten 10 rad/s.
  run->open_pwm = wheel_control_pwm(wheels->left.setpoint_radps / 10.0F).motor_counts;
  run->yaw_rad += (double)run->loop.measured.yaw_rate_radps * input.elapsed_s;
  run->open_yaw_rad += (double)run->open_velocity.yaw_rate_radps * input.elapsed_s;
  return true;
}
