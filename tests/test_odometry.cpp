// ju -- 29-Dez-26 -- test_odometry.cpp
#include "odometry.hpp"
#include "cases.h"
#include <cmath>
#include <limits>
#include <initializer_list>

namespace {
constexpr double pi = 3.14159265358979323846;
constexpr double track_width_m = odometry::amr_drive.track_width_m;

bool matches(const std::optional<odometry::Pose> &actual, odometry::Pose expected) {
  // Absolute Toleranzen für die kleinen, synthetischen Teststrecken in m und rad.
  return actual && std::abs(actual->x_m - expected.x_m) < 1e-12 &&
         std::abs(actual->y_m - expected.y_m) < 1e-12 &&
         std::abs(actual->yaw_rad - expected.yaw_rad) < 1e-12;
}

bool straight_and_still() {
  CHECK(matches(odometry::integrate({}, 0, 0, track_width_m), {}));
  CHECK(matches(odometry::integrate({}, 1, 1, track_width_m), {1, 0, 0}));
  return true;
}

bool pivot() {
  CHECK(matches(odometry::integrate({}, -0.089, 0.089, track_width_m), {0, 0, 1}));
  CHECK(matches(odometry::integrate({}, 0.089, -0.089, track_width_m), {0, 0, -1}));
  return true;
}

bool quarter_circle() {
  // Das innere Rad steht. Die Achsmitte beschreibt einen Kreis mit Radius 89 mm.
  const double outer_m = track_width_m * pi / 2;
  CHECK(matches(odometry::integrate({}, 0, outer_m, track_width_m), {0.089, 0.089, pi / 2}));
  CHECK(matches(odometry::integrate({}, outer_m, 0, track_width_m), {0.089, -0.089, -pi / 2}));
  return true;
}

bool reverse_from_pose() {
  const odometry::Pose start{1, 2, pi / 2};
  CHECK(matches(odometry::integrate(start, -0.5, -0.5, track_width_m), {1, 1.5, pi / 2}));
  return true;
}

bool full_circle() {
  odometry::Pose pose;
  for (int i = 0; i < 4; ++i) {
    const auto next = odometry::integrate(pose, 0, track_width_m * pi / 2, track_width_m);
    CHECK(next.has_value());
    pose = *next;
  }
  CHECK(matches(pose, {0, 0, 2 * pi}));
  return true;
}

bool small_turn() {
  // Bei einem Winkel von 10^-8 rad liegt die Querbewegung bei rund 5 nm.
  CHECK(matches(odometry::integrate({}, 1, 1.00000000178, track_width_m),
                {1.00000000089, 0.000000005, 0.00000001}));
  return true;
}

bool invalid_geometry() {
  for (const double invalid : {0.0, -1.0, std::numeric_limits<double>::quiet_NaN(),
                               std::numeric_limits<double>::infinity()}) {
    CHECK(!odometry::integrate({}, 1, 1, invalid));
    auto drive = odometry::amr_drive;
    drive.wheel_diameter_m = invalid;
    CHECK(!odometry::integrate_ticks({}, {1, 1}, drive));
    CHECK(!odometry::integrate_speeds({}, {1, 1}, 0.08, drive));
    drive = odometry::amr_drive;
    drive.left_ticks_per_rev = invalid;
    CHECK(!odometry::integrate_ticks({}, {1, 1}, drive));
    drive = odometry::amr_drive;
    drive.right_ticks_per_rev = invalid;
    CHECK(!odometry::integrate_ticks({}, {1, 1}, drive));
  }
  return true;
}

bool invalid_motion() {
  const double nan_value = std::numeric_limits<double>::quiet_NaN();
  const double infinity = std::numeric_limits<double>::infinity();
  const double maximum = std::numeric_limits<double>::max();
  CHECK(!odometry::integrate({}, nan_value, 0, track_width_m));
  CHECK(!odometry::integrate({}, 0, -infinity, track_width_m));
  CHECK(!odometry::integrate({nan_value, 0, 0}, 0, 0, track_width_m));
  CHECK(!odometry::integrate({0, infinity, 0}, 0, 0, track_width_m));
  CHECK(!odometry::integrate({0, 0, nan_value}, 0, 0, track_width_m));
  CHECK(!odometry::integrate({}, -maximum, maximum, track_width_m));
  CHECK(!odometry::integrate({maximum, 0, 0}, maximum, maximum, track_width_m));
  auto drive = odometry::amr_drive;
  drive.wheel_diameter_m = maximum;
  CHECK(!odometry::integrate_ticks({}, {2, 2}, drive));
  CHECK(!odometry::integrate_speeds({}, {2, 2}, 10, drive));
  return true;
}

bool from_telegram() {
  // 80 ms mit −2 und +2 rad/s ergeben je 5,2536 mm in entgegengesetzter Richtung.
  const CanFrame frame{0x210, 8, {0, 0, 0, 0xC0, 0, 0, 0, 0x40}, false, false, false};
  WheelSpeeds speeds{};
  CHECK(can_decode_wheels(&frame, &speeds) == CAN_DECODE_OK);
  const auto next = odometry::integrate_speeds({1, 0, 0}, speeds, 0.080);
  CHECK(matches(next, {1, 0, 0.0105072 / 0.178}));
  return true;
}

bool calibrated_revolutions() {
  // Zehn Umdrehungen ergeben je Rad einen ganzzahligen Zuwachs.
  const double distance_m = pi * 0.06567 * 10;
  CHECK(matches(odometry::integrate_ticks({}, {7486, 7472}), {distance_m, 0, 0}));
  CHECK(matches(odometry::integrate_ticks({}, {-7486, -7472}), {-distance_m, 0, 0}));
  CHECK(matches(odometry::integrate_ticks({}, {0, 0}), {}));
  return true;
}

bool unequal_scales() {
  // Bei identischem Zählwert fährt das rechte Rad weiter. Ein gemeinsamer
  // Mittelwert würde diesen kleinen Linksbogen fälschlich als Gerade behandeln.
  CHECK(matches(odometry::integrate_ticks({}, {748, 748}),
                {0.206335993415920, 0.000223864382863, 0.002169900571577}));
  return true;
}

bool speed_interval() {
  // Für die gleiche Drehzahl bestimmt die Zeit zwischen zwei Proben den Weg.
  CHECK(matches(odometry::integrate_speeds({}, {5, 5}, 0.080), {0.013134, 0, 0}));
  CHECK(matches(odometry::integrate_speeds({}, {5, 5}, 0.040), {0.006567, 0, 0}));
  CHECK(matches(odometry::integrate_speeds({}, {0, 0}, 0.080), {}));
  for (const double invalid : {0.0, -0.01, std::numeric_limits<double>::quiet_NaN(),
                               std::numeric_limits<double>::infinity()})
    CHECK(!odometry::integrate_speeds({}, {1, 1}, invalid));

  for (const float invalid : {-50.1F, 50.1F, std::numeric_limits<float>::quiet_NaN(),
                              std::numeric_limits<float>::infinity()}) {
    CHECK(!odometry::integrate_speeds({}, {invalid, 0}, 0.080));
    CHECK(!odometry::integrate_speeds({}, {0, invalid}, 0.080));
  }
  return true;
}
} // namespace

int main(int argc, char **argv) {
  const TestCase cases[] = {
      {"O01", "Stillstand und 1 m geradeaus", straight_and_still},
      {"O02", "Drehung auf der Stelle in beide Richtungen", pivot},
      {"O03", "Links- und Rechtsbogen um ein stehendes Rad", quarter_circle},
      {"O04", "Rückwärtsfahrt aus gedrehter Ausgangslage", reverse_from_pose},
      {"O05", "Vier Bögen schließen den Kreis, Winkel bleibt fortgeschrieben", full_circle},
      {"O06", "Fast gerade Fahrt", small_turn},
      {"O07", "Ungültige Spurweite, Durchmesser und Tickzahlen", invalid_geometry},
      {"O08", "Nicht endliche Eingaben und Rechenüberläufe", invalid_motion},
      {"O09", "Vom CAN-Rahmen zur Drehung", from_telegram},
      {"O10", "Zehn Umdrehungen vorwärts und rückwärts", calibrated_revolutions},
      {"O11", "Gleiche Tickzahlen ergeben verschiedene Radwege", unequal_scales},
      {"O12", "Zeitabstand der CAN-Proben und ungültige Drehzahlen", speed_interval},
  };
  return run_cases(argc, argv, cases, sizeof cases / sizeof cases[0]);
}
