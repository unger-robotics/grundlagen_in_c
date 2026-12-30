// ju -- 30-Dez-26 -- test_drive_loop.c
// REG-01 · Erst einzelne Übergänge, dann die geschlossene Kette über viele Fenster.
#include "drive_loop.h"
#include "motor_model.h"
#include "cases.h"
#include <math.h>

static DriveLoopInput straight(void) {
  return (DriveLoopInput){
      .command = {0.13134F, 0, 100}, .enabled = true, .has_ticks = true, .elapsed_s = 0.020F};
}

static bool near(float actual, double expected) { return fabs(actual - expected) < 0.000002; }

static bool stopped(const DriveLoop *loop) {
  const WheelLoop *left = &loop->wheels.left, *right = &loop->wheels.right;
  return loop->targets.left_target_radps == 0 && loop->targets.right_target_radps == 0 &&
         loop->reference.velocity_x_mps == 0 && loop->reference.yaw_rate_radps == 0 &&
         left->setpoint_radps == 0 && right->setpoint_radps == 0 && left->pid.integral == 0 &&
         right->pid.integral == 0 && left->pid.control_ratio == 0 &&
         right->pid.control_ratio == 0 && left->pwm.report_counts == 0 &&
         right->pwm.report_counts == 0 && left->pwm.motor_counts == 0 &&
         right->pwm.motor_counts == 0;
}

static bool cycle(DriveLoop *loop, MotorModel *model, DriveLoopInput input, bool load_right) {
  CHECK(motor_model_step(model, loop->wheels.left.pwm.motor_counts,
                         loop->wheels.right.pwm.motor_counts, load_right));
  input.left_ticks = model->left.ticks;
  input.right_ticks = model->right.ticks;
  return drive_loop_step(loop, input);
}

static bool at_rest(void) {
  DriveLoop loop = {0};
  MotorModel model = {0};
  DriveLoopInput input = straight();
  input.command.velocity_x_mps = 0;
  for (int i = 0; i < 50; ++i) {
    CHECK(cycle(&loop, &model, input, false));
    CHECK(stopped(&loop));
    CHECK(model.left.ticks == 0 && model.right.ticks == 0);
    CHECK(loop.measured.velocity_x_mps == 0 && loop.measured.yaw_rate_radps == 0);
  }
  return true;
}

static bool startup(void) {
  DriveLoop loop = {0};
  CHECK(drive_loop_step(&loop, straight()));
  CHECK(near(loop.targets.left_target_radps, 4) && near(loop.targets.right_target_radps, 4));
  CHECK(near(loop.wheels.left.setpoint_radps, 0.1));
  CHECK(near(loop.wheels.right.pid.control_ratio, 0.0402));
  CHECK(loop.wheels.left.pwm.report_counts == 10 && loop.wheels.left.pwm.motor_counts == 0);
  CHECK(drive_loop_step(&loop, straight()));
  CHECK(near(loop.wheels.right.pid.control_ratio, 0.0806));
  CHECK(loop.wheels.left.pwm.motor_counts == 35 && loop.wheels.right.pwm.motor_counts == 35);
  return true;
}

static bool causality(void) {
  DriveLoop loop = {0};
  MotorModel model = {0};
  for (int i = 1; i <= 4; ++i) {
    CHECK(cycle(&loop, &model, straight(), false));
    if (i <= 2)
      CHECK(model.left.speed_radps == 0);
    if (i == 3)
      CHECK(fabs(model.left.speed_radps - 35.0 / 255.0) < 1e-12);
    CHECK(model.left.ticks == (i == 4) && model.right.ticks == (i == 4));
  }
  CHECK(near(loop.wheels.left.pid.error_radps, 0.4 - 0.12589872));
  return true;
}

static bool observation(void) {
  DriveLoop loop = {0};
  DriveLoopInput input = straight();
  input.left_ticks = 10;
  input.right_ticks = 9;
  CHECK(drive_loop_step(&loop, input));
  CHECK(near(loop.measured.velocity_x_mps, 0.131022521));
  CHECK(near(loop.measured.yaw_rate_radps, -0.076108144));
  CHECK(near(loop.filtered.velocity_x_mps, 0.039306756));
  CHECK(near(loop.filtered.yaw_rate_radps, -0.022832443));
  CHECK(near(loop.wheels.left.pid.error_radps, 0.1 - 0.3 * 4.196624));
  CHECK(loop.wheels.left.pwm.motor_counts < loop.wheels.right.pwm.motor_counts);
  return true;
}

static bool limited_curve(void) {
  DriveLoop loop = {0};
  DriveLoopInput input = straight();
  input.command = (DriveCommand){0.178F, 1, 50};
  CHECK(drive_loop_step(&loop, input));
  CHECK(near(loop.reference.velocity_x_mps, 0.089) && near(loop.reference.yaw_rate_radps, 0.5));
  CHECK(near(loop.targets.left_target_radps, 1.355261));
  CHECK(near(loop.targets.right_target_radps, 4.065783));
  input.command.motor_limit_pct = 0;
  CHECK(drive_loop_step(&loop, input) && stopped(&loop));
  return true;
}

static bool reverse(void) {
  DriveLoop loop = {0};
  MotorModel model = {0};
  DriveLoopInput input = straight();
  input.command.velocity_x_mps *= -1;
  for (int i = 0; i < 80; ++i)
    CHECK(cycle(&loop, &model, input, false));
  CHECK(loop.filtered.velocity_x_mps < -0.10F && fabsf(loop.filtered.yaw_rate_radps) < 0.05F);
  CHECK(model.left.ticks < 0 && model.right.ticks < 0);
  CHECK(loop.wheels.left.pwm.motor_counts < 0 && loop.wheels.right.pwm.motor_counts < 0);
  return true;
}

static bool pivot(void) {
  DriveLoop loop = {0};
  MotorModel model = {0};
  DriveLoopInput input = straight();
  input.command = (DriveCommand){0.089F, 1, 100};
  for (int i = 0; i < 100; ++i) {
    CHECK(cycle(&loop, &model, input, false));
    CHECK(loop.wheels.left.pwm.motor_counts == 0 && model.left.ticks == 0);
  }
  CHECK(loop.filtered.yaw_rate_radps > 0.7F);
  CHECK(near(loop.filtered.velocity_x_mps, loop.filtered.yaw_rate_radps * 0.089));
  return true;
}

static bool unilateral(void) {
  DriveLoop a = {0};
  for (int i = 0; i < 10; ++i)
    CHECK(drive_loop_step(&a, straight()));
  DriveLoop b = a, c = a;
  DriveLoopInput input = straight();
  input.right_ticks = 10;
  CHECK(drive_loop_step(&a, straight()) && drive_loop_step(&b, input));
  CHECK(a.wheels.left.pwm.motor_counts == b.wheels.left.pwm.motor_counts);
  // Bei zehn Ticks ist die Korrektur schon negativ, liegt aber noch in der Totzone.
  CHECK(a.wheels.right.pwm.motor_counts > 0 && b.wheels.right.pwm.report_counts < 0);
  CHECK(b.wheels.right.pwm.motor_counts == 0);
  input.right_ticks = 12;
  CHECK(drive_loop_step(&c, input));
  CHECK(c.wheels.left.pwm.motor_counts == a.wheels.left.pwm.motor_counts);
  CHECK(c.wheels.right.pwm.motor_counts < 0);
  CHECK(b.measured.yaw_rate_radps > 0);
  return true;
}

static bool timing(void) {
  DriveLoop loop = {0};
  DriveLoopInput input = straight();
  const float intervals[] = {0.001F, 0.019F, 0.025F, 0.015F, 0.1F};
  double elapsed_s = 0;
  for (size_t i = 0; i < sizeof intervals / sizeof intervals[0]; ++i) {
    input.elapsed_s = intervals[i];
    elapsed_s += input.elapsed_s;
    CHECK(drive_loop_step(&loop, input));
    CHECK(near(loop.wheels.left.setpoint_radps, 5 * elapsed_s));
  }
  return true;
}

static bool rejected(DriveLoopInput input) {
  DriveLoop loop = {0};
  DriveLoopInput valid = straight();
  valid.right_ticks = 10;
  CHECK(drive_loop_step(&loop, valid));
  CHECK(loop.wheels.right.pwm.motor_counts != 0 && loop.filtered.yaw_rate_radps != 0);
  CHECK(!drive_loop_step(&loop, input));
  CHECK(stopped(&loop));
  CHECK(loop.measured.velocity_x_mps == 0 && loop.measured.yaw_rate_radps == 0);
  CHECK(loop.filtered.velocity_x_mps == 0 && loop.filtered.yaw_rate_radps == 0);
  CHECK(loop.wheels.left.raw_radps == 0 && loop.wheels.right.measured_radps == 0);
  CHECK(drive_loop_step(&loop, straight()));
  CHECK(near(loop.wheels.left.setpoint_radps, 0.1) && loop.wheels.right.pwm.motor_counts == 0);
  return true;
}

static bool bad_feedback(void) {
  DriveLoopInput input = straight();
  input.has_ticks = false;
  CHECK(rejected(input));
  input.has_ticks = true;
  input.right_ticks = 119;
  CHECK(rejected(input));
  input.right_ticks = 0;
  input.left_ticks = INT32_MIN;
  CHECK(rejected(input));
  return true;
}

static bool bad_time(void) {
  DriveLoopInput input = straight();
  const float invalid[] = {0, -1, nextafterf(0.001F, 0), nextafterf(0.1F, INFINITY), NAN, INFINITY};
  for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
    input.elapsed_s = invalid[i];
    CHECK(rejected(input));
  }
  return true;
}

static bool bad_command(void) {
  DriveLoopInput input = straight();
  const DriveCommand invalid[] = {{NAN, 1, 100}, {0, -INFINITY, 100}, {0, 0, NAN}, {1.6F, 1, 100}};
  for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
    input.command = invalid[i];
    CHECK(rejected(input));
  }
  input.enabled = false;
  CHECK(rejected(input));
  CHECK(!drive_loop_step(NULL, input));
  return true;
}

static bool timeout(void) {
  DriveLoop loop = {0};
  DriveLoopInput input = straight();
  Can01Sample sample = {true, true, 500, 210};
  const int ages[] = {210, 230, 250, 0};
  const int expected[] = {0, 35, 0, 0};
  for (size_t i = 0; i < sizeof ages / sizeof ages[0]; ++i) {
    sample.sample_age_ms = ages[i];
    input.enabled = can01_command_pct(sample, 100) != 0;
    CHECK(drive_loop_step(&loop, input));
    CHECK(loop.wheels.left.pwm.motor_counts == expected[i]);
    if (i == 2)
      CHECK(stopped(&loop));
  }
  CHECK(near(loop.wheels.left.setpoint_radps, 0.1));
  sample.distance_mm = 200;
  input.enabled = can01_command_pct(sample, 100) != 0;
  CHECK(drive_loop_step(&loop, input) && stopped(&loop));
  return true;
}

static bool coasting(void) {
  DriveLoop loop = {0};
  MotorModel model = {0};
  for (int i = 0; i < 60; ++i)
    CHECK(cycle(&loop, &model, straight(), false));
  DriveLoopInput input = straight();
  input.command.velocity_x_mps = 0.009F;
  CHECK(cycle(&loop, &model, input, false) && stopped(&loop));
  CHECK(loop.measured.velocity_x_mps > 0 && loop.filtered.velocity_x_mps > 0);
  const double speed_radps = model.left.speed_radps;
  CHECK(cycle(&loop, &model, input, false) && stopped(&loop));
  CHECK(fabs(model.left.speed_radps - 0.9 * speed_radps) < 1e-12);
  return true;
}

static bool invalid_model(void) {
  MotorModel model = {0};
  CHECK(motor_model_step(&model, 255, -255, false));
  CHECK(model.left.speed_radps == 1 && model.right.speed_radps == -1);
  CHECK(!motor_model_step(&model, 255, -256, false));
  CHECK(!motor_model_step(&model, 256, -255, false));
  CHECK(model.left.speed_radps == 1 && model.right.speed_radps == -1);
  model.right.residual_ticks = NAN;
  CHECK(!motor_model_step(&model, 50, 50, false));
  CHECK(model.left.speed_radps == 1);
  CHECK(!motor_model_step(NULL, 0, 0, false));
  return true;
}

static bool quantization(void) {
  // 0,04 rad/s ergeben je Fenster weniger als ein Zehntel Tick.
  MotorModel model = {0};
  int sum = 0;
  double angle_rad = 0;
  for (int i = 0; i < 1000; ++i) {
    CHECK(motor_model_step(&model, 1, -1, false));
    sum += model.left.ticks;
    angle_rad += model.left.speed_radps * 0.020;
    CHECK(fabs(model.left.residual_ticks) <= 0.5);
    CHECK(fabs(model.right.residual_ticks) <= 0.5);
  }
  CHECK(sum > 90 && model.right.speed_radps < 0);
  CHECK(fabs(sum - angle_rad * 748.6 / 6.283185307179586) <= 0.5);
  return true;
}

static bool tracking(void) {
  DriveLoop loop = {0};
  MotorModel model = {0};
  double velocity_sum_mps = 0, yaw_sum_radps = 0;
  for (int i = 0; i < 1500; ++i) {
    CHECK(cycle(&loop, &model, straight(), false));
    if (i >= 1400) {
      velocity_sum_mps += loop.measured.velocity_x_mps;
      yaw_sum_radps += loop.measured.yaw_rate_radps;
    }
  }
  CHECK(fabs(velocity_sum_mps / 100 - 0.13134) < 0.001);
  CHECK(fabs(yaw_sum_radps / 100) < 0.002);
  return true;
}

static bool spin(void) {
  for (int sign = -1; sign <= 1; sign += 2) {
    DriveLoop loop = {0};
    MotorModel model = {0};
    DriveLoopInput input = straight();
    input.command = (DriveCommand){0, (float)sign, 100};
    for (int i = 0; i < 100; ++i)
      CHECK(cycle(&loop, &model, input, false));
    CHECK((float)sign * loop.filtered.yaw_rate_radps > 0.7F);
    CHECK(fabsf(loop.filtered.velocity_x_mps) < 0.005F);
    CHECK(model.left.ticks * sign < 0 && model.right.ticks * sign > 0);
  }
  return true;
}

static bool saturation(void) {
  DriveLoop loop = {0};
  DriveLoopInput input = straight();
  for (int i = 0; i < 200; ++i)
    CHECK(drive_loop_step(&loop, input));
  CHECK(loop.wheels.left.pwm.motor_counts == 255 && loop.wheels.right.pid.integral == 1);
  input.enabled = false;
  CHECK(drive_loop_step(&loop, input) && stopped(&loop));
  return true;
}

static bool disturbance(void) {
  DriveLoop normal = {0}, loaded = {0};
  MotorModel a = {0}, b = {0};
  for (int i = 1; i <= 120; ++i) {
    CHECK(cycle(&normal, &a, straight(), false));
    CHECK(cycle(&loaded, &b, straight(), i > 60));
    CHECK(normal.wheels.left.pwm.motor_counts == loaded.wheels.left.pwm.motor_counts);
    if (i == 70) {
      CHECK(loaded.wheels.right.pwm.motor_counts == 135);
      CHECK(loaded.filtered.yaw_rate_radps < -0.05F);
    }
  }
  CHECK(loaded.wheels.right.pwm.motor_counts > normal.wheels.right.pwm.motor_counts);
  CHECK(loaded.filtered.velocity_x_mps < normal.filtered.velocity_x_mps);
  return true;
}

int main(int argc, char **argv) {
  const TestCase cases[] = {
      {"L01", "Stillstand über 50 Messfenster", at_rest},
      {"L02", "Sollrampe, Totzone und Anlauf", startup},
      {"L03", "PWM wirkt erst im folgenden Fenster", causality},
      {"L04", "Rohwerte für die Bewegung und EMA für den PI-Regler", observation},
      {"L05", "Halbes Motorlimit im Bogen und Nulllimit", limited_curve},
      {"L06", "Rückwärtsfahrt mit gerichteten Ticks", reverse},
      {"L07", "Drehpunkt am linken Rad", pivot},
      {"L08", "Nur die rechte Messung ändern", unilateral},
      {"L09", "Gemessener Takt mit Jitter und Grenzwerten", timing},
      {"L10", "Fehlendes oder unplausibles Encoderpaar", bad_feedback},
      {"L11", "Ungültige Fensterdauer", bad_time},
      {"L12", "Ungültiger Wunsch, Überlauf der Radziele und NULL", bad_command},
      {"L13", "CAN-01, Empfangslücke und Wiederanlauf", timeout},
      {"L14", "Stopp bei weiterlaufender Messung", coasting},
      {"L15", "Motorfehler ohne einseitige Aktualisierung", invalid_model},
      {"L16", "Tickreste über 1000 Fenster erhalten", quantization},
      {"L17", "Mittlere Geschwindigkeit nach dem Einschwingen", tracking},
      {"L18", "Drehung auf der Stelle in beide Richtungen", spin},
      {"L19", "Sättigung bei blockierten Rädern und Reset", saturation},
      {"L20", "Einseitige Last im Vergleich zum unbelasteten Antrieb", disturbance},
  };
  return run_cases(argc, argv, cases, sizeof cases / sizeof cases[0]);
}
