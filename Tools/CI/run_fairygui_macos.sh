#!/usr/bin/env bash

set -euo pipefail

repository_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
build_root="${FAIRYGUI_BUILD_ROOT:-${repository_root}/solutions_cmake/fairygui_ci_macos}"
cmake_bin="${CMAKE_BIN:-cmake}"
ctest_bin="${CTEST_BIN:-ctest}"
parallel_jobs="${CMAKE_BUILD_PARALLEL_LEVEL:-$(sysctl -n hw.logicalcpu 2>/dev/null || printf '2')}"

if [[ "$(uname -s)" != "Darwin" ]]; then
	printf 'run_fairygui_macos.sh must be executed on macOS.\n' >&2
	exit 2
fi

"${cmake_bin}" -S "${repository_root}" -B "${build_root}/appleclang" -G Ninja \
	-DCMAKE_BUILD_TYPE=Profile \
	-DCMAKE_C_COMPILER="${CC:-clang}" \
	-DCMAKE_CXX_COMPILER="${CXX:-clang++}" \
	-DOPTION_FAIRYGUI=OFF \
	-DOPTION_FAIRYGUI_TESTS=ON \
	-DOPTION_FAIRYGUI_TOOLS=OFF \
	-DOPTION_UNITY_BUILD=OFF \
	-DOPTION_PCH=OFF \
	-DOPTION_SANDBOX=OFF
"${cmake_bin}" --build "${build_root}/appleclang" --target FairyGUIUnitTest --parallel "${parallel_jobs}"
"${ctest_bin}" --test-dir "${build_root}/appleclang" -L fairygui --output-on-failure

printf 'FairyGUI macOS AppleClang validation passed.\n'
