// ju -- 29-Dez-26 -- test_pid.c
// PID-01: feste Erwartungen aus dem Lernplan. Die Zahlenwerte sind unabhängig nachgerechnet.
#include "wheel_control.h"
#include "can01.h"
#include "cases.h"
#include <float.h>
#include <math.h>

static bool near(float actual, float expected) { return fabsf(actual - expected) < 0.000002F; }

static bool cleared(WheelPid pid) {
  return pid.error_radps == 0 && pid.filtered_rate_radps2 == 0 && pid.proportional == 0 &&
         pid.integral == 0 && pid.derivative == 0 && pid.control_ratio == 0;
}

static bool amr_defaults(void) {
  const WheelPidGains gains = wheel_pid_amr_gains();
  WheelPid pid = {0};
  CHECK(gains.kp_s_per_rad == 0.4F && gains.ki_per_rad == 0.1F && gains.kd_s2_per_rad == 0);
  CHECK(wheel_pid_step(&pid, gains, 3, 2, 0.02F));
  CHECK(near(pid.proportional, 0.4F) && near(pid.integral, 0.002F) && pid.derivative == 0);
  CHECK(near(pid.control_ratio, 0.402F));
  CHECK(wheel_pid_step(&pid, gains, 3, 2, 0.02F));
  CHECK(near(pid.control_ratio, 0.404F));
  return true;
}

static bool proportional_only(void) {
  const WheelPidGains gains = {.kp_s_per_rad = 0.25F};
  WheelPid pid = {0};
  CHECK(wheel_pid_step(&pid, gains, -3, -1, 0.02F) && pid.control_ratio == -0.5F);
  CHECK(wheel_pid_step(&pid, gains, 2, 2, 0.02F) && pid.control_ratio == 0);
  CHECK(wheel_pid_step(&pid, gains, 2, 1, 0.02F) && pid.control_ratio == 0.25F);
  return true;
}

static bool time_weighted_integral(void) {
  const WheelPidGains gains = {.ki_per_rad = 2.0F};
  WheelPid pid = {0};
  CHECK(wheel_pid_step(&pid, gains, 3, 1, 0.01F) && near(pid.control_ratio, 0.04F));
  CHECK(wheel_pid_step(&pid, gains, 3, 1, 0.03F) && near(pid.control_ratio, 0.16F));
  CHECK(wheel_pid_step(&pid, gains, 3, 3, 0.02F) && near(pid.control_ratio, 0.16F));
  return true;
}

static bool derivative_only(void) {
  const WheelPidGains gains = {.kd_s2_per_rad = 0.02F};
  WheelPid pid = {0};
  // Der erste Fehlersprung ergibt 50 rad/s², gefiltert 25. Bei konstantem Fehler halbiert er sich.
  CHECK(wheel_pid_step(&pid, gains, 1, 0, 0.02F) && near(pid.control_ratio, 0.5F));
  CHECK(wheel_pid_step(&pid, gains, 1, 0, 0.02F) && near(pid.control_ratio, 0.25F));
  CHECK(wheel_pid_step(&pid, gains, 1, 1, 0.04F) && near(pid.control_ratio, -0.25F));
  return true;
}

static bool all_terms(void) {
  const WheelPidGains gains = {0.4F, 0.1F, 0.01F};
  WheelPid pid = {0};
  CHECK(wheel_pid_step(&pid, gains, 1, 0, 0.02F));
  CHECK(near(pid.control_ratio, 0.652F));
  CHECK(wheel_pid_step(&pid, gains, 1, 1, 0.02F));
  CHECK(near(pid.derivative, -0.125F) && near(pid.control_ratio, -0.123F));
  return true;
}

static bool output_limits(void) {
  WheelPid pid = {0};
  CHECK(wheel_pid_step(&pid, wheel_pid_amr_gains(), 4, 0, 0.02F));
  CHECK(pid.control_ratio == 1 && near(pid.integral, 0.008F));
  CHECK(wheel_pid_step(&pid, wheel_pid_amr_gains(), -4, 0, 0.02F));
  CHECK(pid.control_ratio == -1 && near(pid.integral, 0));
  return true;
}

static bool anti_windup(void) {
  for (int sign = -1; sign <= 1; sign += 2) {
    WheelPid pid = {0};
    const float direction = (float)sign;
    for (int step = 0; step < 500; ++step)
      CHECK(wheel_pid_step(&pid, wheel_pid_amr_gains(), direction * 5, 0, 0.02F));
    CHECK(pid.integral == direction);
    CHECK(wheel_pid_step(&pid, wheel_pid_amr_gains(), 0, direction, 0.02F));
    CHECK(near(pid.integral, direction * 0.998F) && near(pid.control_ratio, direction * 0.598F));
  }
  return true;
}

static bool restart(void) {
  WheelPid pid = {0};
  const WheelPidGains gains = {0.4F, 0.1F, 0.01F};
  CHECK(wheel_pid_step(&pid, gains, 2, 0, 0.02F));
  wheel_pid_reset(&pid);
  CHECK(cleared(pid));
  CHECK(wheel_pid_step(&pid, gains, 1, 0, 0.02F) && near(pid.control_ratio, 0.652F));
  return true;
}

static bool timing(void) {
  WheelPid pid = {0};
  const float invalid_s[] = {-0.01F, 0, 0.00099F, 0.10001F, NAN, INFINITY};
  for (size_t i = 0; i < sizeof invalid_s / sizeof invalid_s[0]; ++i) {
    CHECK(wheel_pid_step(&pid, wheel_pid_amr_gains(), 1, 0, 0.001F));
    CHECK(wheel_pid_step(&pid, wheel_pid_amr_gains(), 1, 0, 0.1F));
    CHECK(!wheel_pid_step(&pid, wheel_pid_amr_gains(), 1, 0, invalid_s[i]) && cleared(pid));
  }
  return true;
}

static bool bad_inputs(void) {
  WheelPid pid = {0};
  const WheelPidGains gains = wheel_pid_amr_gains();
  wheel_pid_reset(NULL);
  CHECK(!wheel_pid_step(NULL, gains, 0, 0, 0.02F));
  CHECK(!wheel_pid_step(&pid, gains, NAN, 0, 0.02F));
  CHECK(!wheel_pid_step(&pid, gains, 1, -INFINITY, 0.02F));
  CHECK(!wheel_pid_step(&pid, gains, FLT_MAX, -FLT_MAX, 0.02F));
  const WheelPidGains invalid[] = {{-1, 0, 0}, {0, NAN, 0}, {0, 0, INFINITY}, {FLT_MAX, 0, 0}};
  for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
    CHECK(wheel_pid_step(&pid, gains, 1, 0, 0.02F));
    CHECK(!wheel_pid_step(&pid, invalid[i], 2, 0, 0.02F) && cleared(pid));
  }
  return true;
}

static WheelControlInput forward(void) {
  return (WheelControlInput){.enabled = true,
                             .has_ticks = true,
                             .left_target_radps = 4,
                             .right_target_radps = 4,
                             .elapsed_s = 0.02F};
}

static bool start_ramp(void) {
  WheelControl drive = {0};
  WheelControlInput input = forward();
  CHECK(WHEEL_CONTROL_PERIOD_MS == 20);
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  CHECK(near(drive.left.setpoint_radps, 0.1F) && near(drive.left.pid.control_ratio, 0.0402F));
  CHECK(drive.left.pwm.report_counts == 10 && drive.left.pwm.motor_counts == 0);
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  CHECK(near(drive.left.pid.control_ratio, 0.0806F) && drive.left.pwm.motor_counts == 35);
  WheelControl comparison = {0};
  const WheelPidGains with_d = {0.4F, 0.1F, 0.01F};
  CHECK(wheel_control_step(&comparison, with_d, input));
  CHECK(near(comparison.left.pid.control_ratio, 0.0652F));
  CHECK(wheel_control_step(&comparison, with_d, input));
  CHECK(near(comparison.right.pid.control_ratio, 0.1181F));
  input.elapsed_s = 0.03F;
  input.right_target_radps = 0.25F;
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  CHECK(near(drive.left.setpoint_radps, 0.35F) && drive.right.setpoint_radps == 0.25F);
  return true;
}

static bool encoder_feedback(void) {
  WheelControl drive = {0};
  WheelControlInput input = forward();
  input.left_ticks = 1;
  input.right_ticks = -1;
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  CHECK(near(drive.left.measured_radps, 0.12589872F));
  CHECK(near(drive.right.measured_radps, -0.12613461F));
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), forward()));
  CHECK(near(drive.left.measured_radps, 0.08812910F));
  CHECK(near(drive.right.measured_radps, -0.08829423F));
  return true;
}

static bool separate_wheels(void) {
  WheelControl drive = {0};
  WheelControlInput input = forward();
  input.left_target_radps = -4;
  for (int step = 0; step < 4; ++step)
    CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  CHECK(drive.left.pwm.motor_counts == -41 && drive.right.pwm.motor_counts == 41);
  input.left_ticks = -3;
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  CHECK(near(drive.right.pid.integral, 0.003F) && near(drive.right.pid.control_ratio, 0.203F));
  CHECK(drive.left.pwm.motor_counts == 0);
  return true;
}

static bool stop_and_release(void) {
  WheelControl drive = {0};
  WheelControlInput input = forward();
  for (int step = 0; step < 10; ++step)
    CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  CHECK(drive.left.pwm.motor_counts > 0);
  input.enabled = false;
  input.left_ticks = 1;
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  CHECK(drive.left.pwm.motor_counts == 0 && drive.right.pwm.motor_counts == 0);
  CHECK(cleared(drive.left.pid) && cleared(drive.right.pid));
  CHECK(near(drive.left.measured_radps, 0.12589872F) && drive.left.setpoint_radps == 0);
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), forward()));
  CHECK(near(drive.right.pid.control_ratio, 0.0402F));
  input = forward();
  input.left_target_radps = input.right_target_radps = 0;
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  CHECK(cleared(drive.left.pid) && cleared(drive.right.pid));
  return true;
}

static bool pwm_limits(void) {
  const float values[] = {0, 0.079F, -0.079F, 0.08F, -0.08F, 0.5F, -1, 2, NAN, INFINITY};
  const int report[] = {0, 20, -20, 20, -20, 127, -255, 255, 0, 0};
  const int motor[] = {0, 0, 0, 35, -35, 127, -255, 255, 0, 0};
  for (size_t i = 0; i < sizeof values / sizeof values[0]; ++i) {
    const WheelPwm pwm = wheel_control_pwm(values[i]);
    CHECK(pwm.report_counts == report[i] && pwm.motor_counts == motor[i]);
  }
  return true;
}

static bool pair_failure(void) {
  WheelControl drive = {0};
  const WheelPidGains gains = wheel_pid_amr_gains();
  CHECK(!wheel_control_step(NULL, gains, forward()));
  WheelControlInput bad[6];
  for (size_t i = 0; i < 6; ++i)
    bad[i] = forward();
  bad[0].has_ticks = false;
  bad[1].elapsed_s = 0;
  bad[2].left_target_radps = NAN;
  bad[3].right_target_radps = 50.01F;
  bad[4].right_ticks = INT32_MAX;
  bad[5].left_ticks = INT32_MIN;
  for (size_t i = 0; i < 6; ++i) {
    for (int step = 0; step < 3; ++step)
      CHECK(wheel_control_step(&drive, gains, forward()));
    CHECK(!wheel_control_step(&drive, gains, bad[i]));
    CHECK(cleared(drive.left.pid) && cleared(drive.right.pid));
    CHECK(drive.left.pwm.motor_counts == 0 && drive.right.pwm.motor_counts == 0);
    CHECK(drive.left.setpoint_radps == 0 && drive.right.setpoint_radps == 0);
  }
  return true;
}

static bool short_windows(void) {
  WheelControl drive = {0};
  WheelControlInput input = forward();
  input.elapsed_s = 0.001F;
  input.right_target_radps = 0;
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  CHECK(cleared(drive.left.pid) && near(drive.left.setpoint_radps, 0.005F));
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  CHECK(drive.left.pid.control_ratio > 0 && drive.right.pid.control_ratio == 0);
  return true;
}

static bool load_response(void) {
  // Identische Fahrt bis zum Abfall der gemessenen rechten Drehzahl. Nur rechts nachregeln.
  WheelControl drive = {0};
  WheelControlInput input = forward();
  for (int step = 0; step < 50; ++step) {
    input.left_ticks = input.right_ticks = step < 10 ? step : 9;
    CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  }
  const int before = drive.right.pwm.motor_counts;
  const WheelPid left_before = drive.left.pid;
  input.right_ticks = 4;
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
  CHECK(drive.right.pwm.motor_counts > before + 50);
  CHECK(fabsf(drive.left.pid.control_ratio - left_before.control_ratio) < 0.001F);
  return true;
}

static bool right_failure(void) {
  WheelControl drive = {0};
  WheelControlInput input = forward();
  input.right_ticks = -10;
  // Links bleibt P endlich, rechts läuft P über. Es darf kein einseitiger Befehl entstehen.
  const WheelPidGains extreme = {.kp_s_per_rad = FLT_MAX};
  CHECK(!wheel_control_step(&drive, extreme, input));
  CHECK(cleared(drive.left.pid) && cleared(drive.right.pid));
  CHECK(drive.left.pwm.motor_counts == 0 && drive.right.pwm.motor_counts == 0);
  CHECK(drive.left.measured_radps == 0 && drive.right.measured_radps == 0);
  CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), forward()));
  CHECK(near(drive.right.pid.control_ratio, 0.0402F));
  return true;
}

static bool can01_inhibit(void) {
  // Nur die lokale Vorwärtsübung verwendet CAN-01 als äußere Freigabe.
  WheelControl drive = {0};
  WheelControlInput input = forward();
  Can01Sample sample = {true, true, 500, 210};
  const int expected_pwm[] = {0, 35, 0, 0};
  for (size_t i = 0; i < 4; ++i) {
    input.enabled = can01_command_pct(sample, 37) > 0;
    CHECK(wheel_control_step(&drive, wheel_pid_amr_gains(), input));
    CHECK(drive.left.pwm.motor_counts == expected_pwm[i]);
    CHECK(drive.right.pwm.motor_counts == expected_pwm[i]);
    if (i == 2)
      CHECK(!input.enabled && cleared(drive.left.pid) && cleared(drive.right.pid));
    sample.sample_age_ms = i == 2 ? 0 : sample.sample_age_ms + 20;
  }
  CHECK(near(drive.left.setpoint_radps, 0.1F) && near(drive.right.setpoint_radps, 0.1F));
  return true;
}

int main(int argc, char **argv) {
  const TestCase cases[] = {
      {"P01", "AMR-Grundwerte und zwei PI-Schritte", amr_defaults},
      {"P02", "P-Anteil, Vorzeichen und Gleichlauf", proportional_only},
      {"P03", "I-Anteil bei wechselnder Fensterdauer", time_weighted_integral},
      {"P04", "D-Tiefpass, Fehlersprung und Abklingen", derivative_only},
      {"P05", "Alle drei Beiträge mit aktivem D-Anteil", all_terms},
      {"P06", "Positive und negative Ausgangsbegrenzung", output_limits},
      {"P07", "I-Begrenzung und Erholung aus der Sättigung", anti_windup},
      {"P08", "Reset und erster Schritt nach Neustart", restart},
      {"P09", "Zulässige Zeitgrenzen und ungültige Dauer", timing},
      {"P10", "Ungültige Parameter, Überlauf und fehlender Zeiger", bad_inputs},
      {"P11", "Rampe, Anlaufschwelle und Zielwert", start_ramp},
      {"P12", "Encoder pro Rad und gleitende Glättung", encoder_feedback},
      {"P13", "Gegenlauf und unabhängige Zustände", separate_wheels},
      {"P14", "Sperre, Ausrollen, Wiederfreigabe und Nullziel", stop_and_release},
      {"P15", "Meldewert und tatsächliche PWM im Modell", pwm_limits},
      {"P16", "Ungültiges Paar setzt beide Seiten zurück", pair_failure},
      {"P17", "Kurze Zeitfenster und ein stehendes Rad", short_windows},
      {"P18", "Lastsprung rechts bei gleichbleibender Drehzahl links", load_response},
      {"P19", "Rechenfehler rechts verwirft auch die linke Ausgabe", right_failure},
      {"P20", "Vorwärtsübung mit CAN-01 am Timeout und Wiederanlauf", can01_inhibit},
  };
  return run_cases(argc, argv, cases, sizeof cases / sizeof cases[0]);
}
