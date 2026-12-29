// ju -- 29-Dez-26 -- kinematics_demo.c
#include "diff_drive.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static bool parse_number(const char *text, float *value) {
  char *end;
  errno = 0;
  *value = strtof(text, &end);
  return errno == 0 && end != text && *end == '\0' && isfinite(*value);
}

static bool show_targets(DriveCommand command, const char *maneuver) {
  WheelTargets raw, targets;
  if (!diff_drive_inverse(diff_drive_amr_geometry(), command.velocity_x_mps, command.yaw_rate_radps,
                          &raw) ||
      !diff_drive_amr_targets(command, &targets)) {
    fputs("Kein gültiges Radpaar. Prüfe den Zahlenbereich und das Ziel von maximal ±50 rad/s.\n",
          stderr);
    return false;
  }
  // Auch knapp unter der Stoppschwelle muss z. B. 0,0099 von 0,01 unterscheidbar bleiben.
  printf("%9.7g %9.7g %7.5g %10.5f %10.5f %10.5f %10.5f  %s\n", command.velocity_x_mps,
         command.yaw_rate_radps, command.motor_limit_pct, raw.left_target_radps,
         raw.right_target_radps, targets.left_target_radps, targets.right_target_radps, maneuver);
  return true;
}

int main(int argc, char **argv) {
  DriveCommand request = {.motor_limit_pct = 100.0F};
  if (argc != 1 && ((argc != 3 && argc != 4) || !parse_number(argv[1], &request.velocity_x_mps) ||
                    !parse_number(argv[2], &request.yaw_rate_radps) ||
                    (argc == 4 && !parse_number(argv[3], &request.motor_limit_pct)))) {
    fprintf(stderr, "Aufruf: %s [v_mps gierrate_radps [motorlimit_pct]] (Dezimalpunkt)\n", argv[0]);
    return 2;
  }
  puts("KIN-01 · AMR · Radwerte in rad/s vor der Rampe von PID-01");
  puts("  v [m/s] Ω [rad/s] Limit/%      Roh L      Roh R     Ziel L     Ziel R  Manöver");
  if (argc != 1) {
    if (request.motor_limit_pct < 0 || request.motor_limit_pct > 100)
      puts("Das angeforderte Motorlimit wird auf den Bereich von 0 bis 100 % begrenzt.");
    return show_targets(request, "Eigene Eingabe") ? 0 : 1;
  }

  const struct {
    DriveCommand command;
    const char *maneuver;
  } examples[] = {
      {{0, 0, 100}, "Stillstand"},
      {{0.13134F, 0, 100}, "Geradeaus wie PID-01"},
      {{-0.13134F, 0, 100}, "Rückwärts"},
      {{0, 1, 100}, "Auf der Stelle links"},
      {{0, -1, 100}, "Auf der Stelle rechts"},
      {{0.178F, 1, 100}, "Linksbogen"},
      {{0.178F, -1, 100}, "Rechtsbogen"},
      {{0.089F, 1, 100}, "Um das linke Rad"},
      {{0.178F, 1, 50}, "Linksbogen mit halbem Tempo"},
      {{0.009F, -0.009F, 100}, "Unter beiden Stoppschwellen"},
  };
  for (size_t i = 0; i < sizeof examples / sizeof examples[0]; ++i)
    if (!show_targets(examples[i].command, examples[i].maneuver))
      return 1;
  return 0;
}
