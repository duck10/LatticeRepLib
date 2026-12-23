#!/usr/bin/env bash
# Build everything from the top-level CMakeLists.txt and test it.
#     .github/scripts/ci-toplevel.sh [build-dir]
set -euo pipefail

top=$(cd "$(dirname "$0")/../.." && pwd)
build=${1:-$top/build-ci/top}
step() { printf '\n==== %s\n' "$*"; }

step "configure and build from the top"
cmake -S "$top" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release
# the top level only warns without Fortran; in CI that is a failure
grep -q 'FBGAOL_EXE_PATH' "$build/build.ninja" \
  || { echo "FAIL: no working Fortran compiler, FBGAOL/CmdFbgaol skipped"; exit 1; }
cmake --build "$build"

step "FBGAOL tests"
ctest --test-dir "$build" --output-on-failure --no-tests=error -j4

work=$(mktemp -d)
cd "$work"

step "CmdBgaol self tests"
printf 'TEST\n' | "$build/CmdBgaol/CmdBgaol" > bg.out 2>&1 || true
tail -12 bg.out
grep -q '^; ALL TESTS PASSED' bg.out || { echo "FAIL: CmdBgaol self tests"; exit 1; }

step "CmdFbgaol runs the fbgaol just built"
printf 'DETAILS\nCOMPACT\nI 119.353 119.47 184.789 89.76 89.9 90.22\n' \
  | "$build/CmdFbgaol/CmdFbgaol" > fb.out 2>&1 || { cat fb.out; echo "FAIL: CmdFbgaol exit status"; exit 1; }
if grep -qE 'cannot run|An error occurred' fb.out; then cat fb.out; echo "FAIL: CmdFbgaol"; exit 1; fi
grep -q '; COMPACT' fb.out || { cat fb.out; echo "FAIL: compact output not produced"; exit 1; }

step "configure through the LatticeRepLib directory"
cmake -S "$top/LatticeRepLib" -B "$work/wrapper" -G Ninja > wrapper.log 2>&1 || { cat wrapper.log; exit 1; }

echo; echo "ALL TOP-LEVEL CHECKS PASSED"
