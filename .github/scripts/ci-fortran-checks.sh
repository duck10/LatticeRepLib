#!/usr/bin/env bash
# Build FBGAOL with gfortran runtime checks and/or sanitizers and run its tests.
#     .github/scripts/ci-fortran-checks.sh [checks|sanitize|all] [build-dir]
set -euo pipefail

top=$(cd "$(dirname "$0")/../.." && pwd)
mode=${1:-all}
build=${2:-$top/build-ci}

run() { # name flags
  printf '\n==== FBGAOL: %s\n' "$1"
  cmake -S "$top/FBGAOL" -B "$build/fbgaol-$1" -G Ninja -DCMAKE_BUILD_TYPE=Debug \
        -DCMAKE_Fortran_FLAGS="$2"
  cmake --build "$build/fbgaol-$1"
  ctest --test-dir "$build/fbgaol-$1" --output-on-failure -j4
}

checks="-g -O1 -fbacktrace -fcheck=all -ffpe-trap=invalid,zero,overflow"
sanitize="-g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all"
export ASAN_OPTIONS=detect_leaks=0

case $mode in
  checks)   run checks "$checks" ;;
  sanitize) run sanitize "$sanitize" ;;
  all)      run checks "$checks"; run sanitize "$sanitize" ;;
  *) echo "usage: $0 [checks|sanitize|all] [build-dir]" >&2; exit 2 ;;
esac
