#!/bin/sh
# Builds the original Procesa() on a modern compiler and checks it against the 6800 reference results.
set -eu
here="$(cd "$(dirname "$0")" && pwd)"
build="$here/build"
mkdir -p "$build"
for f in PROCESA.CPP PROCESA.H MNEM.H INSTLEN.H; do
  ln -sf "../../$f" "$build/$(echo "$f" | tr 'A-Z' 'a-z')"
done
"${CXX:-c++}" -std=c++17 -funsigned-char -w -I "$here/shim" -I "$build" "$here/harness.cpp" -o "$build/harness"
exec "$build/harness"
