// ju -- 29-Dez-26 -- can01.c
#include "can01.h"

// Übungswerte aus der Anforderung CAN-01 im lokalen Lernplan.
enum { CAN01_STOP_DISTANCE_MM = 200, CAN01_MAX_REQUEST_PCT = 100 };

bool can01_has_current_sample(Can01Sample sample) {
  // 0x110 enthält keinen Sequenzzähler. Entscheidend ist die Zeit seit dem Empfang.
  return sample.has_sample && sample.is_sample_valid && sample.distance_mm >= 0 &&
         sample.sample_age_ms >= 0 && sample.sample_age_ms < CAN01_TIMEOUT_MS;
}

int can01_command_pct(Can01Sample sample, int requested_pct) {
  if (!can01_has_current_sample(sample) || sample.distance_mm <= CAN01_STOP_DISTANCE_MM)
    return 0;

  if (requested_pct < 0 || requested_pct > CAN01_MAX_REQUEST_PCT)
    return 0;
  return requested_pct;
}
