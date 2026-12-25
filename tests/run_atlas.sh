#!/usr/bin/env bash
# Portable math/atlas tests only; native DX11 rendering is a separate check.
set -euo pipefail
cd "$(dirname "$0")/.."
build=$(mktemp -d)
trap 'rm -rf -- "$build"' EXIT
compiler=${CXX:-c++}
for t in algebra atlas_semantics analysis_atlas map_plot categorical finite_diagram category_diagram; do
    "$compiler" -std=c++20 -O1 "tests/$t.cpp" -o "$build/$t"
    "$build/$t"
done
"$compiler" -std=c++20 -O1 tests/math_ui.cpp \
    source/graphics/imgui/{imgui,imgui_draw,imgui_tables,imgui_widgets,imgui_stdlib}.cpp -o "$build/math_ui"
"$build/math_ui"
