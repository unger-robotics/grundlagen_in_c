# ju -- 29-Dez-26 -- pid_diagramm.py
"""Zeichne den geschlossenen Regelkreis aus der CSV-Ausgabe von pid_demo."""

import csv
from pathlib import Path
import sys


def trace(rows, field, baseline, scale, color, dashed=False):
    """Übertrage die Abtastwerte ohne zusätzliche Glättung ins Zeitdiagramm."""
    points = []
    for row in rows:
        x = 86 + int(row["time_ms"]) * 0.23
        y = baseline - float(row[field]) * scale
        points.append(f"{x:.1f},{y:.1f}")
    dash = ' stroke-dasharray="10 7"' if dashed else ""
    return f'    <polyline stroke="{color}"{dash} points="{" ".join(points)}"/>'


def diagram(rows):
    """Verwende die gleichen Zeitgrenzen für Drehzahl und PWM."""
    if [int(row["time_ms"]) for row in rows] != list(range(20, 4001, 20)):
        raise ValueError("Erwartet werden 200 Regelschritte von 20 bis 4000 ms.")
    blue, orange, dark = "#00779c", "#b54814", "#27324b"
    svg = [
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1040 550" role="img" aria-labelledby="title desc">',
        '  <title id="title">PID-01 · Simulierte Fahrt mit Last am rechten Rad</title>',
        '  <desc id="desc">Die Rampe erreicht 4 rad/s bei 0,8 s. Unter Last von 1,2 bis 2,4 s '
        'sinkt die Drehzahl rechts und die PWM steigt. Ab 3,2 s ist die PWM null, beide Räder rollen aus.</desc>',
        '  <rect width="1040" height="550" rx="18" fill="#f3f7fa"/>',
        '  <g font-family="DejaVu Sans, sans-serif" font-size="21" fill="#1a2430">',
        '    <rect x="362" y="52" width="276" height="422" fill="#fbe8d9"/>',
        '    <rect x="822" y="52" width="184" height="422" fill="#e1e9ed"/>',
        '    <g stroke="#c3d3de" stroke-width="1.5">',
    ]
    for x in range(86, 1007, 92):
        svg.append(f'      <path d="M{x} 52V474" stroke-dasharray="4 6"/>')
    for y in (78, 162, 246, 310, 390, 470):
        svg.append(f'      <path d="M86 {y}H1006"/>')
    svg.extend([
        '    </g>',
        '    <g text-anchor="end">',
        '      <text x="68" y="85">4</text><text x="68" y="169">2</text><text x="68" y="253">0</text>',
        '      <text x="68" y="317">160</text><text x="68" y="397">80</text><text x="68" y="477">0</text>',
        '    </g>',
        '    <g font-weight="bold">',
        '      <text x="24" y="33">Drehzahl in rad/s</text>',
        '      <text x="24" y="286">Motor-PWM in Schritten</text>',
        '    </g>',
        '    <g text-anchor="middle">',
        '      <text x="500" y="286" fill="#903612">Last rechts</text>',
        '      <text x="914" y="286">Ausrollen</text>',
    ])
    for index in range(11):
        label = f"{index * 0.4:.1f}".replace(".", ",")
        svg.append(f'      <text x="{86 + index * 92}" y="506">{label}</text>')
    svg.extend([
        '    </g>',
        '    <text x="1008" y="537" text-anchor="end">Zeit in s</text>',
        '    <g stroke-width="4" fill="none">',
        f'      <path d="M434 26h46" stroke="{dark}" stroke-dasharray="10 7"/>',
        f'      <path d="M640 26h46" stroke="{blue}"/><path d="M826 26h46" stroke="{orange}"/>',
        '    </g>',
        '    <text x="490" y="33">Rampe</text><text x="696" y="33">Links</text><text x="882" y="33">Rechts</text>',
        '  </g>',
        '  <g stroke-width="3.3" stroke-linejoin="round" fill="none">',
        trace(rows, "setpoint_radps", 246, 42, dark, True),
        trace(rows, "left_radps", 246, 42, blue),
        trace(rows, "right_radps", 246, 42, orange),
        trace(rows, "left_pwm", 470, 1, blue),
        trace(rows, "right_pwm", 470, 1, orange),
        '  </g>',
        '</svg>',
    ])
    return "\n".join(svg) + "\n"


if __name__ == "__main__":
    content = diagram(list(csv.DictReader(sys.stdin)))
    Path("images/pid-regelverlauf.svg").write_text(content, encoding="utf-8")
