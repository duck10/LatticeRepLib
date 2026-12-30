#ifndef CMDTOCELL_TESTS_H
#define CMDTOCELL_TESTS_H

// CmdToCellTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdToCellControls.h"
#include "G6.h"
#include "LRL_Cell.h"
#include "ProgramHeader.h"
#include "S6.h"

namespace CmdToCellTests {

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

// cell -> G6 -> cell returns the input
inline int TestRoundTripG6() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const LRL_Cell back{ G6(cell) };
      bool ok = true;
      for (size_t k = 0; k < 6; ++k) {
         if (!Near(back[k], cell[k], cell[k])) ok = false;
      }
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: cell -> G6 -> cell returns the input");
}

// cell -> S6 -> cell returns the input
inline int TestRoundTripS6() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const LRL_Cell back{ S6(cell) };
      bool ok = true;
      for (size_t k = 0; k < 6; ++k) {
         if (!Near(back[k], cell[k], cell[k])) ok = false;
      }
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: cell -> S6 -> cell returns the input");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "cell -> G6 -> cell round trip", TestRoundTripG6 },
      { "cell -> S6 -> cell round trip", TestRoundTripS6 },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdToCellTests(const CmdToCellControls& controls) {
   ShowProgramHeader("CmdToCell -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdToCell self-tests" << std::endl;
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

} // namespace CmdToCellTests

#endif // CMDTOCELL_TESTS_H
