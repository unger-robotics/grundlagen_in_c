// ju -- 29-Dez-26 -- ring_buffer.c
#include "ring_buffer.h"

static bool has_valid_indices(const DistanceRing *ring) {
  return ring != NULL && ring->oldest < RING_BUFFER_CAPACITY && ring->count <= RING_BUFFER_CAPACITY;
}

void ring_buffer_reset(DistanceRing *ring) {
  if (ring != NULL)
    *ring = (DistanceRing){0};
}

bool ring_buffer_push_mm(DistanceRing *ring, int32_t distance_mm) {
  if (!has_valid_indices(ring) || distance_mm < 0)
    return false;

  // Ist der Ring voll, fällt die nächste freie Position auf den ältesten Eintrag.
  const size_t slot = (ring->oldest + ring->count) % RING_BUFFER_CAPACITY;
  ring->values_mm[slot] = distance_mm;
  if (ring->count == RING_BUFFER_CAPACITY)
    ring->oldest = (ring->oldest + 1) % RING_BUFFER_CAPACITY;
  else
    ++ring->count;
  return true;
}

bool ring_buffer_get_mm(const DistanceRing *ring, size_t index, int32_t *distance_mm) {
  if (!has_valid_indices(ring) || index >= ring->count || distance_mm == NULL)
    return false;
  *distance_mm = ring->values_mm[(ring->oldest + index) % RING_BUFFER_CAPACITY];
  return true;
}
