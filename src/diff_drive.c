// ju -- 29-Dez-26 -- diff_drive.c
#include "diff_drive.h"
#include "can_decode.h"
#include "drive_calibration.h"
#include <float.h>
#include <math.h>
#include <stddef.h>

DriveGeometry diff_drive_amr_geometry(void) {
  return (DriveGeometry){.wheel_radius_m = (float)(AMR_WHEEL_DIAMETER_M / 2.0),
                         .track_width_m = (float)AMR_TRACK_WIDTH_M};
}

bool diff_drive_inverse(DriveGeometry geometry, float velocity_x_mps, float yaw_rate_radps,
                        WheelTargets *targets) {
  if (targets == NULL)
    return false;
  *targets = (WheelTargets){0};
  if (!isfinite(geometry.wheel_radius_m) || geometry.wheel_radius_m <= 0.0F ||
      !isfinite(geometry.track_width_m) || geometry.track_width_m <= 0.0F ||
      !isfinite(velocity_x_mps) || !isfinite(yaw_rate_radps))
    return false;

  // Die halbe Spurweite ist der Hebelarm jedes Rads. In double rechnen, damit
  // auch bei extremen float-Eingaben die Bereichsprüfung vor dem Rückweg greift.
  const double offset_mps = 0.5 * geometry.track_width_m * yaw_rate_radps;
  const double left_radps = (velocity_x_mps - offset_mps) / geometry.wheel_radius_m;
  const double right_radps = (velocity_x_mps + offset_mps) / geometry.wheel_radius_m;
  if (!isfinite(left_radps) || !isfinite(right_radps) || fabs(left_radps) > FLT_MAX ||
      fabs(right_radps) > FLT_MAX)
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
