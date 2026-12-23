#!/bin/sh
# Regenerate testcases/expected/*.out from the current fbgaol.
# usage: testcases/regen_expected.sh /path/to/fbgaol
# Review the result with "git diff" before committing.
exe=${1:-../fbgaol}
cd "$(dirname "$0")" || exit 1
mkdir -p expected
for f in *.in; do
  "$exe" < "$f" > "expected/${f%.in}.out" 2>&1
done
