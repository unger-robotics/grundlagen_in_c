// ju -- 30-Dez-26 -- fahrspuren.cpp
// REG-01 · Dieselben Fenster wie in der Konsole, beide Lagen aus lokalen Ticks.
#include "drive_experiment.h"
#include "odometry.hpp"
#include <cmath>
#include <cstdio>

namespace {
struct Track {
  odometry::Pose pose;
  odometry::WheelTicks ticks;
};

bool advance(Track &track, const MotorModel &motor, double yaw_rad) {
  const odometry::WheelTicks delta{motor.left.ticks, motor.right.ticks};
  const auto next = odometry::integrate_ticks(track.pose, delta);
  if (!next || std::abs(next->yaw_rad - yaw_rad) > 1e-5)
    return false;
  track.pose = *next;
  track.ticks.left_ticks += delta.left_ticks;
  track.ticks.right_ticks += delta.right_ticks;
  return true;
}

void write_track(const Track &track, DriveVelocity velocity, int left_pwm, int right_pwm) {
  std::printf(R"({"x_mm":%.5f,"y_mm":%.5f,"yaw_rad":%.8f,"v_mps":%.6f,)"
              R"("ticks":[%d,%d],"pwm":[%d,%d]})",
              track.pose.x_m * 1000, track.pose.y_m * 1000, track.pose.yaw_rad,
              velocity.velocity_x_mps, track.ticks.left_ticks, track.ticks.right_ticks, left_pwm,
              right_pwm);
}

bool write_run(bool with_load) {
  DriveExperiment run;
  if (!drive_experiment_start(&run, with_load))
    return false;
  Track pi{}, open{};
  std::puts("[");
  for (;;) {
    std::printf(R"({"time_ms":%d,"age_ms":%d,"enabled":%s,"load_right":%s,"pi":)", run.time_ms,
                static_cast<int>(run.sample.sample_age_ms), run.enabled ? "true" : "false",
                run.loaded ? "true" : "false");
    const WheelControl &wheels = run.loop.wheels;
    write_track(pi, run.loop.measured, wheels.left.pwm.motor_counts, wheels.right.pwm.motor_counts);
    std::printf(R"(,"open":)");
    write_track(open, run.open_velocity, run.open_pwm, run.open_pwm);
    if (run.time_ms == DRIVE_EXPERIMENT_DURATION_MS)
      break;
    std::puts("},");
    if (!drive_experiment_step(&run) || !advance(pi, run.controlled, run.yaw_rad) ||
        !advance(open, run.open, run.open_yaw_rad))
      return false;
  }
  std::puts("}\n]");
  return true;
}
} // namespace

int main() {
  // Klassisches Skript für den Offline-Start per Doppelklick.
  std::puts("// REG-01 · Erzeugt mit make simulator aus C und C++. Radpaare links, rechts.");
  std::printf(R"(const REG01 = {"period_ms":%d,"ticks_per_rev":[%.8g,%.8g],"loaded":)",
              WHEEL_CONTROL_PERIOD_MS, AMR_LEFT_TICKS_PER_REV, AMR_RIGHT_TICKS_PER_REV);
  if (!write_run(true))
    return 1;
  std::printf(R"(,"plain":)");
  if (!write_run(false))
    return 1;
  std::puts("};");
  return std::fflush(stdout) == 0 ? 0 : 1;
}
