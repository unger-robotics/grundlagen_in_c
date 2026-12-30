#!/usr/bin/env python3
# ju -- 30-Dez-26 -- regelkreis_diagramm.py
"""Zeichne den Lastversuch von REG-01 aus den beiden simulierten Fahrten."""

import csv
from pathlib import Path
import sys


def trace(rows, field, baseline, scale, color, dashed=False, steps=False):
    """Verbinde Messungen und halte die ausgegebene PWM bis zum Folgetakt."""
    points = []
    previous_y = baseline
    for row in rows:
        x = 104 + int(row["time_ms"]) * 0.21
        y = baseline - float(row[field]) * scale
        if steps:
            points.append(f"{x:.1f},{previous_y:.1f}")
        points.append(f"{x:.1f},{y:.1f}")
        previous_y = y
    dash = ' stroke-dasharray="11 7"' if dashed else ""
    return f'    <polyline stroke="{color}"{dash} points="{" ".join(points)}"/>'


def diagram(rows):
    """Prüfe Zeit, Last und Freigabe vor dem Zeichnen der Phasen."""
    times = [int(row["time_ms"]) for row in rows]
    if times != list(range(20, 4001, 20)):
        raise ValueError("Erwartet werden 200 Regelschritte von 20 bis 4000 ms.")
    for row, time_ms in zip(rows, times):
        if int(row["load_right"]) != (1200 < time_ms <= 2400) or int(row["enabled"]) != (time_ms < 3200):
            raise ValueError(f"Unerwartete Last oder Freigabe bei {time_ms} ms.")

    blue, orange = "#006c9d", "#b44108"
    svg = [
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1080 554" role="img" aria-labelledby="title desc">',
        '  <title id="title">Gierwinkel und Motor-PWM bei Last am rechten Rad</title>',
        '  <desc id="desc">Die Radregelung erhöht die rechte PWM bei Last. Die Vorsteuerung hält sie konstant. Bei der Sperre nach 3,2 Sekunden fallen beide Ausgaben auf null. Die Räder rollen aus.</desc>',
        '  <rect width="1080" height="554" rx="18" fill="#f3f7fa"/>',
        '  <g font-family="DejaVu Sans, sans-serif" fill="#1a3043" font-size="21">',
        f'    <path d="M92 33h50" stroke="{blue}" stroke-width="5"/>',
        '    <text x="154" y="40">Radregelung (PI)</text>',
        f'    <path d="M393 33h55" stroke="{orange}" stroke-width="5" stroke-dasharray="11 7"/>',
        '    <text x="460" y="40">Vorsteuerung</text>',
        '    <text x="1018" y="40" text-anchor="end" fill="#456074">Simulation · 20 ms</text>',
        '    <rect x="356" y="59" width="252" height="426" fill="#fce8d5"/>',
        '    <rect x="776" y="59" width="168" height="426" fill="#dbe6ed"/>',
        '    <text x="482" y="88" text-anchor="middle" fill="#954103">Last rechts</text>',
        '    <text x="860" y="88" text-anchor="middle">Sperre</text>',
        '    <text x="34" y="88" font-weight="bold">Gierwinkel in rad</text>',
        '    <text x="34" y="318" font-weight="bold">Motor-PWM rechts in Schritten</text>',
    ]
    for pos, label in [(112,"0"), (152,"−0,1"), (192,"−0,2"), (232,"−0,3"), (272,"−0,4"),
                       (345,"150"), (390,"100"), (435,"50"), (480,"0")]:
        svg.append(f'    <path d="M104 {pos}H944" stroke="#bbcbd7" stroke-width="1.5"/>')
        svg.append(f'    <text x="88" y="{pos+7}" text-anchor="end">{label}</text>')
    for i in range(11):
        x = 104 + i * 84
        label = f"{i*0.4:.1f}".replace(".", ",")
        svg.append(f'    <path d="M{x} 112V272M{x} 336V480" stroke="#c7d4df" stroke-dasharray="5 6"/>')
        svg.append(f'    <text x="{x}" y="514" text-anchor="middle">{label}</text>')
    svg.extend([
        '    <text x="524" y="541" text-anchor="middle">Zeit in s</text>',
        '    <g fill="none" stroke-width="3.5" stroke-linejoin="round">',
        trace(rows, "yaw_rad", 112, 400, blue),
        trace(rows, "open_yaw_rad", 112, 400, orange, dashed=True),
        trace(rows, "right_pwm", 480, 0.9, blue, steps=True),
        trace(rows, "open_pwm", 480, 0.9, orange, dashed=True, steps=True),
        "    </g>",
    ])
    for key, color in [("yaw_rad", blue), ("open_yaw_rad", orange)]:
        value = float(rows[-1][key])
        label = f"{value:.4f}".replace(".", ",").replace("-", "−")
        y = 112 - 400 * value
        svg.append(f'    <circle cx="944" cy="{y:.1f}" r="5" fill="{color}"/>')
        svg.append(f'    <text x="958" y="{y+7:.1f}" fill="{color}">{label}</text>')
    return "\n".join(svg + ["  </g>", "</svg>", ""])


if __name__ == "__main__":
    output = Path(__file__).resolve().parents[1] / "images" / "regelkreis-vergleich.svg"
    output.write_text(diagram(list(csv.DictReader(sys.stdin))), encoding="utf-8")
