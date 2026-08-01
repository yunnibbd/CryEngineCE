#!/usr/bin/env bash

set -euo pipefail

repository_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
build_root="${FAIRYGUI_BUILD_ROOT:-${repository_root}/solutions_cmake/fairygui_ci_linux}"
cmake_bin="${CMAKE_BIN:-cmake}"
ctest_bin="${CTEST_BIN:-ctest}"
fuzz_seconds="${FAIRYGUI_FUZZ_SECONDS:-300}"
parallel_jobs="${CMAKE_BUILD_PARALLEL_LEVEL:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || printf '2')}"

common_options=(
	-DOPTION_FAIRYGUI=OFF
	-DOPTION_FAIRYGUI_TESTS=ON
	-DOPTION_FAIRYGUI_TOOLS=OFF
	-DOPTION_UNITY_BUILD=OFF
	-DOPTION_PCH=OFF
	-DOPTION_SANDBOX=OFF
)

clang_build="${build_root}/clang_asan"
"${cmake_bin}" -S "${repository_root}" -B "${clang_build}" -G Ninja \
	-DCMAKE_BUILD_TYPE=Profile \
	-DCMAKE_C_COMPILER="${CC_CLANG:-clang}" \
	-DCMAKE_CXX_COMPILER="${CXX_CLANG:-clang++}" \
	-DOPTION_FAIRYGUI_SANITIZERS=ON \
	"${common_options[@]}"
"${cmake_bin}" --build "${clang_build}" --target FairyGUIUnitTest --parallel "${parallel_jobs}"
"${ctest_bin}" --test-dir "${clang_build}" -L fairygui --output-on-failure

fuzz_build="${build_root}/clang_fuzz"
"${cmake_bin}" -S "${repository_root}" -B "${fuzz_build}" -G Ninja \
	-DCMAKE_BUILD_TYPE=Profile \
	-DCMAKE_C_COMPILER="${CC_CLANG:-clang}" \
	-DCMAKE_CXX_COMPILER="${CXX_CLANG:-clang++}" \
	-DOPTION_FAIRYGUI=OFF \
	-DOPTION_FAIRYGUI_TESTS=OFF \
	-DOPTION_FAIRYGUI_TOOLS=OFF \
	-DOPTION_FAIRYGUI_FUZZ=ON \
	-DOPTION_UNITY_BUILD=OFF \
	-DOPTION_PCH=OFF \
	-DOPTION_SANDBOX=OFF
"${cmake_bin}" --build "${fuzz_build}" --target FairyGUIFuiFuzzer --parallel "${parallel_jobs}"

fuzzer="${fuzz_build}/Code/CryPlugins/CryFairyGUI/FairyGUIFuiFuzzer"
if [[ ! -x "${fuzzer}" ]]; then
	fuzzer="$(find "${fuzz_build}" -type f -name FairyGUIFuiFuzzer -perm -u+x -print -quit)"
fi
if [[ -z "${fuzzer}" || ! -x "${fuzzer}" ]]; then
	printf 'FairyGUIFuiFuzzer was built but its executable could not be located.\n' >&2
	exit 1
fi
fuzz_corpus="${fuzz_build}/corpus"
mkdir -p "${fuzz_corpus}"
cp "${repository_root}/Code/CryPlugins/CryFairyGUI/Tests/Fuzz/Corpus/header.seed" \
	"${fuzz_corpus}/header.seed"
base64 --decode \
	"${repository_root}/Code/CryPlugins/CryFairyGUI/Tests/Fixtures/joystick.fui.b64" \
	> "${fuzz_corpus}/joystick.fui"
"${fuzzer}" "${fuzz_corpus}" \
	-max_total_time="${fuzz_seconds}" -timeout=10 -rss_limit_mb=2048

gcc_build="${build_root}/gcc"
"${cmake_bin}" -S "${repository_root}" -B "${gcc_build}" -G Ninja \
	-DCMAKE_BUILD_TYPE=Profile \
	-DCMAKE_C_COMPILER="${CC_GCC:-gcc}" \
	-DCMAKE_CXX_COMPILER="${CXX_GCC:-g++}" \
	"${common_options[@]}"
"${cmake_bin}" --build "${gcc_build}" --target FairyGUIUnitTest --parallel "${parallel_jobs}"
"${ctest_bin}" --test-dir "${gcc_build}" -L fairygui --output-on-failure

printf 'FairyGUI Linux validation matrix passed.\n'
