#ifndef CMDTOS6_TESTS_H
#define CMDTOS6_TESTS_H

// CmdToS6Tests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdToS6Controls.h"
#include "G6.h"
#include "LRL_Cell.h"
#include "ProgramHeader.h"
#include "S6.h"

namespace CmdToS6Tests {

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

// s1 = g4/2, s2 = g5/2, s3 = g6/2, s4 = -(2g1+g5+g6)/2, s5 = -(2g2+g4+g6)/2,
// s6 = -(2g3+g4+g5)/2
inline int TestFromG6() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const G6 g(cell);
      const S6 s(cell);
      const double expect[6] = { g[3] / 2.0, g[4] / 2.0, g[5] / 2.0,
         -(2.0 * g[0] + g[4] + g[5]) / 2.0, -(2.0 * g[1] + g[3] + g[5]) / 2.0, -(2.0 * g[2] + g[3] + g[4]) / 2.0 };
      bool ok = true;
      for (size_t k = 0; k < 6; ++k) {
         if (!Near(s[k], expect[k], g[0] + g[1] + g[2])) ok = false;
      }
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: S6 matches the G6 relations");
}

// S6 -> cell -> S6 returns the input
inline int TestRoundTrip() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const S6 s = S6::randDeloneReduced();
      const S6 back{ LRL_Cell(s) };
      if ((back - s).norm() > testTolerance * std::max(1.0, s.norm())) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: S6 -> cell -> S6 returns the input");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "S6 from the G6 relations", TestFromG6 },
      { "S6 -> cell -> S6 round trip", TestRoundTrip },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdToS6Tests(const CmdToS6Controls& controls) {
   ShowProgramHeader("CmdToS6 -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdToS6 self-tests" << std::endl;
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

} // namespace CmdToS6Tests

#endif // CMDTOS6_TESTS_H
