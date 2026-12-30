#ifndef CMDDELONE_TESTS_H
#define CMDDELONE_TESTS_H

// CmdDeloneTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdDeloneControls.h"
#include "G6.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "Niggli.h"
#include "ProgramHeader.h"
#include "S6.h"
#include "Selling.h"

namespace CmdDeloneTests {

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

// the result is Selling-reduced (all six scalars <= 0) and the same lattice
// (same Niggli-reduced cell)
inline int TestReducedSameLattice() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      // a random cell in a skewed basis (a, a+b, c), so there is reducing to do
      const G6 g(RandomCell());
      const G6 gs(g[0], g[0] + g[1] + g[5], g[2], g[3] + g[4], g[4], 2.0 * g[0] + g[5]);
      S6 out;
      Selling::Reduce(S6(gs), out);
      const double scale = gs[0] + gs[1] + gs[2];
      bool ok = true;
      for (size_t k = 0; k < 6; ++k) {
         if (out[k] > testTolerance * scale) ok = false;
      }
      G6 n1, n2;
      Niggli::Reduce(gs, n1);
      Niggli::Reduce(G6(out), n2);
      for (size_t k = 0; k < 6; ++k) {
         if (!Near(n1[k], n2[k], scale)) ok = false;
      }
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "skewed random cells: all scalars <= 0, same Niggli cell");
}

// I 10 10 10 90 90 90 is made primitive first: all six scalars -25
inline int TestCenteredCell() {
   const LRL_Cell primitive = LatticeConverter::MakePrimitiveCell("I", LRL_Cell(10.0, 10.0, 10.0, 90.0, 90.0, 90.0));
   S6 out;
   Selling::Reduce(S6(primitive), out);
   int failures = 0;
   for (size_t k = 0; k < 6; ++k) {
      if (!Near(out[k], -25.0, 25.0)) ++failures;
   }
   std::cout << ";   S " << out << std::endl;
   return ReportResult(failures, 6, "scalars for I 10 10 10 90 90 90");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "reduced, and the same lattice", TestReducedSameLattice },
      { "a centered cell is made primitive first", TestCenteredCell },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdDeloneTests(const CmdDeloneControls& controls) {
   ShowProgramHeader("CmdDelone -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdDelone self-tests" << std::endl;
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

} // namespace CmdDeloneTests

#endif // CMDDELONE_TESTS_H
