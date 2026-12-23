#!/bin/csh
# Run every testcases/*.in through fbgaol and compare with the stored
# expected output in testcases/expected/.  Run from the FBGAOL directory.
# (With CMake, "ctest --test-dir build" does the same and tolerates
# last-digit differences between compilers.)
set fbgaol = `pwd`/fbgaol
set failed = 0
cd testcases
foreach file (*.in)
  set case = $file:r
  $fbgaol < $file >& /tmp/fbgaol_$case.$$.out
  diff -b expected/$case.out /tmp/fbgaol_$case.$$.out > /dev/null
  if ($status != 0) then
    echo "DIFFERS: $case"
    set failed = 1
  endif
  rm -f /tmp/fbgaol_$case.$$.out
end
if ($failed == 0) echo "ALL CASES MATCH"
exit $failed
