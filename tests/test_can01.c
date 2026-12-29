// ju -- 29-Dez-26 -- test_can01.c
/* Die Erwartungswerte stammen aus dem Lernplan. Sie sind unabhängig von der Implementierung. */
#include "can01.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

typedef struct {
  const char *id;
  Can01Sample sample;
  int requested_pct;
  int expected_pct;
} Can01Case;

static const Can01Case cases[] = {
    // ID   Empfang, gültig, Abstand [mm], Alter [ms], Wunsch [%], Soll [%]
    {"T01", {false, false, 0, 0}, 50, 0},
    {"T02", {true, true, 201, 249}, 50, 50},
    {"T03", {true, true, 200, 10}, 50, 0},
    {"T04", {true, true, 199, 10}, 50, 0},
    {"T05", {true, false, 500, 10}, 50, 0},
    {"T06", {true, true, 500, 250}, 50, 0},
    {"T07", {true, true, 500, 251}, 50, 0},
    // Alter seit dem letzten Empfang, auch wenn zwischendurch kein Rahmen eintrifft.
    {"T08", {true, true, 500, 50}, 50, 50},
    {"T09", {true, true, 500, 100}, 50, 50},
    {"T10", {true, true, 500, 120}, 50, 50},
    {"T11", {true, true, 500, 200}, 50, 50},
    {"T12", {true, true, 500, 240}, 50, 50},
    {"T13", {true, true, 500, 300}, 50, 0},
    {"Z01", {true, true, 201, 10}, 50, 50},
    {"Z02", {true, true, 500, 249}, 50, 50},
    {"Z03", {false, true, 500, 10}, 50, 0},
    // Die zusätzlichen Fälle prüfen den Vertrag dieser C17-Schnittstelle.
    {"E01", {true, true, 500, 10}, 37, 37},
    {"E02", {true, true, 500, -1}, 50, 0},
    {"E03", {true, true, 201, 0}, 100, 100},
    {"E04", {true, true, 500, 10}, -1, 0},
    {"E05", {true, true, 500, 10}, 101, 0},
    {"E06", {true, true, -1, 10}, 50, 0},
    {"E07", {true, true, 500, 10}, 0, 0},
    {"E08", {true, true, 500, INT64_MAX}, 50, 0},
};

int main(int argc, char **argv) {
  if (argc > 2) {
    fprintf(stderr, "Aufruf: %s [Fall-ID]\n", argv[0]);
    return 2;
  }
  size_t count = 0, failures = 0;
  printf("Fall Empfang  gültig  Abstand/mm            Alter/ms  Wunsch/%%  Soll/%%  Ist/%%\n");
  for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
    const Can01Case test = cases[i];
    if (argc == 2 && strcmp(argv[1], test.id) != 0)
      continue;

    const int actual_pct = can01_command_pct(test.sample, test.requested_pct);
    const bool passed = actual_pct == test.expected_pct;
    printf("%-4s %7d %7d %11" PRId32 " %19" PRId64 " %9d %7d %6d  %s\n", test.id,
           test.sample.has_sample, test.sample.is_sample_valid, test.sample.distance_mm,
           test.sample.sample_age_ms, test.requested_pct, test.expected_pct, actual_pct,
           passed ? "OK" : "FEHLER");
    ++count;
    if (!passed)
      ++failures;
  }
  if (count == 0) {
    fprintf(stderr, "Unbekannter CAN-01-Fall: %s\n", argv[1]);
    return 2;
  }
  printf("%zu von %zu CAN-01-Tests bestanden.\n", count - failures, count);
  return failures != 0;
}
