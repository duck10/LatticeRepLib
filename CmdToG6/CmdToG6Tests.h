#ifndef CMDTOG6_TESTS_H
#define CMDTOG6_TESTS_H

// CmdToG6Tests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdToG6Controls.h"
#include "G6.h"
#include "LRL_Cell.h"
#include "ProgramHeader.h"
#include "S6.h"

namespace CmdToG6Tests {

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

// g1..g6 = a^2, b^2, c^2, 2bc cos(alpha), 2ac cos(beta), 2ab cos(gamma)
inline int TestFormula() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const G6 g(cell);
      const double a = cell[0], b = cell[1], c = cell[2];
      const double expect[6] = { a * a, b * b, c * c,
         2.0 * b * c * std::cos(cell[3]), 2.0 * a * c * std::cos(cell[4]), 2.0 * a * b * std::cos(cell[5]) };
      bool ok = true;
      for (size_t k = 0; k < 6; ++k) {
         if (!Near(g[k], expect[k], g[0] + g[1] + g[2])) ok = false;
      }
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: G6 matches a^2 ... 2ab cos(gamma)");
}

// the lattice letter is ignored: I 10 10 10 90 90 90 -> 100 100 100 0 0 0
inline int TestCenteredCellAsEntered() {
   const G6 g(LRL_Cell(10.0, 10.0, 10.0, 90.0, 90.0, 90.0));
   const double expect[6] = { 100.0, 100.0, 100.0, 0.0, 0.0, 0.0 };
   int failures = 0;
   for (size_t k = 0; k < 6; ++k) {
      if (!Near(g[k], expect[k], 100.0)) ++failures;
   }
   std::cout << ";   G6 " << g << std::endl;
   return ReportResult(failures, 6, "components of the cubic cell 10 10 10 90 90 90");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "G6 from the cell-parameter formulas", TestFormula },
      { "a centered cell is converted as entered", TestCenteredCellAsEntered },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdToG6Tests(const CmdToG6Controls& controls) {
   ShowProgramHeader("CmdToG6 -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdToG6 self-tests" << std::endl;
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

} // namespace CmdToG6Tests

#endif // CMDTOG6_TESTS_H
