#!/bin/sh
# ju -- 30-Dez-26 -- handbuecher.sh
# Im eigenen Arbeitsordner darf das Makefile der Vorlage PDFs neben den Quellen erzeugen.
set -eu
template_dir=${1:-}
if [ -z "$template_dir" ] || [ ! -f "$template_dir/Makefile" ] ||
   [ ! -f "$template_dir/latex/amr-notes-style.tex" ]; then
  echo 'Vorlage fehlt. Verwende make pdf SCHREIBEN_MD_PDF=/Pfad/zu/schreiben_md_pdf' >&2
  exit 1
fi
for tool in pandoc lualatex rsvg-convert python3 qpdf pdfinfo; do
  command -v "$tool" >/dev/null || { echo "PDF-Bau benötigt $tool." >&2; exit 1; }
done

sheet=Lernübersicht_eine-seite-din-a4
case "${2:-pdf}" in
  pdf) set -- docs/anwenderdoku.pdf docs/entwicklerdoku.pdf docs/benutzerinfo.pdf \
              docs/entwicklerinfo.pdf docs/lernuebersicht.pdf ;;
  lernuebersicht) set -- docs/lernuebersicht.pdf ;;
  *) echo 'Unbekanntes PDF-Ziel.' >&2; exit 1 ;;
esac

out=output/pdf
mkdir -p "$out"
work=$(mktemp -d "$out/.bau.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
trap 'exit 1' INT TERM HUP
cp "$template_dir/Makefile" "$work/"
cp -R "$template_dir/latex" "$work/"
mkdir "$work/docs" "$work/images"
cp images/can01-zeitverlauf.svg images/amr-datenfluss.svg images/pid-regelverlauf.svg \
  images/kinematik-differentialantrieb.svg images/vorwaertskinematik.svg \
  images/regelkreis-vergleich.svg images/regelkreis-signalfluss.svg "$work/images/"

# Auf den Kurzblättern entfällt das Inhaltsverzeichnis. Die Vorlage bleibt unverändert.
printf '\n%s\n' 'docs/benutzerinfo.pdf docs/entwicklerinfo.pdf docs/lernuebersicht.pdf: PANDOC_OPTS += --toc=false' >> "$work/Makefile"

# Nur für die Druckfassung werden die mit schmalem geschütztem Leerzeichen
# verbundenen Messwerte an siunitx übergeben. GitHub zeigt die gleichen Einheiten.
for target in "$@"; do
  source="${target%.pdf}.md"
  # In der temporären Makefile-Kopie bleibt der Zielname auch auf macOS in ASCII.
  if [ "$target" = docs/lernuebersicht.pdf ]; then source="docs/$sheet.md"; fi
  sed -E -e 's/^<!-- Seitenumbruch -->$/\\newpage/' \
    -e 's/^(!\[.*\]\(.*\.svg\))$/\1{.hoch}/' \
    -e 's@([0-9]+(,[0-9]+)?) (ms|mm|m/s|m|rad/s|rad)@\\qty{\1}{\3}@g' \
    -e 's@([0-9]+) %@\\qty{\1}{\\percent}@g' \
    "$source" > "$work/${target%.pdf}.md"
  case "$target" in
    docs/anwenderdoku.pdf|docs/entwicklerdoku.pdf|docs/lernuebersicht.pdf)
      grep -Fq 'CC BY 4.0' "$work/${target%.pdf}.md" || exit 1 ;;
  esac
done
# Für die zusätzliche Quellenzeile nur oben und unten etwas Platz gewinnen.
printf '%s\n' 'docs/lernuebersicht.pdf: PANDOC_OPTS += -V geometry:top=2.4cm -V geometry:bottom=2.4cm' >> "$work/Makefile"
make -s -C "$work" "$@"

# LuaLaTeX schreibt bei eingebetteten Grafiken einen zweiten Eintrag /Group. qpdf warnt
# davor mit Exitcode 3. Nur diese Warnung ist zugelassen, jede andere bricht ab.
pdf_pruefen() {
  status=0
  meldung=$(LC_ALL=C qpdf --check "$1" 2>&1) || status=$?
  if [ "$status" -eq 0 ]; then return 0; fi
  if [ "$status" -eq 3 ] && ! printf '%s\n' "$meldung" | grep '^WARNING:' |
     grep -Fvq 'dictionary has duplicated key /Group;'; then return 0; fi
  printf '%s\n' "$meldung" >&2
  return 1
}

# Vor dem Ersetzen der bisherigen Fassungen alle angeforderten PDFs prüfen.
for pdf in "$work"/docs/*.pdf; do
  pdf_pruefen "$pdf"
  qpdf --no-warn --warning-exit-0 --json=2 --json-key=qpdf "$pdf" > "$work/links.json"
  python3 "$work/latex/linkziele.py" < "$work/links.json"
done
LC_ALL=C pdfinfo "$work/docs/lernuebersicht.pdf" | awk '
  /^Pages:/ { pages = $2 }
  /^Page size:/ { width = $3; height = $5 }
  END { exit !(pages == 1 && width >= 594 && width <= 596 && height >= 841 && height <= 843) }
' || { echo 'Die Lernübersicht muss genau eine DIN-A4-Seite im Hochformat belegen.' >&2; exit 1; }
mv "$work/docs/lernuebersicht.pdf" "$work/docs/$sheet.pdf"
mv "$work"/docs/*.pdf "$out/"
printf 'Druckfassungen in %s/\n' "$out"

mkdir -p "$out/LICENSES"
cp LICENSES/MIT.txt LICENSES/CC-BY-4.0.txt docs/amr/vendor/three.LICENSE.txt "$out/LICENSES/"
