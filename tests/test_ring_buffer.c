// ju -- 29-Dez-26 -- test_ring_buffer.c
#include "ring_buffer.h"
#include "cases.h"

static bool empty_and_first(void) {
  DistanceRing ring = {0};
  int32_t value_mm = -1;
  CHECK(!ring_buffer_get_mm(&ring, 0, &value_mm) && value_mm == -1);
  CHECK(ring_buffer_push_mm(&ring, 0));
  CHECK(ring.count == 1 && ring_buffer_get_mm(&ring, 0, &value_mm) && value_mm == 0);
  CHECK(!ring_buffer_get_mm(&ring, 1, &value_mm));
  return true;
}

static bool overwrite(void) {
  DistanceRing ring = {0};
  for (int32_t i = 1; i <= 5; ++i)
    CHECK(ring_buffer_push_mm(&ring, i));
  int32_t value_mm = 0;
  CHECK(ring.count == 5 && ring_buffer_get_mm(&ring, 0, &value_mm) && value_mm == 1);
  CHECK(ring_buffer_push_mm(&ring, 6));
  CHECK(ring.count == 5);
  for (size_t i = 0; i < 5; ++i) {
    CHECK(ring_buffer_get_mm(&ring, i, &value_mm));
    CHECK(value_mm == (int32_t)i + 2);
  }
  return true;
}

static bool many_turns(void) {
  DistanceRing ring = {0};
  for (int32_t i = 0; i < 1000; ++i) {
    CHECK(ring_buffer_push_mm(&ring, i));
    CHECK(ring.count == (i < 5 ? (size_t)i + 1 : 5));
    for (size_t j = 0; j < ring.count; ++j) {
      int32_t value_mm;
      CHECK(ring_buffer_get_mm(&ring, j, &value_mm));
      CHECK(value_mm == i - (int32_t)ring.count + 1 + (int32_t)j);
    }
  }
  return true;
}

static bool reject_invalid(void) {
  DistanceRing ring = {0};
  int32_t value_mm = -1;
  CHECK(ring_buffer_push_mm(&ring, INT32_MAX));
  CHECK(!ring_buffer_push_mm(&ring, -1) && ring.count == 1);
  CHECK(!ring_buffer_get_mm(&ring, SIZE_MAX, &value_mm) && value_mm == -1);
  CHECK(ring_buffer_get_mm(&ring, 0, &value_mm) && value_mm == INT32_MAX);
  CHECK(!ring_buffer_get_mm(&ring, 0, NULL));
  CHECK(!ring_buffer_get_mm(NULL, 0, &value_mm));
  CHECK(!ring_buffer_push_mm(NULL, 42));
  ring.count = 6;
  CHECK(!ring_buffer_push_mm(&ring, 42));
  CHECK(!ring_buffer_get_mm(&ring, 0, &value_mm));
  return true;
}

static bool reset_series(void) {
  DistanceRing ring;
  ring_buffer_reset(&ring);
  for (int i = 0; i < 7; ++i)
    CHECK(ring_buffer_push_mm(&ring, 10));
  ring_buffer_reset(&ring);
  CHECK(ring.count == 0 && ring.oldest == 0);
  CHECK(ring_buffer_push_mm(&ring, 42));
  int32_t value_mm;
  CHECK(ring_buffer_get_mm(&ring, 0, &value_mm) && value_mm == 42);
  return true;
}

int main(int argc, char **argv) {
  const TestCase cases[] = {
      {"R01", "Leerer Puffer und erster Wert 0 mm", empty_and_first},
      {"R02", "Sechster Wert ersetzt den ältesten", overwrite},
      {"R03", "Zeitliche Reihenfolge über 1000 Einträge", many_turns},
      {"R04", "Ungültige Eingaben und Indexgrenzen", reject_invalid},
      {"R05", "Neustart nach einem Umlauf", reset_series},
  };
  return run_cases(argc, argv, cases, sizeof cases / sizeof cases[0]);
}
