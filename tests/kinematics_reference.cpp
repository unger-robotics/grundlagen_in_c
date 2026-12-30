// ju -- 30-Dez-26 -- kinematics_reference.cpp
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

bool compare_forward() {
  const float radius_m = amr::kinematics::wheel_radius;
  const float width_m = amr::kinematics::wheel_base;
  const float elapsed_s = static_cast<float>(amr::timing::control_loop_period_ms) / 1000.0F;
  float max_velocity_error_mps = 0, max_yaw_error_radps = 0;
  int count = 0;
  for (int l = -50; l <= 50; ++l) {
    for (int r = -50; r <= 50; ++r) {
      const float left_radps = static_cast<float>(l);
      const float right_radps = static_cast<float>(r);
      DriveVelocity velocity{};
      if (!diff_drive_amr_velocity({left_radps, right_radps}, &velocity))
        return false;

      // shared.ov und shared.ow stehen im controlTask in main.cpp.
      const float velocity_mps = (left_radps + right_radps) * radius_m / 2;
      const float yaw_rate_radps = (right_radps - left_radps) * radius_m / width_m;
      const float error_mps = std::abs(velocity.velocity_x_mps - velocity_mps);
      const float error_radps = std::abs(velocity.yaw_rate_radps - yaw_rate_radps);
      max_velocity_error_mps = std::max(max_velocity_error_mps, error_mps);
      max_yaw_error_radps = std::max(max_yaw_error_radps, error_radps);

      // Originalfunktion ab dem Ursprung. Der Fahrknoten integriert mit dem Endwinkel.
      // Bei einem einzelnen 20-ms-Schritt fällt keine Winkelumwicklung an.
      amr::kinematics::DiffDriveKinematics drive(radius_m, width_m);
      const auto pose = drive.updateOdometry(left_radps, right_radps, elapsed_s);
      const double angle_rad = static_cast<double>(velocity.yaw_rate_radps) * elapsed_s;
      const double distance_m = static_cast<double>(velocity.velocity_x_mps) * elapsed_s;
      if (!(error_mps <= 2e-7F && error_radps <= 3e-6F &&
            std::abs(pose.theta - angle_rad) <= 1e-7 &&
            std::abs(pose.x - distance_m * std::cos(angle_rad)) <= 1e-8 &&
            std::abs(pose.y - distance_m * std::sin(angle_rad)) <= 1e-8)) {
        std::fprintf(stderr, "Abweichung bei L/R %d/%d rad/s, Fehler %g m/s und %g rad/s.\n", l, r,
                     error_mps, error_radps);
        return false;
      }
      ++count;
    }
  }
  std::printf("%d Vorwärtsrechnungen, größte Abweichung %.9g m/s und %.9g rad/s\n", count,
              max_velocity_error_mps, max_yaw_error_radps);
  return true;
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
  return compare_forward() ? 0 : 1;
}
