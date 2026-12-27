#!/usr/bin/env bash
# Portable math/atlas tests only; native DX11 rendering is a separate check.
set -euo pipefail
cd "$(dirname "$0")/.."
build=$(mktemp -d)
trap 'rm -rf -- "$build"' EXIT
compiler=${CXX:-c++}
for t in algebra math_architecture typed_carriers math_live_construction math_endpoint_refresh atlas_semantics analysis_atlas map_plot categorical finite_diagram category_diagram math_properties analysis_lab tensor_algebra foundation_atlas tensor_atlas group_theory group_atlas12 group_atlas34 group_atlas_56; do
    "$compiler" -std=c++20 -O1 "tests/$t.cpp" -o "$build/$t"
    "$build/$t"
done
# Compile the unchanged ImGui runtime once; each GUI regression owns its
# context/main and links the same production rendering implementation.
imgui=()
for t in imgui imgui_draw imgui_tables imgui_widgets imgui_stdlib; do
    "$compiler" -std=c++20 -O1 -c "source/graphics/imgui/$t.cpp" -o "$build/$t.o"
    imgui+=("$build/$t.o")
done
for t in math_ui element_probes analysis_lab_ui property_ui real_ribbon foundation_atlas_ui tensor_atlas_ui chapter_iv_ui stacked_products ui_theme group_ribbons; do
    "$compiler" -std=c++20 -O0 "tests/$t.cpp" "${imgui[@]}" -o "$build/$t"
    "$build/$t"
done
