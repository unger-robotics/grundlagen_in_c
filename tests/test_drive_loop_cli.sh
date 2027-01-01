#!/bin/sh
# ju -- 30-Dez-26 -- test_drive_loop_cli.sh
# REG-01 · Beide Lastfälle einschließlich Zeitstempel und Abschaltzeitpunkt vergleichen.
set -eu
# Bei deutscher Spracheinstellung erwartet awk auf dem Mac ein Dezimalkomma.
export LC_ALL=C
demo=$1
for option in '' '--no-load'; do
  data=$("$demo" --csv $option)
  printf '%s\n' "$data" | awk -F, -v option="$option" '
    function fail() { print "Ungültige Zeile " NR " " option > "/dev/stderr"; exit 1 }
    NF != 20 { fail() }
    NR == 1 { if ($1 != "time_ms" || $19 != "yaw_rad" || $20 != "open_yaw_rad") fail(); next }
    {
      if ($1 != 20*(NR-1) || $3 != ($1 < 3200)) fail()
      if ($4 != (option == "" && $1 > 1200 && $1 <= 2400)) fail()
      if ($1 >= 3200 && ($16 || $17 || $18 || $10)) fail()
      if ($1 == 3180 && ($2 != 230 || !$16 || !$17)) fail()
      if ($1 == 3200 && ($2 != 250 || $14 < 0.1)) fail()
      if ($1 == 2400 && option == "" && ($19 > -0.07 || $20 > -0.3 || $18 != 102)) fail()
      if (option != "" && ($19 < -0.005 || $19 > 0.005 || $20 < -0.005 || $20 > 0.005)) fail()
    }
    END { if (NR != 201) exit 1 }
  '
done
for option in '--unbekannt' '--csv' '--no-load'; do
  code=0
  "$demo" "$option" "$option" >/dev/null 2>&1 || code=$?
  test "$code" -eq 2
done
echo 'Zwei Zeitreihen, Lastwechsel, CAN-01-Sperre und Aufruffehler geprüft.'
