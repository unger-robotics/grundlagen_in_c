// ju -- 30-Dez-26 -- drive_loop.c
#include "drive_loop.h"
#include <stddef.h>

bool drive_loop_step(DriveLoop *loop, DriveLoopInput input) {
  if (loop == NULL)
    return false;

  DriveLoop next = {.wheels = loop->wheels};
  if (!diff_drive_amr_targets(input.command, &next.targets)) {
    *loop = (DriveLoop){0};
    return false;
  }
  if (!input.enabled)
    next.targets = (WheelTargets){0};

  const WheelControlInput sample = {.enabled = input.enabled,
                                    .has_ticks = input.has_ticks,
                                    .left_target_radps = next.targets.left_target_radps,
                                    .right_target_radps = next.targets.right_target_radps,
                                    .left_ticks = input.left_ticks,
                                    .right_ticks = input.right_ticks,
                                    .elapsed_s = input.elapsed_s};
  if (!wheel_control_step(&next.wheels, wheel_pid_amr_gains(), sample)) {
    *loop = (DriveLoop){0};
    return false;
  }

  // Der Soll-Ist-Vergleich muss Sperre und Motorlimit enthalten. Für die Lage
  // zählen die ungefilterten Radwege, für die beiden PI-Regler die geglätteten Werte.
  const WheelSpeeds target = {next.targets.left_target_radps, next.targets.right_target_radps};
  const WheelSpeeds raw = {next.wheels.left.raw_radps, next.wheels.right.raw_radps};
  const WheelSpeeds filtered = {next.wheels.left.measured_radps, next.wheels.right.measured_radps};
  if (!diff_drive_amr_velocity(target, &next.reference) ||
      !diff_drive_amr_velocity(raw, &next.measured) ||
      !diff_drive_amr_velocity(filtered, &next.filtered)) {
    *loop = (DriveLoop){0};
    return false;
  }
  *loop = next;
  return true;
}
