// ju -- 29-Dez-26 -- test_kinematics.c
// KIN-01: feste Radziele aus den Radwegen je Sekunde, unabhängig vom Programm berechnet.
#include "diff_drive.h"
#include "wheel_control.h"
#include "cases.h"
#include <float.h>
#include <math.h>

static bool matches(WheelTargets pair, float left_radps, float right_radps) {
  return fabsf(pair.left_target_radps - left_radps) < 0.000004F &&
         fabsf(pair.right_target_radps - right_radps) < 0.000004F;
}

static bool zero_pair(WheelTargets pair) {
  return pair.left_target_radps == 0 && pair.right_target_radps == 0;
}

static bool verify(DriveCommand command, float left_radps, float right_radps) {
  WheelTargets pair;
  CHECK(diff_drive_amr_targets(command, &pair));
  if (!matches(pair, left_radps, right_radps)) {
    fprintf(stderr, "Soll L/R %.8g, %.8g rad/s. Ist %.8g, %.8g rad/s.\n", left_radps, right_radps,
            pair.left_target_radps, pair.right_target_radps);
    return false;
  }
  return true;
}

static bool rejected(DriveCommand command) {
  WheelTargets pair = {1, -2};
  CHECK(!diff_drive_amr_targets(command, &pair));
  CHECK(zero_pair(pair));
  return true;
}

static bool amr_dimensions(void) {
  const DriveGeometry geometry = diff_drive_amr_geometry();
  CHECK(geometry.wheel_radius_m == 0.032835F);
  CHECK(geometry.track_width_m == 0.178F);
  return true;
}

static bool still(void) {
  WheelTargets pair = {1, 2};
  CHECK(diff_drive_inverse(diff_drive_amr_geometry(), 0, 0, &pair) && zero_pair(pair));
  pair = (WheelTargets){3, 4};
  CHECK(diff_drive_amr_targets((DriveCommand){0, 0, 100}, &pair) && zero_pair(pair));
  return true;
}

static bool straight(void) {
  CHECK(verify((DriveCommand){0.13134F, 0, 100}, 4, 4));
  CHECK(verify((DriveCommand){-0.13134F, 0, 100}, -4, -4));
  return true;
}

static bool spin(void) {
  CHECK(verify((DriveCommand){0, 1, 100}, -2.710522F, 2.710522F));
  CHECK(verify((DriveCommand){0, -1, 100}, 2.710522F, -2.710522F));
  return true;
}

static bool arcs(void) {
  CHECK(verify((DriveCommand){0.178F, 1, 100}, 2.710522F, 8.131567F));
  CHECK(verify((DriveCommand){0.178F, -1, 100}, 8.131567F, 2.710522F));
  return true;
}

static bool pivot(void) {
  CHECK(verify((DriveCommand){0.089F, 1, 100}, 0, 5.421045F));
  CHECK(verify((DriveCommand){0.089F, -1, 100}, 5.421045F, 0));
  return true;
}

static bool reverse_arc(void) {
  CHECK(verify((DriveCommand){-0.178F, 1, 100}, -8.131567F, -2.710522F));
  CHECK(verify((DriveCommand){-0.178F, -1, 100}, -2.710522F, -8.131567F));
  return true;
}

static bool tight_turn(void) {
  // Der Drehpunkt liegt zwischen Achsmitte und linkem Rad.
  CHECK(verify((DriveCommand){0.05F, 1, 100}, -1.187757F, 4.233288F));
  return true;
}

static bool custom_geometry(void) {
  WheelTargets pair;
  CHECK(diff_drive_inverse((DriveGeometry){0.1F, 0.4F}, 1, 2, &pair));
  CHECK(matches(pair, 6, 14));
  CHECK(diff_drive_inverse((DriveGeometry){0.2F, 0.4F}, 1, 2, &pair));
  CHECK(matches(pair, 3, 7));
  return true;
}

static bool below_thresholds(void) {
  WheelTargets pair;
  CHECK(diff_drive_inverse(diff_drive_amr_geometry(), 0.009F, -0.009F, &pair));
  CHECK(matches(pair, 0.298492F, 0.249703F));
  const float below = nextafterf(0.01F, 0);
  CHECK(diff_drive_amr_targets((DriveCommand){below, -below, 100}, &pair));
  CHECK(zero_pair(pair));
  return true;
}

static bool threshold_equality(void) {
  CHECK(verify((DriveCommand){-0.01F, 0, 100}, -0.304553F, -0.304553F));
  CHECK(verify((DriveCommand){0, 0.01F, 100}, -0.027105F, 0.027105F));
  // Überschreitet nur eine Komponente die Schwelle, bleiben beide erhalten.
  CHECK(verify((DriveCommand){0.01F, 0.009F, 100}, 0.280158F, 0.328948F));
  CHECK(verify((DriveCommand){0, -0.01F, 50}, 0.0135526F, -0.0135526F));
  return true;
}

static bool half_limit(void) {
  CHECK(verify((DriveCommand){0.178F, 1, 50}, 1.355261F, 4.065783F));
  CHECK(verify((DriveCommand){-0.178F, -1, 50}, -1.355261F, -4.065783F));
  return true;
}

static bool clamp_percentage(void) {
  CHECK(verify((DriveCommand){0.13134F, 0, -1}, 0, 0));
  CHECK(verify((DriveCommand){0.13134F, 0, 0}, 0, 0));
  CHECK(verify((DriveCommand){0.13134F, 0, 12.5F}, 0.5F, 0.5F));
  CHECK(verify((DriveCommand){0.13134F, 0, 101}, 4, 4));
  return true;
}

static bool speed_boundary(void) {
  const float outside_mps = nextafterf(1.64175F, INFINITY);
  CHECK(verify((DriveCommand){1.64175F, 0, 100}, 50, 50));
  CHECK(verify((DriveCommand){-1.64175F, 0, 100}, -50, -50));
  CHECK(rejected((DriveCommand){outside_mps, 0, 100}));
  CHECK(rejected((DriveCommand){-outside_mps, 0, 100}));
  return true;
}

static bool pair_limit(void) {
  // Nur eine Seite überschreitet die Übungsgrenze. Das andere Ziel darf nicht übrig bleiben.
  CHECK(rejected((DriveCommand){1.6F, 1, 100}));
  CHECK(rejected((DriveCommand){1.6F, -1, 100}));
  CHECK(verify((DriveCommand){2, 0, 50}, 30.455307F, 30.455307F));
  return true;
}

static bool bad_geometry(void) {
  const float invalid[] = {0, -1, NAN, -INFINITY, INFINITY};
  for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
    WheelTargets pair = {1, 2};
    CHECK(!diff_drive_inverse((DriveGeometry){invalid[i], 1}, 1, 2, &pair));
    CHECK(zero_pair(pair));
    pair = (WheelTargets){1, 2};
    CHECK(!diff_drive_inverse((DriveGeometry){1, invalid[i]}, 1, 2, &pair));
    CHECK(zero_pair(pair));
  }
  return true;
}

static bool invalid_command(void) {
  const float invalid[] = {NAN, INFINITY, -INFINITY};
  for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
    CHECK(rejected((DriveCommand){invalid[i], 0, 100}));
    CHECK(rejected((DriveCommand){0, invalid[i], 0}));
    CHECK(rejected((DriveCommand){0, 0, invalid[i]}));
  }
  return true;
}

static bool overflow_and_null(void) {
  WheelTargets pair = {1, 2};
  CHECK(!diff_drive_inverse((DriveGeometry){FLT_MIN, 1}, 100, 0, &pair));
  CHECK(zero_pair(pair));
  CHECK(rejected((DriveCommand){FLT_MAX, 0, 1}));
  CHECK(!diff_drive_inverse(diff_drive_amr_geometry(), 0, 0, NULL));
  CHECK(!diff_drive_amr_targets((DriveCommand){0}, NULL));
  return true;
}

static bool control_step(WheelControl *drive, DriveCommand command, bool enabled) {
  WheelTargets pair;
  const bool valid = diff_drive_amr_targets(command, &pair);
  const WheelControlInput input = {.enabled = enabled && valid,
                                   .has_ticks = true,
                                   .left_target_radps = pair.left_target_radps,
                                   .right_target_radps = pair.right_target_radps,
                                   .elapsed_s = 0.02F};
  // Auch eine Sperre muss PID-01 erreichen, sonst bleibt die vorige PWM stehen.
  return wheel_control_step(drive, wheel_pid_amr_gains(), input) && valid;
}

static bool pivot_control(void) {
  WheelControl drive = {0};
  const DriveCommand command = {0.089F, 1, 100};
  CHECK(control_step(&drive, command, true));
  CHECK(control_step(&drive, command, true));
  CHECK(drive.left.setpoint_radps == 0 && drive.left.pwm.motor_counts == 0);
  CHECK(fabsf(drive.right.setpoint_radps - 0.2F) < 0.000001F && drive.right.pwm.motor_counts == 35);
  return true;
}

static bool stop_control(void) {
  WheelControl drive = {0};
  const DriveCommand spin_left = {0, 1, 100};
  const struct {
    DriveCommand command;
    bool enabled;
    bool valid;
  } stop[] = {
      {spin_left, false, true},
      {{0.009F, -0.009F, 100}, true, true},
      {{0, 1, 0}, true, true},
      {{0, NAN, 100}, true, false},
  };
  for (size_t i = 0; i < sizeof stop / sizeof stop[0]; ++i) {
    CHECK(control_step(&drive, spin_left, true));
    CHECK(control_step(&drive, spin_left, true));
    CHECK(drive.left.pwm.motor_counts == -35 && drive.right.pwm.motor_counts == 35);
    CHECK(control_step(&drive, stop[i].command, stop[i].enabled) == stop[i].valid);
    CHECK(drive.left.pwm.motor_counts == 0 && drive.right.pwm.motor_counts == 0);
    CHECK(drive.left.setpoint_radps == 0 && drive.right.setpoint_radps == 0);
    CHECK(drive.left.pid.integral == 0 && drive.right.pid.integral == 0);
  }
  return true;
}

int main(int argc, char **argv) {
  const TestCase cases[] = {
      {"K01", "AMR-Radius und Spurweite in Metern", amr_dimensions},
      {"K02", "Stillstand ersetzt beide alten Ziele", still},
      {"K03", "Vorwärts und rückwärts wie PID-01", straight},
      {"K04", "Auf der Stelle links und rechts drehen", spin},
      {"K05", "Linksbogen und spiegelbildlicher Rechtsbogen", arcs},
      {"K06", "Drehpunkt auf einem der beiden Räder", pivot},
      {"K07", "Rückwärtsfahrt mit beiden Gierrichtungen", reverse_arc},
      {"K08", "Enge Kurve mit rückwärts laufendem Innenrad", tight_turn},
      {"K09", "Freie Geometrie und doppelter Radius", custom_geometry},
      {"K10", "Reine Rechnung und Stopp unter beiden Schwellen", below_thresholds},
      {"K11", "Gleichheit an jeder Schwelle, vor dem Motorlimit", threshold_equality},
      {"K12", "Halbes Limit erhält das Drehzahlverhältnis", half_limit},
      {"K13", "Motorlimit begrenzen und Zwischenwert übernehmen", clamp_percentage},
      {"K14", "±50 rad/s und nächster größerer Geschwindigkeitsbetrag", speed_boundary},
      {"K15", "Beide Ziele erst nach dem Skalieren prüfen", pair_limit},
      {"K16", "Ungültiger Radius oder ungültige Spurweite", bad_geometry},
      {"K17", "NaN und Unendlichkeit in allen Befehlsfeldern", invalid_command},
      {"K18", "Bereichsüberlauf und fehlender Ausgabezeiger", overflow_and_null},
      {"K19", "PID-01 dreht nur das rechte Rad an", pivot_control},
      {"K20", "Sperre, kleiner Wunsch, Nulllimit und Fehler stoppen beide Regler", stop_control},
  };
  return run_cases(argc, argv, cases, sizeof cases / sizeof cases[0]);
}
