#!/bin/sh
# Prüft den tatsächlichen Dateiinhalt und einen blockierten Zielpfad.
set -eu
programm=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
case "$(basename "$programm")" in
  datei-io)
    datei=zahlen.txt
    cat >soll <<'ENDE'
1 1
2 4
3 9
4 16
5 25
ENDE
    ;;
  class-person-v02)
    datei=personen.txt
    cat >soll <<'ENDE'
Name: kein Name - Alter: -1 - Ort: kein Ort
Name: Willi - Alter: 72 - Ort: Wuppertal
ENDE
    ;;
  *) exit 2 ;;
esac
"$programm" </dev/null >/dev/null
diff -u soll "$datei"

# Ein gleichnamiger Ordner verhindert das Anlegen der Ausgabedatei.
mkdir blockiert
cd blockiert
mkdir "$datei"
status=0
"$programm" </dev/null >ausgabe 2>fehler || status=$?
if [ "$status" -ne 1 ] || [ ! -s fehler ]; then
  echo "Fehler bei blockiertem Ziel $datei, Status $status" >&2
  exit 1
fi
echo "Dateiinhalt und Fehlerfall geprüft für $datei"
