// ju -- 30-Dez-26 -- diff_drive.c
#include "diff_drive.h"
#include "drive_calibration.h"
#include "wheel_pid.h"
#include <float.h>
#include <math.h>
#include <stddef.h>

DriveGeometry diff_drive_amr_geometry(void) {
  return (DriveGeometry){.wheel_radius_m = (float)(AMR_WHEEL_DIAMETER_M / 2.0),
                         .track_width_m = (float)AMR_TRACK_WIDTH_M};
}

static bool valid_geometry(DriveGeometry geometry) {
  return isfinite(geometry.wheel_radius_m) && geometry.wheel_radius_m > 0.0F &&
         isfinite(geometry.track_width_m) && geometry.track_width_m > 0.0F;
}

static bool fits_float(double value) { return isfinite(value) && fabs(value) <= FLT_MAX; }

bool diff_drive_inverse(DriveGeometry geometry, float velocity_x_mps, float yaw_rate_radps,
                        WheelTargets *targets) {
  if (targets == NULL)
    return false;
  *targets = (WheelTargets){0};
  if (!valid_geometry(geometry) || !isfinite(velocity_x_mps) || !isfinite(yaw_rate_radps))
    return false;

  // Die halbe Spurweite ist der Hebelarm jedes Rads. In double rechnen, damit
  // auch bei extremen float-Eingaben die Bereichsprüfung vor dem Rückweg greift.
  const double offset_mps = 0.5 * geometry.track_width_m * yaw_rate_radps;
  const double left_radps = (velocity_x_mps - offset_mps) / geometry.wheel_radius_m;
  const double right_radps = (velocity_x_mps + offset_mps) / geometry.wheel_radius_m;
  if (!fits_float(left_radps) || !fits_float(right_radps))
    return false;

  *targets = (WheelTargets){(float)left_radps, (float)right_radps};
  return true;
}

bool diff_drive_amr_targets(DriveCommand command, WheelTargets *targets) {
  if (targets == NULL)
    return false;
  *targets = (WheelTargets){0};
  if (!isfinite(command.motor_limit_pct))
    return false;

  // Drive 4.3.0 prüft beide Fahrzeuggrößen vor der Skalierung. Ein reiner Drehwunsch bleibt aktiv.
  if (fabsf(command.velocity_x_mps) < DIFF_DRIVE_STOP_MPS &&
      fabsf(command.yaw_rate_radps) < DIFF_DRIVE_STOP_RADPS)
    return true;

  WheelTargets raw;
  if (!diff_drive_inverse(diff_drive_amr_geometry(), command.velocity_x_mps, command.yaw_rate_radps,
                          &raw))
    return false;

  const float limit_pct = fminf(100.0F, fmaxf(0.0F, command.motor_limit_pct));
  if (limit_pct == 0.0F)
    return true;
  const float scale = limit_pct / 100.0F;
  const float left_radps = raw.left_target_radps * scale;
  const float right_radps = raw.right_target_radps * scale;
  // PID-01 prüft das ganze Zielpaar. Einseitiges Abschneiden würde den Kurvenradius ändern.
  if (fabsf(left_radps) > CAN_WHEEL_LIMIT_RADPS || fabsf(right_radps) > CAN_WHEEL_LIMIT_RADPS)
    return false;

  *targets = (WheelTargets){left_radps, right_radps};
  return true;
}

bool diff_drive_forward(DriveGeometry geometry, WheelSpeeds speeds, DriveVelocity *velocity) {
  if (velocity == NULL)
    return false;
  *velocity = (DriveVelocity){0};
  if (!valid_geometry(geometry) || !isfinite(speeds.left_radps) || !isfinite(speeds.right_radps))
    return false;

  // Vor dem Addieren auf double erweitern. Auch bei zwei großen float-Werten
  // kann die Geschwindigkeit der Achsmitte noch darstellbar sein.
  const double left_radps = speeds.left_radps;
  const double right_radps = speeds.right_radps;
  const double velocity_x_mps = geometry.wheel_radius_m * (left_radps + right_radps) / 2.0;
  const double yaw_rate_radps =
      geometry.wheel_radius_m * (right_radps - left_radps) / geometry.track_width_m;
  if (!fits_float(velocity_x_mps) || !fits_float(yaw_rate_radps))
    return false;

  *velocity = (DriveVelocity){(float)velocity_x_mps, (float)yaw_rate_radps};
  return true;
}

static bool valid_amr_speeds(WheelSpeeds speeds) {
  return fabsf(speeds.left_radps) <= CAN_WHEEL_LIMIT_RADPS &&
         fabsf(speeds.right_radps) <= CAN_WHEEL_LIMIT_RADPS;
}

bool diff_drive_amr_velocity(WheelSpeeds speeds, DriveVelocity *velocity) {
  if (!valid_amr_speeds(speeds)) {
    if (velocity != NULL)
      *velocity = (DriveVelocity){0};
    return false;
  }
  // Beim Ausrollen sind Messwerte auch unterhalb der Befehlsschwellen relevant.
  return diff_drive_forward(diff_drive_amr_geometry(), speeds, velocity);
}

bool diff_drive_speeds_from_ticks(int32_t left_ticks, int32_t right_ticks, float elapsed_s,
                                  WheelSpeeds *speeds) {
  if (speeds == NULL)
    return false;
  *speeds = (WheelSpeeds){0};
  if (!isfinite(elapsed_s) || elapsed_s < WHEEL_PID_MIN_STEP_S || elapsed_s > WHEEL_PID_MAX_STEP_S)
    return false;

  // Die Quadratur ist in den beiden Kalibrierwerten bereits berücksichtigt.
  const float turn_rad = 6.283185307179586F;
  const WheelSpeeds raw = {
      .left_radps = ((float)left_ticks / (float)AMR_LEFT_TICKS_PER_REV) * turn_rad / elapsed_s,
      .right_radps = ((float)right_ticks / (float)AMR_RIGHT_TICKS_PER_REV) * turn_rad / elapsed_s};
  if (!valid_amr_speeds(raw))
    return false;
  *speeds = raw;
  return true;
}
