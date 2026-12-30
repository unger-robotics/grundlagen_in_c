#!/bin/sh
# ju -- 30-Dez-26 -- three-offline.sh
# Nur zum Erneuern der Bibliothek. Der Simulator selbst benötigt weder npm noch einen Server.
set -eu
cd "$(dirname "$0")/.."
dest=docs/amr/vendor
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
npm install --prefix "$tmp" --ignore-scripts --no-audit --no-fund --save-exact three@0.188.0 esbuild@0.28.2
cat > "$tmp/three-entry.js" <<'JS'
export {
  WebGLRenderer, Scene, OrthographicCamera, Group, Mesh, BoxGeometry, CylinderGeometry,
  MeshStandardMaterial, MeshBasicMaterial, HemisphereLight, DirectionalLight
} from "three";
export { RoundedBoxGeometry } from "three/addons/geometries/RoundedBoxGeometry.js";
export { Line2 } from "three/addons/lines/Line2.js";
export { LineMaterial } from "three/addons/lines/LineMaterial.js";
export { LineGeometry } from "three/addons/lines/LineGeometry.js";
JS
# Shader als Zeichenketten mit maskierten Zeilenumbrüchen ausgeben. So bleiben
# ihre Leerzeichen erhalten und git diff --check kann die ganze Datei prüfen.
"$tmp/node_modules/.bin/esbuild" "$tmp/three-entry.js" --bundle --format=iife \
  --global-name=THREE --minify --legal-comments=inline --target=es2020 --supported:template-literal=false \
  --banner:js='/*! three.js 0.188.0 · MIT · see three.LICENSE.txt · scripts/three-offline.sh */' \
  --outfile="$tmp/three.min.js"
mkdir -p "$dest"
cp "$tmp/node_modules/three/LICENSE" "$dest/three.LICENSE.txt"
cp "$tmp/three.min.js" "$dest/"
