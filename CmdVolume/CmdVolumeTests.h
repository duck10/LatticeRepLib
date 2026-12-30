#ifndef CMDVOLUME_TESTS_H
#define CMDVOLUME_TESTS_H

// CmdVolumeTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdVolumeControls.h"
#include "G6.h"
#include "LRL_Cell.h"
#include "ProgramHeader.h"
#include "S6.h"

namespace CmdVolumeTests {

const double testTolerance = 1.0E-9;
const int nRandomCells = 200;

inline void PrintTestSeparator() {
   std::cout << ";" << std::endl;
   std::cout << "; ==============================================================================" << std::endl;
}

inline int ReportResult(const int failures, const int nChecked, const std::string& what) {
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nChecked
      << " " << what << ", failures " << failures << std::endl;
   return failures;
}

// a random cell (Delone-reduced, so valid), as cell parameters
inline LRL_Cell RandomCell() {
   return LRL_Cell(S6::randDeloneReduced());
}

inline bool Near(const double x, const double y, const double scale) {
   return std::abs(x - y) <= testTolerance * std::max(1.0, scale);
}

// V^2 equals the determinant of the metric tensor
inline int TestDeterminant() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const G6 g(cell);
      const double g11 = g[0], g22 = g[1], g33 = g[2];
      const double g23 = g[3] / 2.0, g13 = g[4] / 2.0, g12 = g[5] / 2.0;
      const double det = g11 * (g22 * g33 - g23 * g23) - g12 * (g12 * g33 - g23 * g13) + g13 * (g12 * g23 - g22 * g13);
      const double v = cell.Volume();
      if (!Near(v * v, det, det)) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: Volume^2 equals det(metric tensor)");
}

// known volumes: cube 10 -> 1000; P 10 12 14 80 85 95 -> 1639.2
inline int TestKnownVolumes() {
   int failures = 0;
   const double cube = LRL_Cell(10.0, 10.0, 10.0, 90.0, 90.0, 90.0).Volume();
   const double triclinic = LRL_Cell(10.0, 12.0, 14.0, 80.0, 85.0, 95.0).Volume();
   if (!Near(cube, 1000.0, 1000.0)) ++failures;
   if (std::abs(triclinic - 1639.2) > 0.05) ++failures;
   std::cout << ";   cube 10: " << cube << "   P 10 12 14 80 85 95: " << triclinic << std::endl;
   return ReportResult(failures, 2, "known volumes");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "Volume^2 is the determinant of the metric tensor", TestDeterminant },
      { "known volumes", TestKnownVolumes },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdVolumeTests(const CmdVolumeControls& controls) {
   ShowProgramHeader("CmdVolume -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdVolume self-tests" << std::endl;
   for (const int n : controls.getTestNumbers()) {
      if (n >= 999) {
         ListTests(tests);
         return 0;
      }
      if (n > nTests) {
         std::cout << "; Warning: there is no test " << n
            << " (tests are 1 to " << nTests << ")" << std::endl;
      }
   }
   int failures = 0;
   int testsRun = 0;
   for (int n = 1; n <= nTests; ++n) {
      if (!controls.shouldRunTest(n)) continue;
      PrintTestSeparator();
      std::cout << "; TEST " << n << "  " << tests[static_cast<size_t>(n - 1)].title << std::endl;
      failures += tests[static_cast<size_t>(n - 1)].run();
      ++testsRun;
   }
   PrintTestSeparator();
   if (testsRun == 0) {
      std::cout << "; No tests run" << std::endl;
   }
   else {
      std::cout << "; TESTS " << ((failures == 0) ? "PASSED" : "FAILED")
         << "  (tests run: " << testsRun << ", failures: " << failures << ")" << std::endl;
   }
   return failures;
}

} // namespace CmdVolumeTests

#endif // CMDVOLUME_TESTS_H
