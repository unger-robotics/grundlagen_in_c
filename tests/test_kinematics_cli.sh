#!/bin/sh
# ju -- 29-Dez-26 -- test_kinematics_cli.sh
# Die Einzeleingabe und die Fehlerausgänge fehlen im Vergleich der zehn festen Manöver.
set -eu
demo=$1

check_row() {
  expected=$1
  shift
  output=$("$demo" "$@")
  actual=$(printf '%s\n' "$output" | awk 'END {print $1, $2, $3, $6, $7}')
  if [ "$actual" != "$expected" ]; then
    printf 'Eingabe %s\nSoll v, Gierrate, Limit, Ziele %s\nIst %s\n' "$*" "$expected" "$actual" >&2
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

check_row '0.178 1 100 2.71052 8.13157' 0.178 1
check_row '0.178 1 50 1.35526 4.06578' 0.178 1 50
check_row '0.0099 0.0099 100 0.00000 0.00000' 0.0099 0.0099
check_row '0 1 -1 0.00000 0.00000' 0 1 -1
check_error 1 1.6 1
check_error 2 0.178
check_error 2 0.178 1 50 4
check_error 2 0,178 1
check_error 2 '' 1
check_error 2 nan 0
check_error 2 0 -inf
check_error 2 0 1 50%
check_error 2 0 1 1e99
echo "Einzeleingaben und Fehlerstatus der Kinematik-Demo geprüft."
