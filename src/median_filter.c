// ju -- 29-Dez-26 -- median_filter.c
#include "median_filter.h"

bool median_filter_record(DistanceRing *ring, Can01Sample sample) {
  if (!can01_has_current_sample(sample)) {
    ring_buffer_reset(ring);
    return false;
  }
  return ring_buffer_push_mm(ring, sample.distance_mm);
}

bool median_filter_read_mm(const DistanceRing *ring, int32_t *median_mm) {
  if (ring == NULL || median_mm == NULL || ring->count != RING_BUFFER_CAPACITY)
    return false;

  // Einsortieren in eine Kopie. Im Ring muss der älteste Wert an erster Stelle bleiben.
  int32_t sorted_mm[RING_BUFFER_CAPACITY];
  for (size_t i = 0; i < RING_BUFFER_CAPACITY; ++i) {
    int32_t value_mm;
    if (!ring_buffer_get_mm(ring, i, &value_mm))
      return false;
    size_t position = i;
    while (position > 0 && sorted_mm[position - 1] > value_mm) {
      sorted_mm[position] = sorted_mm[position - 1];
      --position;
    }
    sorted_mm[position] = value_mm;
  }
  *median_mm = sorted_mm[RING_BUFFER_CAPACITY / 2];
  return true;
}
