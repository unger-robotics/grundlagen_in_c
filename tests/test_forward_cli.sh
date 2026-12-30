#!/bin/sh
# ju -- 30-Dez-26 -- test_forward_cli.sh
# Zusätzlich zu den festen Beispielen beide Aufrufarten und Fehlercodes prüfen.
set -eu
demo=$1

check_motion() {
  expected=$1
  shift
  output=$("$demo" "$@")
  actual=$(printf '%s\n' "$output" | awk 'END {print $3, $4}')
  if [ "$actual" != "$expected" ]; then
    printf 'Eingabe %s\nSoll v und Gierrate %s\nIst %s\n' "$*" "$expected" "$actual" >&2
    exit 1
  fi
}

check_error() {
  expected=$1
  shift
  result=0
  message=$("$demo" "$@" 2>&1 >/dev/null) || result=$?
  if [ "$result" -ne "$expected" ] || [ -z "$message" ]; then
    printf 'Eingabe %s ergab Status %s, erwartet %s mit Fehlermeldung.\n' "$*" "$result" "$expected" >&2
    exit 1
  fi
}

check_motion '0.131340 0.737865' 2 6
check_motion '0.000000 -0.737865' 2 -2
check_motion '0.137925 0.001450' --ticks 10 10 20
check_motion '-0.137925 -0.001450' --ticks -10 -10 20
check_motion '0.000000 0.000000' --ticks 0 0 1
check_error 1 -50.1 0
check_error 1 --ticks 119 119 20
check_error 1 --ticks 1 2 0
check_error 1 --ticks 1 2 101
check_error 2 2
check_error 2 2 6 80
check_error 2 2,0 6
check_error 2 2 nan
check_error 2 inf 2
check_error 2 --ticks 10 10
check_error 2 --ticks 1.5 2 20
check_error 2 --ticks 2147483648 0 20
check_error 2 --ticks 0 -2147483649 20
check_error 2 --ticks 10 10 20ms
echo "Drehzahlen, Encoderfenster und Fehlerstatus der Vorwärtskinematik geprüft."
