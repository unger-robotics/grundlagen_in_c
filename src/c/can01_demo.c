// ju -- 29-Dez-26 -- can01_demo.c
/* Synthetischer Zeitverlauf. Der Test läuft ohne Uhr, CAN-Bus und Motor. */
#include "can01.h"
#include <inttypes.h>
#include <stdio.h>

typedef struct {
  int64_t received_at_ms;
  bool is_valid;
} Reception;

int main(void) {
  // Nach dem regulären Empfang folgen Jitter, ein Ausfall mit Jitter,
  // zwei Ausfälle, die Rückkehr eines gültigen Werts und ein fehlendes Echo.
  const Reception arrivals[] = {{3, true},   {103, true}, {223, true},
                                {463, true}, {763, true}, {863, false}};
  const size_t count = sizeof arrivals / sizeof arrivals[0];
  size_t next = 0;
  Can01Sample sample = {0};
  int previous_pct = 0;

  printf("Zyklus %d ms, Timeout %d ms, Prüftakt %d ms\n", CAN01_CYCLE_MS, CAN01_TIMEOUT_MS,
         CAN01_CHECK_PERIOD_MS);
  for (int64_t now_ms = 0; now_ms <= 870; now_ms += CAN01_CHECK_PERIOD_MS) {
    // Zwischen zwei Prüfungen liegt in dieser Reihe höchstens ein Empfang.
    const bool has_new_sample = next < count && arrivals[next].received_at_ms <= now_ms;
    if (has_new_sample) {
      sample.has_sample = true;
      sample.is_sample_valid = arrivals[next].is_valid;
      sample.distance_mm = sample.is_sample_valid ? 500 : 0;
      ++next;
    }
    if (!sample.has_sample) {
      printf("t=%" PRId64 " ms, kein Empfang, Sollwert=%d %%\n", now_ms,
             can01_command_pct(sample, 37));
      continue;
    }

    // Die Uhr läuft auch bei ausbleibenden Telegrammen weiter.
    const int64_t received_at_ms = arrivals[next - 1].received_at_ms;
    sample.sample_age_ms = now_ms - received_at_ms;
    const int command_pct = can01_command_pct(sample, 37);

    // Ausgewählte Aufrufe zeigen, insbesondere die letzte Prüfung vor dem Timeout.
    const bool last_before_timeout =
        sample.sample_age_ms < CAN01_TIMEOUT_MS &&
        sample.sample_age_ms + CAN01_CHECK_PERIOD_MS >= CAN01_TIMEOUT_MS;
    if (has_new_sample || now_ms % CAN01_CYCLE_MS == 0 || last_before_timeout ||
        command_pct != previous_pct)
      printf("t=%" PRId64 " ms, Empfang=%" PRId64 " ms, gültig=%d, Alter=%" PRId64
             " ms, Sollwert=%d %%\n",
             now_ms, received_at_ms, sample.is_sample_valid, sample.sample_age_ms, command_pct);
    previous_pct = command_pct;
  }
  return 0;
}
