// ju -- 29-Dez-26 -- test_can_decode.c
#include "can_decode.h"
#include "cases.h"

static const CanFrame distance_frame = {.id = 0x110, .length = 4, .data = {0xF2, 0xD2, 0x4D, 0x3E}};

static bool distance_and_timeout(void) {
  Can01Sample sample = {0};
  CHECK(can_decode_distance(&distance_frame, 249, &sample) == CAN_DECODE_OK);
  CHECK(sample.has_sample && sample.is_sample_valid && sample.distance_mm == 201);
  CHECK(can01_command_pct(sample, 37) == 37);
  CHECK(can_decode_distance(&distance_frame, 250, &sample) == CAN_DECODE_OK);
  CHECK(can01_command_pct(sample, 37) == 0);
  CHECK(can_decode_distance(&distance_frame, -1, &sample) == CAN_DECODE_OK);
  CHECK(can01_command_pct(sample, 37) == 0);
  return true;
}

static bool byte_order(void) {
  Can01Sample sample = {0};
  const CanFrame minimum = {.id = 0x110, .length = 4, .data = {0x0A, 0xD7, 0xA3, 0x3C}};
  const CanFrame maximum = {.id = 0x110, .length = 4, .data = {0, 0, 0x80, 0x40}};
  CHECK(can_decode_distance(&minimum, 0, &sample) == CAN_DECODE_OK);
  CHECK(sample.distance_mm == 20);
  CHECK(can_decode_distance(&maximum, 0, &sample) == CAN_DECODE_OK);
  CHECK(sample.distance_mm == 4000);
  return true;
}

static bool distance_limit(void) {
  // 0,200 m und die beiden Seiten der Rundungsgrenze bei 200,5 mm.
  const CanFrame exact = {.id = 0x110, .length = 4, .data = {0xCD, 0xCC, 0x4C, 0x3E}};
  const CanFrame below = {.id = 0x110, .length = 4, .data = {0x40, 0x4D, 0x4D, 0x3E}};
  const CanFrame above = {.id = 0x110, .length = 4, .data = {0x7E, 0x52, 0x4D, 0x3E}};
  Can01Sample sample = {0};
  CHECK(can_decode_distance(&exact, 1, &sample) == CAN_DECODE_OK);
  CHECK(sample.distance_mm == 200 && can01_command_pct(sample, 37) == 0);
  CHECK(can_decode_distance(&below, 1, &sample) == CAN_DECODE_OK);
  CHECK(sample.distance_mm == 200 && can01_command_pct(sample, 37) == 0);
  CHECK(can_decode_distance(&above, 1, &sample) == CAN_DECODE_OK);
  CHECK(sample.distance_mm == 201 && can01_command_pct(sample, 37) == 37);
  return true;
}

static bool lengths(void) {
  Can01Sample sample = {0};
  CanFrame frame = distance_frame;
  for (size_t length = 0; length <= 9; ++length) {
    if (length == 4)
      continue;
    CHECK(can_decode_distance(&distance_frame, 1, &sample) == CAN_DECODE_OK);
    frame.length = length;
    CHECK(can_decode_distance(&frame, 2, &sample) == CAN_DECODE_BAD_LENGTH);
    CHECK(sample.has_sample && !sample.is_sample_valid && sample.sample_age_ms == 2);
    CHECK(can01_command_pct(sample, 37) == 0);
  }
  return true;
}

static bool invalid_signal(void) {
  const CanFrame errors[] = {
      {.id = 0x110, .length = 4, .data = {0xEC, 0x51, 0x80, 0x40}}, // kein Echo, 4,01 m
      {.id = 0x110, .length = 4, .data = {0x01, 0, 0x80, 0x40}},    // knapp über 4 m
      {.id = 0x110, .length = 4, .data = {0x09, 0xD7, 0xA3, 0x3C}}, // knapp unter 2 cm
      {.id = 0x110, .length = 4, .data = {0}},                      // null
      {.id = 0x110, .length = 4, .data = {0, 0, 0x80, 0xBF}},       // −1 m
      {.id = 0x110, .length = 4, .data = {0, 0, 0xC0, 0x7F}},       // NaN
      {.id = 0x110, .length = 4, .data = {0, 0, 0x80, 0x7F}},       // +∞
      {.id = 0x110, .length = 4, .data = {0, 0, 0x80, 0xFF}},       // −∞
  };
  Can01Sample sample = {0};
  for (size_t i = 0; i < sizeof errors / sizeof errors[0]; ++i) {
    CHECK(can_decode_distance(&distance_frame, 0, &sample) == CAN_DECODE_OK);
    CHECK(can_decode_distance(&errors[i], 1, &sample) == CAN_DECODE_INVALID_SIGNAL);
    CHECK(sample.has_sample && !sample.is_sample_valid && sample.sample_age_ms == 1);
    CHECK(can01_command_pct(sample, 37) == 0);
  }
  return true;
}

static bool unrelated_frames(void) {
  Can01Sample sample = {0};
  CHECK(can_decode_distance(&distance_frame, 249, &sample) == CAN_DECODE_OK);
  const CanFrame other[] = {{.id = 0x210},
                            {.id = 0x110, .is_extended = true},
                            {.id = 0x110, .is_remote = true},
                            {.id = 0x110, .is_error = true}};
  for (size_t i = 0; i < sizeof other / sizeof other[0]; ++i) {
    CHECK(can_decode_distance(&other[i], 0, &sample) == CAN_DECODE_IGNORED);
    CHECK(sample.distance_mm == 201 && sample.sample_age_ms == 249 && sample.is_sample_valid);
  }
  // Trotz weiterem Busverkehr altert der letzte Abstand bis zur Sperre.
  sample.sample_age_ms = 250;
  CHECK(can_decode_distance(&other[0], 0, &sample) == CAN_DECODE_IGNORED);
  CHECK(can01_command_pct(sample, 37) == 0);
  CHECK(can_decode_distance(&distance_frame, 0, &sample) == CAN_DECODE_OK);
  CHECK(can01_command_pct(sample, 37) == 37);
  return true;
}

static bool signed_speeds(void) {
  WheelSpeeds speeds = {0};
  const CanFrame limits = {.id = 0x210, .length = 8, .data = {0, 0, 0x48, 0xC2, 0, 0, 0x48, 0x42}};
  const CanFrame pair = {.id = 0x210, .length = 8, .data = {0, 0, 0x48, 0xC0, 0, 0, 0xF4, 0x40}};
  CHECK(can_decode_wheels(&limits, &speeds) == CAN_DECODE_OK);
  CHECK(speeds.left_radps == -50.0F && speeds.right_radps == 50.0F);
  CHECK(can_decode_wheels(&pair, &speeds) == CAN_DECODE_OK);
  CHECK(speeds.left_radps == -3.125F && speeds.right_radps == 7.625F);
  return true;
}

static bool wheel_errors(void) {
  const CanFrame other[] = {{.id = 0x110},
                            {.id = 0x210, .is_extended = true},
                            {.id = 0x210, .is_remote = true},
                            {.id = 0x210, .is_error = true}};
  WheelSpeeds speeds = {1, 2};
  for (size_t i = 0; i < sizeof other / sizeof other[0]; ++i) {
    CHECK(can_decode_wheels(&other[i], &speeds) == CAN_DECODE_IGNORED);
    CHECK(speeds.left_radps == 0 && speeds.right_radps == 0);
  }
  for (size_t length = 0; length <= 9; ++length) {
    const CanFrame frame = {.id = 0x210, .length = length};
    const CanDecodeStatus expected = length == 8 ? CAN_DECODE_OK : CAN_DECODE_BAD_LENGTH;
    CHECK(can_decode_wheels(&frame, &speeds) == expected);
    CHECK(speeds.left_radps == 0 && speeds.right_radps == 0);
  }
  return true;
}

static bool invalid_speeds(void) {
  // Schon ein fehlerhaftes Rad entwertet das Paar, auch wenn das andere 2 rad/s meldet.
  const CanFrame errors[] = {
      {.id = 0x210, .length = 8, .data = {1, 0, 0x48, 0xC2, 0, 0, 0, 0x40}}, // unter −50
      {.id = 0x210, .length = 8, .data = {0, 0, 0, 0x40, 1, 0, 0x48, 0x42}}, // über +50
      {.id = 0x210, .length = 8, .data = {0, 0, 0xC0, 0x7F, 0, 0, 0, 0x40}}, // NaN
      {.id = 0x210, .length = 8, .data = {0, 0, 0, 0x40, 0, 0, 0x80, 0xFF}}, // −∞
  };
  for (size_t i = 0; i < sizeof errors / sizeof errors[0]; ++i) {
    WheelSpeeds speeds = {1, 2};
    CHECK(can_decode_wheels(&errors[i], &speeds) == CAN_DECODE_INVALID_SIGNAL);
    CHECK(speeds.left_radps == 0 && speeds.right_radps == 0);
  }
  return true;
}

static bool missing_arguments(void) {
  Can01Sample sample = {0};
  WheelSpeeds speeds = {0};
  CHECK(can_decode_distance(NULL, 0, &sample) == CAN_DECODE_NULL);
  CHECK(can_decode_distance(&distance_frame, 0, NULL) == CAN_DECODE_NULL);
  CHECK(!sample.has_sample);
  CHECK(can_decode_wheels(NULL, &speeds) == CAN_DECODE_NULL);
  CHECK(can_decode_wheels(&distance_frame, NULL) == CAN_DECODE_NULL);
  return true;
}

int main(int argc, char **argv) {
  const TestCase cases[] = {
      {"D01", "201 mm bei 249, 250 und −1 ms", distance_and_timeout},
      {"D02", "HC-SR04 mit 20 und 4000 mm", byte_order},
      {"D03", "Millimeterrundung an der Freigabegrenze", distance_limit},
      {"D04", "Falsche Länge verdrängt den alten Wert", lengths},
      {"D05", "Fehlendes Echo, Messbereich, NaN und Unendlichkeit", invalid_signal},
      {"D06", "Fremde Rahmen erneuern den Messwert nicht", unrelated_frames},
      {"D07", "Drehzahlen mit Vorzeichen und Grenzwerten", signed_speeds},
      {"D08", "Rahmentyp, Nutzlänge und gültiger Stillstand", wheel_errors},
      {"D09", "Fehlende Zeiger", missing_arguments},
      {"D10", "Ungültige Drehzahl entwertet das Radpaar", invalid_speeds},
  };
  return run_cases(argc, argv, cases, sizeof cases / sizeof cases[0]);
}
