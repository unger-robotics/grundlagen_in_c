// ju -- 30-Dez-26 -- forward_demo.c
#include "diff_drive.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool parse_number(const char *text, float *value) {
  char *end;
  errno = 0;
  *value = strtof(text, &end);
  return errno == 0 && end != text && *end == '\0' && isfinite(*value);
}

static bool parse_ticks(const char *text, int32_t *ticks) {
  char *end;
  errno = 0;
  const long value = strtol(text, &end, 10);
  if (errno != 0 || end == text || *end != '\0' || value < INT32_MIN || value > INT32_MAX)
    return false;
  *ticks = (int32_t)value;
  return true;
}

static bool show_velocity(WheelSpeeds speeds, const char *source) {
  DriveVelocity velocity;
  if (!diff_drive_amr_velocity(speeds, &velocity)) {
    fputs("Ungültiges Messpaar. Jedes Rad muss zwischen −50 und +50 rad/s liegen.\n", stderr);
    return false;
  }
  printf("%11.6f %11.6f %11.6f %12.6f  %s\n", speeds.left_radps, speeds.right_radps,
         velocity.velocity_x_mps, velocity.yaw_rate_radps, source);
  return true;
}

static int examples(void) {
  const struct {
    WheelSpeeds speeds;
    const char *maneuver;
  } samples[] = {
      {{0, 0}, "Stillstand"},
      {{4, 4}, "Geradeaus"},
      {{-4, -4}, "Rückwärts"},
      {{-2, 2}, "Auf der Stelle links"},
      {{2, -2}, "Auf der Stelle rechts"},
      {{0, 4}, "Um das linke Rad"},
      {{2, 6}, "Linksbogen"},
      {{6, 2}, "Rechtsbogen"},
      {{-6, -2}, "Rückwärts mit positiver Gierrate"},
      {{0.2F, 0.2F}, "Langsames Ausrollen"},
  };
  for (size_t i = 0; i < sizeof samples / sizeof samples[0]; ++i)
    if (!show_velocity(samples[i].speeds, samples[i].maneuver))
      return 1;

  // Zwei unabhängige Beispiele. Nur ein gültiger Rahmen liefert ein Messpaar.
  const CanFrame frame = {
      .id = CAN_WHEEL_ID, .length = 8, .data = {0, 0, 0, 0x40, 0, 0, 0xC0, 0x40}};
  WheelSpeeds speeds;
  if (can_decode_wheels(&frame, &speeds) != CAN_DECODE_OK ||
      !show_velocity(speeds, "CAN 0x210 (Beispieldaten)"))
    return 1;
  if (!diff_drive_speeds_from_ticks(10, 10, 0.02F, &speeds) ||
      !show_velocity(speeds, "Encoder 10/10 Ticks in 20 ms"))
    return 1;
  return 0;
}

int main(int argc, char **argv) {
  WheelSpeeds speeds;
  const char *source = "Eigene Drehzahlen";
  if (argc == 5 && strcmp(argv[1], "--ticks") == 0) {
    int32_t left_ticks, right_ticks;
    float elapsed_ms;
    if (!parse_ticks(argv[2], &left_ticks) || !parse_ticks(argv[3], &right_ticks) ||
        !parse_number(argv[4], &elapsed_ms)) {
      fputs("Erwartet werden ganze Ticks links und rechts sowie die Dauer in ms.\n", stderr);
      return 2;
    }
    if (!diff_drive_speeds_from_ticks(left_ticks, right_ticks, elapsed_ms / 1000.0F, &speeds)) {
      fputs("Ungültiges Encoderfenster. Erlaubt sind 1 bis 100 ms und je Rad ±50 rad/s.\n", stderr);
      return 1;
    }
    source = "Eigene Encoderwerte";
  } else if (argc != 1 && (argc != 3 || !parse_number(argv[1], &speeds.left_radps) ||
                           !parse_number(argv[2], &speeds.right_radps))) {
    fprintf(stderr, "Aufruf: %s [links_radps rechts_radps | --ticks links rechts dauer_ms]\n",
            argv[0]);
    return 2;
  }
  puts("KIN-02 · AMR · Vorwärtskinematik an der Achsmitte");
  puts("  L [rad/s]   R [rad/s]     v [m/s]    Ω [rad/s]  Beispiel");
  if (argc == 1)
    return examples();
  return show_velocity(speeds, source) ? 0 : 1;
}
