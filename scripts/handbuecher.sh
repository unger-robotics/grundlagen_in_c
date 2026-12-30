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
for tool in pandoc xelatex rsvg-convert python3 qpdf; do
  command -v "$tool" >/dev/null || { echo "PDF-Bau benötigt $tool." >&2; exit 1; }
done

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
  images/regelkreis-vergleich.svg "$work/images/"

# Nur für die Druckfassung werden die mit schmalem geschütztem Leerzeichen
# verbundenen Messwerte an siunitx übergeben. GitHub zeigt die gleichen Einheiten.
for name in anwenderdoku entwicklerdoku; do
  sed -E -e 's/^<!-- Seitenumbruch -->$/\\newpage/' \
    -e 's/^(!\[.*\]\(.*\.svg\))$/\1{.hoch}/' \
    -e 's@([0-9]+(,[0-9]+)?) (ms|mm|m/s|m|rad/s|rad)@\\qty{\1}{\3}@g' \
    -e 's@([0-9]+) %@\\qty{\1}{\\percent}@g' \
    "docs/$name.md" > "$work/docs/$name.md"
done
make -s -C "$work" docs/anwenderdoku.pdf docs/entwicklerdoku.pdf

# Die letzten geprüften Fassungen erst nach erfolgreicher Prüfung beider Bücher ersetzen.
for pdf in "$work"/docs/*.pdf; do
  qpdf --check "$pdf"
  qpdf --json=2 --json-key=qpdf "$pdf" > "$work/links.json"
  python3 "$work/latex/linkziele.py" < "$work/links.json"
done
mv "$work"/docs/*.pdf "$out/"
printf 'Druckfassungen in %s/\n' "$out"
