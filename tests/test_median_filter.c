// ju -- 29-Dez-26 -- test_median_filter.c
#include "can_decode.h"
#include "median_filter.h"
#include "cases.h"

static bool startup_and_outlier(void) {
  const int32_t values_mm[] = {199, 201, 900, 200, 202};
  DistanceRing ring = {0};
  int32_t median_mm = -1;
  for (size_t i = 0; i < 5; ++i) {
    CHECK(!median_filter_read_mm(&ring, &median_mm) && median_mm == -1);
    CHECK(ring_buffer_push_mm(&ring, values_mm[i]));
  }
  CHECK(median_filter_read_mm(&ring, &median_mm) && median_mm == 201);
  for (size_t i = 0; i < 5; ++i) {
    int32_t value_mm;
    CHECK(ring_buffer_get_mm(&ring, i, &value_mm) && value_mm == values_mm[i]);
  }
  return true;
}

static bool moving_window(void) {
  DistanceRing ring = {0};
  int32_t median_mm;
  for (int32_t i = 20; i > 0; --i) {
    CHECK(ring_buffer_push_mm(&ring, i));
    if (i <= 16)
      CHECK(median_filter_read_mm(&ring, &median_mm) && median_mm == i + 2);
  }
  return true;
}

static bool duplicate_values(void) {
  DistanceRing ring = {0};
  const int32_t values_mm[] = {0, INT32_MAX, 0, INT32_MAX, 0};
  for (size_t i = 0; i < 5; ++i)
    CHECK(ring_buffer_push_mm(&ring, values_mm[i]));
  int32_t median_mm;
  CHECK(median_filter_read_mm(&ring, &median_mm) && median_mm == 0);
  CHECK(ring_buffer_push_mm(&ring, INT32_MAX));
  CHECK(median_filter_read_mm(&ring, &median_mm) && median_mm == INT32_MAX);
  return true;
}

static bool invalid_and_stale(void) {
  const Can01Sample valid = {true, true, 200, 249};
  const Can01Sample errors[] = {{false, true, 500, 0},
                                {true, false, 500, 0},
                                {true, true, -1, 0},
                                {true, true, 500, -1},
                                {true, true, 500, 250}};
  DistanceRing ring = {0};
  for (size_t i = 0; i < sizeof errors / sizeof errors[0]; ++i) {
    for (size_t j = 0; j < 5; ++j)
      CHECK(median_filter_record(&ring, valid));
    int32_t median_mm;
    CHECK(median_filter_read_mm(&ring, &median_mm) && median_mm == 200);
    CHECK(!median_filter_record(&ring, errors[i]));
    CHECK(ring.count == 0 && !median_filter_read_mm(&ring, &median_mm));
    CHECK(median_filter_record(&ring, valid) && ring.count == 1);
    CHECK(!median_filter_read_mm(&ring, &median_mm));
  }
  return true;
}

static bool near_obstacle(void) {
  DistanceRing ring = {0};
  Can01Sample sample = {0};
  const CanFrame far_frame = {.id = 0x110, .length = 4, .data = {0, 0, 0, 0x3F}};
  const CanFrame near_frame = {.id = 0x110, .length = 4, .data = {0xCD, 0xCC, 0xCC, 0x3D}};
  const CanFrame no_echo = {.id = 0x110, .length = 4, .data = {0xEC, 0x51, 0x80, 0x40}};
  for (size_t i = 0; i < 5; ++i) {
    CHECK(can_decode_distance(&far_frame, 0, &sample) == CAN_DECODE_OK);
    CHECK(median_filter_record(&ring, sample));
  }
  CHECK(can01_command_pct(sample, 37) == 37);
  CHECK(can_decode_distance(&near_frame, 0, &sample) == CAN_DECODE_OK);
  CHECK(median_filter_record(&ring, sample));
  int32_t median_mm;
  CHECK(median_filter_read_mm(&ring, &median_mm) && median_mm == 500);
  CHECK(can01_command_pct(sample, 37) == 0);
  CHECK(can_decode_distance(&no_echo, 0, &sample) == CAN_DECODE_INVALID_SIGNAL);
  CHECK(!median_filter_record(&ring, sample) && ring.count == 0);
  return true;
}

static bool missing_arguments(void) {
  DistanceRing ring = {0};
  int32_t out_mm = 123;
  CHECK(!median_filter_read_mm(NULL, &out_mm) && out_mm == 123);
  CHECK(!median_filter_read_mm(&ring, NULL));
  CHECK(!median_filter_record(NULL, (Can01Sample){true, true, 250, 1}));
  return true;
}

static bool reception_gap(void) {
  // Empfangszeiten in ms. Die vierte Probe folgt erst nach zwei Intervallen mit Jitter.
  const int64_t arrivals_ms[] = {0, 100, 220, 460, 560};
  const CanFrame frame = {.id = 0x110, .length = 4, .data = {0, 0, 0, 0x3F}};
  Can01Sample sample = {0};
  DistanceRing ring = {0};
  for (size_t i = 0; i < sizeof arrivals_ms / sizeof arrivals_ms[0]; ++i) {
    if (i > 0) {
      sample.sample_age_ms = arrivals_ms[i] - arrivals_ms[i - 1];
      CHECK(can01_command_pct(sample, 37) == 37);
      CHECK(ring.count == i);
    }
    CHECK(can_decode_distance(&frame, 0, &sample) == CAN_DECODE_OK);
    CHECK(median_filter_record(&ring, sample));
  }

  // Nur die Zeit fortschreiben. Eine Empfangslücke erzeugt keine weitere Probe.
  int32_t median_mm;
  for (int64_t age_ms = 0; age_ms < 250; ++age_ms) {
    sample.sample_age_ms = age_ms;
    CHECK(can01_command_pct(sample, 37) == 37);
    CHECK(median_filter_read_mm(&ring, &median_mm) && median_mm == 500);
  }
  sample.sample_age_ms = 250;
  CHECK(can01_command_pct(sample, 37) == 0);
  CHECK(!median_filter_record(&ring, sample));
  CHECK(!median_filter_read_mm(&ring, &median_mm));

  CHECK(can_decode_distance(&frame, 0, &sample) == CAN_DECODE_OK);
  CHECK(can01_command_pct(sample, 37) == 37);
  CHECK(median_filter_record(&ring, sample) && ring.count == 1);
  return true;
}

int main(int argc, char **argv) {
  const TestCase cases[] = {
      {"M01", "Anlauf, 900-mm-Ausreißer und unveränderte Reihenfolge", startup_and_outlier},
      {"M02", "Gleitender Median bei fallenden Messwerten", moving_window},
      {"M03", "Duplikate und Extremwerte", duplicate_values},
      {"M04", "Neustart nach ungültigem oder veraltetem Messwert", invalid_and_stale},
      {"M05", "Nahes Hindernis sperrt trotz hohem Median", near_obstacle},
      {"M06", "Fehlende Zeiger", missing_arguments},
      {"M07", "Jitter, Telegrammausfall, Timeout und erster neuer Empfang", reception_gap},
  };
  return run_cases(argc, argv, cases, sizeof cases / sizeof cases[0]);
}
