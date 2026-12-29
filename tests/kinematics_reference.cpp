// ju -- 29-Dez-26 -- kinematics_reference.cpp
// Optionaler Vergleich mit dem C++-Fahrknoten. Die Hardware-Hauptschleife bleibt außen vor.
#include "diff_drive.h"
#include "config_drive.h"
#include "diff_drive_kinematics.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace {
std::array<float, 45> samples(float step) {
  std::array<float, 45> values{-0.01F, -0.009F, 0.009F, 0.01F};
  std::size_t index = 4;
  for (int i = -20; i <= 20; ++i)
    values[index++] = static_cast<float>(i) * step;
  return values;
}

bool compare_pair(WheelTargets pair, amr::kinematics::WheelTargets reference, float scale,
                  float &max_error) {
  const float left_error = std::abs(pair.left_target_radps - reference.left_rad_s * scale);
  const float right_error = std::abs(pair.right_target_radps - reference.right_rad_s * scale);
  max_error = std::max({max_error, left_error, right_error});
  return left_error <= 5e-6F && right_error <= 5e-6F;
}
} // namespace

int main() {
  const auto geometry = diff_drive_amr_geometry();
  if (geometry.wheel_radius_m != amr::kinematics::wheel_radius ||
      geometry.track_width_m != amr::kinematics::wheel_base ||
      DIFF_DRIVE_STOP_MPS != amr::pid::hard_stop_threshold ||
      DIFF_DRIVE_STOP_RADPS != amr::pid::hard_stop_threshold) {
    std::fputs("Geometrie oder Stoppschwellen weichen vom AMR ab.\n", stderr);
    return 1;
  }
  amr::kinematics::DiffDriveKinematics drive(amr::kinematics::wheel_radius,
                                             amr::kinematics::wheel_base);
  float max_error = 0;
  int raw_count = 0, target_count = 0;
  for (const float velocity_mps : samples(0.025F)) {
    for (const float yaw_radps : samples(0.1F)) {
      const auto reference = drive.computeMotorSpeeds(velocity_mps, yaw_radps);
      WheelTargets pair{};
      if (!diff_drive_inverse(geometry, velocity_mps, yaw_radps, &pair) ||
          !compare_pair(pair, reference, 1, max_error)) {
        std::fprintf(stderr, "Rohwerte weichen ab bei %g m/s, %g rad/s.\n", velocity_mps,
                     yaw_radps);
        return 1;
      }
      ++raw_count;
      // Stopp und Skalierung stehen in main.cpp, außerhalb von computeMotorSpeeds().
      const bool stop = std::abs(velocity_mps) < amr::pid::hard_stop_threshold &&
                        std::abs(yaw_radps) < amr::pid::hard_stop_threshold;
      for (const float limit_pct : {-1.0F, 0.0F, 50.0F, 100.0F, 101.0F}) {
        const float scale = stop ? 0.0F : std::clamp(limit_pct, 0.0F, 100.0F) / 100.0F;
        if (!diff_drive_amr_targets({velocity_mps, yaw_radps, limit_pct}, &pair) ||
            !compare_pair(pair, reference, scale, max_error)) {
          std::fprintf(stderr, "Ziele weichen ab bei %g m/s, %g rad/s, %g %%.\n", velocity_mps,
                       yaw_radps, limit_pct);
          return 1;
        }
        ++target_count;
      }
    }
  }
  std::printf("%d Kinematikpaare und %d Zielpaare, größte absolute Abweichung %.9g rad/s\n",
              raw_count, target_count, max_error);
  return 0;
}
