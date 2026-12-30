#ifndef CMDTOB4_TESTS_H
#define CMDTOB4_TESTS_H

// CmdToB4Tests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "B4.h"
#include "CmdToB4Controls.h"
#include "G6.h"
#include "LRL_Cell.h"
#include "LRL_Vector3.h"
#include "ProgramHeader.h"
#include "S6.h"

namespace CmdToB4Tests {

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

// the vectors have the cell's lengths and angles, and d = -(a+b+c)
inline int TestVectors() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const G6 g(cell);
      const B4 b4(cell);
      const Vector_3 a = b4[0], b = b4[1], c = b4[2], d = b4[3];
      const double scale = g[0] + g[1] + g[2];
      const bool ok = Near(a.Dot(a), g[0], scale) && Near(b.Dot(b), g[1], scale) && Near(c.Dot(c), g[2], scale)
         && Near(2.0 * b.Dot(c), g[3], scale) && Near(2.0 * a.Dot(c), g[4], scale) && Near(2.0 * a.Dot(b), g[5], scale)
         && (a + b + c + d).norm() <= testTolerance * std::sqrt(scale);
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: vector lengths and dot products match G6, a+b+c+d = 0");
}

// a lies along x and b in the x-y plane
inline int TestOrientation() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const B4 b4(cell);
      const bool ok = std::abs(b4[0][1]) <= testTolerance * cell[0] && std::abs(b4[0][2]) <= testTolerance * cell[0]
         && std::abs(b4[1][2]) <= testTolerance * cell[1];
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: a along x, b in the x-y plane");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "vectors match the cell", TestVectors },
      { "orientation of a and b", TestOrientation },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdToB4Tests(const CmdToB4Controls& controls) {
   ShowProgramHeader("CmdToB4 -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdToB4 self-tests" << std::endl;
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

} // namespace CmdToB4Tests

#endif // CMDTOB4_TESTS_H
