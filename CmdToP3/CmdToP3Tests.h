#ifndef CMDTOP3_TESTS_H
#define CMDTOP3_TESTS_H

// CmdToP3Tests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdToP3Controls.h"
#include "LRL_Cell.h"
#include "P3.h"
#include "ProgramHeader.h"
#include "S6.h"

namespace CmdToP3Tests {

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

// the three points are (a cos alpha, a sin alpha), (b cos beta, b sin beta),
// (c cos gamma, c sin gamma)
inline int TestFormula() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const P3 p(cell);
      bool ok = true;
      for (size_t k = 0; k < 3; ++k) {
         if (!Near(p[k].first, cell[k] * std::cos(cell[k + 3]), cell[k])) ok = false;
         if (!Near(p[k].second, cell[k] * std::sin(cell[k + 3]), cell[k])) ok = false;
      }
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: P3 points match the edge and angle formulas");
}

// the distance is 0 from itself, symmetric, and the length of the difference
inline int TestDistance() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const P3 p1(RandomCell());
      const P3 p2(RandomCell());
      double sum = 0.0;
      for (size_t k = 0; k < 3; ++k) {
         sum += (p1[k].first - p2[k].first) * (p1[k].first - p2[k].first)
            + (p1[k].second - p2[k].second) * (p1[k].second - p2[k].second);
      }
      const double d12 = P3::DistanceBetween(p1, p2);
      const bool ok = P3::DistanceBetween(p1, p1) == 0.0
         && Near(d12, P3::DistanceBetween(p2, p1), d12) && Near(d12, std::sqrt(sum), d12);
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random pairs: distance 0 to itself, symmetric, Euclidean");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "P3 points from the cell-parameter formulas", TestFormula },
      { "P3 distance", TestDistance },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdToP3Tests(const CmdToP3Controls& controls) {
   ShowProgramHeader("CmdToP3 -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdToP3 self-tests" << std::endl;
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

} // namespace CmdToP3Tests

#endif // CMDTOP3_TESTS_H
