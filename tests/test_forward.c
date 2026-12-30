// ju -- 30-Dez-26 -- test_forward.c
// KIN-02: Sollwerte über Umfangsgeschwindigkeiten und Radwege separat nachgerechnet.
#include "diff_drive.h"
#include "wheel_control.h"
#include "cases.h"
#include <float.h>
#include <math.h>

static bool zero_velocity(DriveVelocity velocity) {
  return velocity.velocity_x_mps == 0 && velocity.yaw_rate_radps == 0;
}

static bool check_velocity(DriveVelocity actual, double expected_mps, double expected_radps) {
  if (fabs(actual.velocity_x_mps - expected_mps) <= 2e-7 &&
      fabs(actual.yaw_rate_radps - expected_radps) <= 2e-6)
    return true;
  fprintf(stderr, "Soll %.9g m/s, %.9g rad/s. Ist %.9g m/s, %.9g rad/s.\n", expected_mps,
          expected_radps, actual.velocity_x_mps, actual.yaw_rate_radps);
  return false;
}

static bool check_amr(WheelSpeeds speeds, double expected_mps, double expected_radps) {
  DriveVelocity velocity;
  CHECK(diff_drive_amr_velocity(speeds, &velocity));
  return check_velocity(velocity, expected_mps, expected_radps);
}

static bool rejected(WheelSpeeds speeds) {
  DriveVelocity velocity = {1, 2};
  CHECK(!diff_drive_amr_velocity(speeds, &velocity));
  CHECK(zero_velocity(velocity));
  return true;
}

static bool still(void) {
  DriveVelocity velocity = {1, 2};
  CHECK(diff_drive_amr_velocity((WheelSpeeds){0, 0}, &velocity));
  CHECK(zero_velocity(velocity));
  return true;
}

static bool straight(void) {
  CHECK(check_amr((WheelSpeeds){4, 4}, 0.13134, 0));
  CHECK(check_amr((WheelSpeeds){-4, -4}, -0.13134, 0));
  return true;
}

static bool spin(void) {
  CHECK(check_amr((WheelSpeeds){-2, 2}, 0, 0.737865169));
  CHECK(check_amr((WheelSpeeds){2, -2}, 0, -0.737865169));
  return true;
}

static bool arcs(void) {
  CHECK(check_amr((WheelSpeeds){2, 6}, 0.13134, 0.737865169));
  CHECK(check_amr((WheelSpeeds){6, 2}, 0.13134, -0.737865169));
  CHECK(check_amr((WheelSpeeds){-6, -2}, -0.13134, 0.737865169));
  CHECK(check_amr((WheelSpeeds){-2, 6}, 0.06567, 1.475730337));
  return true;
}

static bool pivot(void) {
  CHECK(check_amr((WheelSpeeds){0, 4}, 0.06567, 0.737865169));
  CHECK(check_amr((WheelSpeeds){4, 0}, 0.06567, -0.737865169));
  return true;
}

static bool coasting(void) {
  // Bei identischem Zahlenwert stoppt ein neuer Wunsch, die Messung zeigt weiter Bewegung.
  DriveVelocity velocity;
  CHECK(diff_drive_amr_velocity((WheelSpeeds){0.2F, 0.2F}, &velocity));
  CHECK(check_velocity(velocity, 0.006567, 0));
  WheelTargets targets;
  const DriveCommand command = {velocity.velocity_x_mps, velocity.yaw_rate_radps, 100};
  CHECK(diff_drive_amr_targets(command, &targets));
  CHECK(targets.left_target_radps == 0 && targets.right_target_radps == 0);
  return true;
}

static bool custom_geometry(void) {
  DriveVelocity velocity;
  const WheelSpeeds pair = {6, 14};
  CHECK(diff_drive_forward((DriveGeometry){0.1F, 0.4F}, pair, &velocity));
  CHECK(check_velocity(velocity, 1, 2));
  CHECK(diff_drive_forward((DriveGeometry){0.1F, 0.8F}, pair, &velocity));
  CHECK(check_velocity(velocity, 1, 1));
  CHECK(diff_drive_forward((DriveGeometry){0.2F, 0.4F}, pair, &velocity));
  CHECK(check_velocity(velocity, 2, 4));
  return true;
}

static bool speed_limits(void) {
  CHECK(check_amr((WheelSpeeds){50, 50}, 1.64175, 0));
  CHECK(check_amr((WheelSpeeds){50, -50}, 0, -18.44662921));
  CHECK(check_amr((WheelSpeeds){-50, 50}, 0, 18.44662921));
  const float outside = nextafterf(50, INFINITY);
  CHECK(rejected((WheelSpeeds){outside, 0}));
  CHECK(rejected((WheelSpeeds){0, -outside}));
  DriveVelocity velocity;
  CHECK(diff_drive_forward(diff_drive_amr_geometry(), (WheelSpeeds){60, 60}, &velocity));
  CHECK(check_velocity(velocity, 1.9701, 0));
  return true;
}

static bool invalid_geometry(void) {
  const float invalid[] = {0, -1, NAN, -INFINITY, INFINITY};
  for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
    DriveVelocity velocity = {1, 2};
    const WheelSpeeds pair = {2, 6};
    CHECK(!diff_drive_forward((DriveGeometry){invalid[i], 1}, pair, &velocity));
    CHECK(zero_velocity(velocity));
    velocity = (DriveVelocity){1, 2};
    CHECK(!diff_drive_forward((DriveGeometry){1, invalid[i]}, pair, &velocity));
    CHECK(zero_velocity(velocity));
  }
  return true;
}

static bool invalid_speeds(void) {
  const float invalid[] = {NAN, INFINITY, -INFINITY};
  for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
    CHECK(rejected((WheelSpeeds){invalid[i], 1}));
    CHECK(rejected((WheelSpeeds){1, invalid[i]}));
    DriveVelocity velocity = {1, 2};
    CHECK(!diff_drive_forward(diff_drive_amr_geometry(), (WheelSpeeds){1, invalid[i]}, &velocity));
    CHECK(zero_velocity(velocity));
  }
  return true;
}

static bool numeric_limits(void) {
  DriveVelocity velocity;
  const WheelSpeeds large = {FLT_MAX, FLT_MAX};
  CHECK(diff_drive_forward((DriveGeometry){0.5F, 1}, large, &velocity));
  CHECK(velocity.velocity_x_mps == FLT_MAX / 2 && velocity.yaw_rate_radps == 0);
  CHECK(!diff_drive_forward((DriveGeometry){2, 1}, large, &velocity));
  CHECK(zero_velocity(velocity));
  velocity = (DriveVelocity){1, 2};
  CHECK(!diff_drive_forward((DriveGeometry){1, FLT_MIN}, (WheelSpeeds){0, 10}, &velocity));
  CHECK(zero_velocity(velocity));
  CHECK(!diff_drive_forward(diff_drive_amr_geometry(), large, NULL));
  CHECK(!diff_drive_amr_velocity((WheelSpeeds){0, 0}, NULL));
  return true;
}

static bool round_trip(void) {
  // Ohne Motorlimit und Stoppschwellen müssen die beiden Abbildungen einander umkehren.
  for (int l = -50; l <= 50; ++l) {
    for (int r = -50; r <= 50; ++r) {
      const WheelSpeeds measured = {(float)l, (float)r};
      DriveVelocity velocity;
      WheelTargets reconstructed;
      CHECK(diff_drive_amr_velocity(measured, &velocity));
      CHECK(diff_drive_inverse(diff_drive_amr_geometry(), velocity.velocity_x_mps,
                               velocity.yaw_rate_radps, &reconstructed));
      CHECK(fabsf(reconstructed.left_target_radps - measured.left_radps) <= 0.000005F);
      CHECK(fabsf(reconstructed.right_target_radps - measured.right_radps) <= 0.000005F);
    }
  }
  return true;
}

static bool scaled_command(void) {
  WheelTargets targets;
  CHECK(diff_drive_amr_targets((DriveCommand){0.178F, 1, 50}, &targets));
  // Nur in dieser Gegenprobe werden die Sollwerte als ideal erreichte Drehzahlen eingesetzt.
  CHECK(
      check_amr((WheelSpeeds){targets.left_target_radps, targets.right_target_radps}, 0.089, 0.5));
  return true;
}

static CanFrame wheel_frame(void) {
  return (CanFrame){.id = 0x210, .length = 8, .data = {0, 0, 0, 0x40, 0, 0, 0xC0, 0x40}};
}

static bool from_can(void) {
  CanFrame frame = wheel_frame();
  WheelSpeeds speeds;
  CHECK(can_decode_wheels(&frame, &speeds) == CAN_DECODE_OK);
  CHECK(check_amr(speeds, 0.13134, 0.737865169));
  return true;
}

static bool bad_can(void) {
  CanFrame frame = wheel_frame();
  WheelSpeeds speeds = {2, 6};
  frame.length = 7;
  CHECK(can_decode_wheels(&frame, &speeds) == CAN_DECODE_BAD_LENGTH);
  CHECK(speeds.left_radps == 0 && speeds.right_radps == 0);
  frame.length = 8;
  frame.data[7] = 0x7F; // Rechts NaN. Ohne CAN_DECODE_OK darf keine Bewegung berechnet werden.
  CHECK(can_decode_wheels(&frame, &speeds) == CAN_DECODE_INVALID_SIGNAL);
  CHECK(speeds.left_radps == 0 && speeds.right_radps == 0);
  return true;
}

static bool equal_ticks(void) {
  WheelSpeeds speeds;
  CHECK(diff_drive_speeds_from_ticks(10, 10, 0.02F, &speeds));
  CHECK(fabsf(speeds.left_radps - 4.196624F) < 1e-6F);
  CHECK(fabsf(speeds.right_radps - 4.204487F) < 1e-6F);
  CHECK(check_amr(speeds, 0.137925238, 0.001450468));
  CHECK(diff_drive_speeds_from_ticks(-10, -10, 0.02F, &speeds));
  CHECK(check_amr(speeds, -0.137925238, -0.001450468));
  return true;
}

static bool duration(void) {
  WheelSpeeds speeds;
  CHECK(diff_drive_speeds_from_ticks(10, 9, 0.02F, &speeds));
  CHECK(check_amr(speeds, 0.131022521, -0.076108144));
  CHECK(diff_drive_speeds_from_ticks(10, 9, 0.04F, &speeds));
  CHECK(check_amr(speeds, 0.065511261, -0.038054072));
  CHECK(diff_drive_speeds_from_ticks(0, 0, 0.001F, &speeds));
  CHECK(check_amr(speeds, 0, 0));
  CHECK(diff_drive_speeds_from_ticks(0, 0, 0.1F, &speeds));
  return true;
}

static bool invalid_duration(void) {
  const float invalid[] = {0, -1, nextafterf(0.001F, 0), nextafterf(0.1F, INFINITY), NAN, INFINITY};
  for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
    WheelSpeeds speeds = {1, 2};
    CHECK(!diff_drive_speeds_from_ticks(1, 2, invalid[i], &speeds));
    CHECK(speeds.left_radps == 0 && speeds.right_radps == 0);
  }
  CHECK(!diff_drive_speeds_from_ticks(1, 2, 0.02F, NULL));
  return true;
}

static bool tick_limits(void) {
  WheelSpeeds speeds;
  // Wegen der verschiedenen Kalibrierungen sind 119 Ticks in 20 ms nur links plausibel.
  CHECK(diff_drive_speeds_from_ticks(119, 118, 0.02F, &speeds));
  CHECK(!diff_drive_speeds_from_ticks(119, 119, 0.02F, &speeds));
  CHECK(speeds.left_radps == 0 && speeds.right_radps == 0);
  CHECK(!diff_drive_speeds_from_ticks(INT32_MIN, 1, 0.02F, &speeds));
  CHECK(!diff_drive_speeds_from_ticks(1, INT32_MAX, 0.02F, &speeds));
  return true;
}

static bool raw_and_filtered(void) {
  WheelControl drive = {0};
  const WheelControlInput input = {
      .has_ticks = true, .left_ticks = 10, .right_ticks = 9, .elapsed_s = 0.02F};
  // Der AMR meldet über 0x210 die geglätteten Werte, lokal verwendet er das rohe Paar.
  WheelSpeeds raw;
  CHECK(diff_drive_speeds_from_ticks(10, 9, input.elapsed_s, &raw));
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  const WheelSpeeds filtered = {drive.left.measured_radps, drive.right.measured_radps};
  CHECK(check_amr(raw, 0.131022521, -0.076108144));
  CHECK(check_amr(filtered, 0.039306756, -0.022832443));
  return true;
}

int main(int argc, char **argv) {
  const TestCase cases[] = {
      {"F01", "Stillstand ersetzt beide alten Werte", still},
      {"F02", "Geradeaus vorwärts und rückwärts", straight},
      {"F03", "Gegenlauf und Drehrichtung", spin},
      {"F04", "Linksbogen, Rechtsbogen, Rückwärtsfahrt und enger Bogen", arcs},
      {"F05", "Drehpunkt am linken oder rechten Rad", pivot},
      {"F06", "Ausrollen unter der Stoppschwelle des Fahrwunsches", coasting},
      {"F07", "Andere Spurweite und anderer Radius", custom_geometry},
      {"F08", "Grenze ±50 rad/s und nächstgrößerer Betrag", speed_limits},
      {"F09", "Ungültige Geometrie", invalid_geometry},
      {"F10", "Ungültige Raddrehzahlen", invalid_speeds},
      {"F11", "Große Zwischenwerte, Überlauf und fehlende Ausgabe", numeric_limits},
      {"F12", "10201 Radpaare vorwärts und invers umrechnen", round_trip},
      {"F13", "KIN-01 mit halbem Motorlimit zurückrechnen", scaled_command},
      {"F14", "CAN 0x210 mit +2 und +6 rad/s", from_can},
      {"F15", "Falsche Nutzlänge und ungültiges rechtes Rad", bad_can},
      {"F16", "Gleiche Tickzahlen bei ungleicher Kalibrierung", equal_ticks},
      {"F17", "Doppelte Dauer und beide Zeitgrenzen", duration},
      {"F18", "Unzulässiges Zeitfenster oder fehlende Ausgabe", invalid_duration},
      {"F19", "Plausibilität je Encoder und extreme Zählerdifferenzen", tick_limits},
      {"F20", "Lokale Rohwerte und Messfilter von PID-01", raw_and_filtered},
  };
  return run_cases(argc, argv, cases, sizeof cases / sizeof cases[0]);
}
