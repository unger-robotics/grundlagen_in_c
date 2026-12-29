// ju -- 29-Dez-26 -- sensor_demo.c
/* Synthetische Messreihe mit Ausreißer, nahem Hindernis und Sensorausfall. */
#include "can_decode.h"
#include "median_filter.h"
#include <inttypes.h>
#include <stdio.h>

int main(void) {
  // SENSOR_RANGE überträgt Meter. Jede Zeile stellt einen neuen Empfang dar.
  const CanFrame frames[] = {
      {.id = CAN_DISTANCE_ID, .length = 4, .data = {0xA8, 0xC6, 0x4B, 0x3E}}, // 199 mm
      {.id = CAN_DISTANCE_ID, .length = 4, .data = {0xF2, 0xD2, 0x4D, 0x3E}}, // 201 mm
      {.id = CAN_DISTANCE_ID, .length = 4, .data = {0x66, 0x66, 0x66, 0x3F}}, // 900 mm
      {.id = CAN_DISTANCE_ID, .length = 4, .data = {0xCD, 0xCC, 0x4C, 0x3E}}, // 200 mm
      {.id = CAN_DISTANCE_ID, .length = 4, .data = {0x17, 0xD9, 0x4E, 0x3E}}, // 202 mm
      {.id = CAN_DISTANCE_ID, .length = 4, .data = {0xCD, 0xCC, 0xCC, 0x3D}}, // 100 mm
      {.id = CAN_DISTANCE_ID, .length = 4, .data = {0xEC, 0x51, 0x80, 0x40}}, // kein Echo
      {.id = CAN_DISTANCE_ID, .length = 4, .data = {0x00, 0x00, 0x00, 0x3F}}, // 500 mm
  };
  Can01Sample sample = {0};
  DistanceRing ring = {0};
  for (size_t i = 0; i < sizeof frames / sizeof frames[0]; ++i) {
    const CanDecodeStatus status = can_decode_distance(&frames[i], 0, &sample);
    if (status == CAN_DECODE_IGNORED)
      continue;
    if (status == CAN_DECODE_NULL)
      return 1;
    if (median_filter_record(&ring, sample))
      printf("Rohwert %3" PRId32 " mm", sample.distance_mm);
    else
      printf("Ungültig      ");

    int32_t median_mm;
    if (median_filter_read_mm(&ring, &median_mm))
      printf(" | Median %3" PRId32 " mm", median_mm);
    else
      printf(" | Fenster %zu/5  ", ring.count);

    // Die Anzeige reagiert verzögert. CAN-01 prüft immer die jüngste Rohmessung.
    printf(" | Sollwert %2d %%\n", can01_command_pct(sample, 37));
  }
  return 0;
}
