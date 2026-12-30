#ifndef CMDINVERSE_TESTS_H
#define CMDINVERSE_TESTS_H

// CmdInverseTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdInverseControls.h"
#include "G6.h"
#include "LRL_Cell.h"
#include "ProgramHeader.h"
#include "S6.h"

namespace CmdInverseTests {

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

// the reciprocal of the reciprocal is the original cell
inline int TestInverseTwice() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const LRL_Cell back = cell.Inverse().Inverse();
      bool ok = true;
      for (size_t k = 0; k < 6; ++k) {
         if (!Near(back[k], cell[k], cell[k])) ok = false;
      }
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: inverse of the inverse is the cell");
}

// V * V* = 1, and the reciprocal metric tensor is the inverse of the metric
// tensor (checked through G G* = identity)
inline int TestMetricInverse() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const LRL_Cell inv = cell.Inverse();
      const G6 g(cell);
      const G6 h(inv);
      const double G[3][3] = { { g[0], g[5] / 2.0, g[4] / 2.0 }, { g[5] / 2.0, g[1], g[3] / 2.0 }, { g[4] / 2.0, g[3] / 2.0, g[2] } };
      const double H[3][3] = { { h[0], h[5] / 2.0, h[4] / 2.0 }, { h[5] / 2.0, h[1], h[3] / 2.0 }, { h[4] / 2.0, h[3] / 2.0, h[2] } };
      bool ok = Near(cell.Volume() * inv.Volume(), 1.0, 1.0);
      for (int i = 0; i < 3; ++i) {
         for (int j = 0; j < 3; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k) sum += G[i][k] * H[k][j];
            if (!Near(sum, (i == j) ? 1.0 : 0.0, 1.0)) ok = false;
         }
      }
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: V V* = 1 and G G* = identity");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "inverse of the inverse", TestInverseTwice },
      { "reciprocal metric is the inverse metric", TestMetricInverse },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdInverseTests(const CmdInverseControls& controls) {
   ShowProgramHeader("CmdInverse -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdInverse self-tests" << std::endl;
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

} // namespace CmdInverseTests

#endif // CMDINVERSE_TESTS_H
