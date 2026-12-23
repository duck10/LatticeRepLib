#!/usr/bin/env bash
# Build and test FBGAOL, CmdFbgaol and CmdBgaol.  Used by .github/workflows/bgaol.yml
# and runnable by hand from the top of the repository:
#     .github/scripts/ci-bgaol.sh [build-dir]
# Needs cmake (3.24+), ninja, a C++20 compiler and a Fortran compiler (FC or
# CMAKE_Fortran_COMPILER may select one).
set -euo pipefail

top=$(cd "$(dirname "$0")/../.." && pwd)
build=${1:-$top/build-ci}
mkdir -p "$build"
cfg=(-G Ninja -DCMAKE_BUILD_TYPE=Release)

step() { printf '\n==== %s\n' "$*"; }

step "FBGAOL: configure, build, ctest"
cmake -S "$top/FBGAOL" -B "$build/fbgaol" "${cfg[@]}"
cmake --build "$build/fbgaol"
ctest --test-dir "$build/fbgaol" --output-on-failure -j4

step "CmdFbgaol: configure and build (also builds FBGAOL)"
cmake -S "$top/CmdFbgaol" -B "$build/cmdfbgaol" "${cfg[@]}"
# without a Fortran compiler CMake only warns, and CmdFbgaol then gets a relative path
grep -q 'FBGAOL_EXE_PATH' "$build/cmdfbgaol/build.ninja" \
  || { echo "FAIL: no working Fortran compiler found, fbgaol path not set"; exit 1; }
cmake --build "$build/cmdfbgaol"

step "CmdFbgaol: run from an unrelated directory (the built fbgaol must be found)"
work=$(mktemp -d)
out=$work/cmdfbgaol.out
rc=0
( cd "$work" && printf 'DETAILS\nCOMPACT\nI 119.353 119.47 184.789 89.76 89.9 90.22\n' \
    | "$build/cmdfbgaol/CmdFbgaol" > "$out" 2>&1 ) || rc=$?
cat "$out"
if [ "$rc" -ne 0 ]; then
  echo "FAIL: CmdFbgaol exit status $rc"
  find "$build/cmdfbgaol" -type f -name 'fbgaol*' -exec ls -l {} +
  exit 1
fi
if grep -q -E 'cannot run|An error occurred' "$out"; then echo "FAIL: CmdFbgaol could not run fbgaol"; exit 1; fi
# the full-precision cell must reach fbgaol (it used to be rounded to 3 digits)
grep -q '119.353 119.47 184.789' "$out" || { echo "FAIL: cell was altered before reaching fbgaol"; exit 1; }
grep -q '; COMPACT' "$out" || { echo "FAIL: compact output not produced"; exit 1; }

step "CmdBgaol: configure and build"
cmake -S "$top/CmdBgaol" -B "$build/cmdbgaol" "${cfg[@]}"
cmake --build "$build/cmdbgaol"

step "CmdBgaol: built-in self tests (they compare with stored Fortran results)"
# CmdBgaol exits 0 even when tests fail, so look at the final line
tout=$work/cmdbgaol-tests.out
printf 'TEST\n' | "$build/cmdbgaol/CmdBgaol" > "$tout" 2>&1 || true
tail -12 "$tout"
grep -q '^; ALL TESTS PASSED' "$tout" || { echo "FAIL: CmdBgaol self tests"; exit 1; }

echo; echo "ALL BGAOL CHECKS PASSED"
