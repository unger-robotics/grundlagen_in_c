// ju -- 29-Dez-26 -- can_decode.c
#include "can_decode.h"
#include <float.h>
#include <math.h>
#include <string.h>

_Static_assert(sizeof(float) == sizeof(uint32_t) && FLT_RADIX == 2 && FLT_MANT_DIG == 24 &&
                   FLT_MIN_EXP == -125 && FLT_MAX_EXP == 128,
               "Der AMR-Decoder benötigt IEEE 754 binary32.");

static CanDecodeStatus check_frame(const CanFrame *frame, uint32_t id, size_t length) {
  if (frame == NULL)
    return CAN_DECODE_NULL;
  if (frame->id != id || frame->is_extended || frame->is_remote || frame->is_error)
    return CAN_DECODE_IGNORED;
  return frame->length == length ? CAN_DECODE_OK : CAN_DECODE_BAD_LENGTH;
}

// Das CAN-Bytefeld muss nicht ausgerichtet sein. Die Bitkopie vermeidet einen
// Zeiger-Cast und setzt dieselbe Bytereihenfolge für float und uint32_t voraus.
static float read_float_le(const uint8_t *bytes) {
  const uint32_t bits = (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
                        ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
  float value;
  memcpy(&value, &bits, sizeof value);
  return value;
}

CanDecodeStatus can_decode_distance(const CanFrame *frame, int64_t sample_age_ms,
                                    Can01Sample *sample) {
  if (sample == NULL)
    return CAN_DECODE_NULL;
  const CanDecodeStatus status = check_frame(frame, CAN_DISTANCE_ID, 4);
  if (status == CAN_DECODE_IGNORED || status == CAN_DECODE_NULL)
    return status;

  // Auch eine fehlerhafte neue Nachricht verdrängt die zuvor gültige Messung.
  *sample = (Can01Sample){.has_sample = true, .sample_age_ms = sample_age_ms};
  if (status != CAN_DECODE_OK)
    return status;
  // Der HC-SR04 hat eine Mindestdistanz von 2 cm. Bei fehlendem Echo sendet
  // der Sensorknoten 4,01 m. Vor dem Runden die Grenzen im Originalformat prüfen.
  const float distance_m = read_float_le(frame->data);
  if (!isfinite(distance_m) || distance_m < 0.02F || distance_m > 4.0F)
    return CAN_DECODE_INVALID_SIGNAL;

  sample->distance_mm = (int32_t)((double)distance_m * 1000.0 + 0.5);
  sample->is_sample_valid = true;
  return CAN_DECODE_OK;
}

static bool is_wheel_speed_valid(float speed_radps) {
  return isfinite(speed_radps) && speed_radps >= -CAN_WHEEL_LIMIT_RADPS &&
         speed_radps <= CAN_WHEEL_LIMIT_RADPS;
}

CanDecodeStatus can_decode_wheels(const CanFrame *frame, WheelSpeeds *speeds) {
  if (speeds == NULL)
    return CAN_DECODE_NULL;
  *speeds = (WheelSpeeds){0};
  const CanDecodeStatus status = check_frame(frame, CAN_WHEEL_ID, 8);
  if (status != CAN_DECODE_OK)
    return status;

  // Die Odometrie darf nie einen gültigen Wert mit einem fehlerhaften Rad kombinieren.
  const float left_radps = read_float_le(frame->data);
  const float right_radps = read_float_le(frame->data + 4);
  if (!is_wheel_speed_valid(left_radps) || !is_wheel_speed_valid(right_radps))
    return CAN_DECODE_INVALID_SIGNAL;
  *speeds = (WheelSpeeds){left_radps, right_radps};
  return CAN_DECODE_OK;
}
