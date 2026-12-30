#ifndef CMDTOV7_TESTS_H
#define CMDTOV7_TESTS_H

// CmdToV7Tests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdToV7Controls.h"
#include "G6.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "LRL_Vector3.h"
#include "Niggli.h"
#include "ProgramHeader.h"
#include "S6.h"
#include "V7.h"

namespace CmdToV7Tests {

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

// V7 depends only on the lattice: a random change of basis (any integer
// matrix of determinant 1) gives the same V7
inline int TestSettingIndependent() {
   const Matrix_3x3 skew(1.0, 1.0, 0.0, 0.0, 1.0, 1.0, 0.0, 1.0, 2.0); // det 1: (a+b, b+c, b+2c)
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const V7 v(cell);
      // the same lattice in another basis: new vectors = skew * old vectors
      const G6 g(cell);
      const double G[3][3] = { { g[0], g[5] / 2.0, g[4] / 2.0 },
                               { g[5] / 2.0, g[1], g[3] / 2.0 },
                               { g[4] / 2.0, g[3] / 2.0, g[2] } };
      double H[3][3];
      for (int i = 0; i < 3; ++i) {
         for (int l = 0; l < 3; ++l) {
            double sum = 0.0;
            for (int j = 0; j < 3; ++j) {
               for (int k = 0; k < 3; ++k) sum += skew[3 * i + j] * G[j][k] * skew[3 * l + k];
            }
            H[i][l] = sum;
         }
      }
      const G6 other(H[0][0], H[1][1], H[2][2], 2.0 * H[1][2], 2.0 * H[0][2], 2.0 * H[0][1]);
      const V7 w{ LRL_Cell(other) };
      bool ok = true;
      for (size_t k = 0; k < 7; ++k) {
         if (!Near(v[k], w[k], v[0] + v[1] + v[2])) ok = false;
      }
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: V7 is the same in another basis of the lattice");
}

// the edges are the Niggli-reduced edges and V^(1/3) is the volume
inline int TestComponents() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const V7 v(cell);
      G6 reduced;
      Niggli::Reduce(G6(cell), reduced);
      const double volume = cell.Volume();
      const bool ok = Near(v[0], std::sqrt(reduced[0]), v[0]) && Near(v[1], std::sqrt(reduced[1]), v[1])
         && Near(v[2], std::sqrt(reduced[2]), v[2]) && Near(v[6] * v[6] * v[6], volume, volume);
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: a, b, c are Niggli-reduced edges, V^(1/3) cubed is the volume");
}

// I 10 10 10 90 90 90 is made primitive first: 8.660 x3, 7.071 x3, 500^(1/3)
inline int TestCenteredCell() {
   const LRL_Cell primitive = LatticeConverter::MakePrimitiveCell("I", LRL_Cell(10.0, 10.0, 10.0, 90.0, 90.0, 90.0));
   const V7 v(primitive);
   const double expect[7] = { std::sqrt(75.0), std::sqrt(75.0), std::sqrt(75.0),
      std::sqrt(50.0), std::sqrt(50.0), std::sqrt(50.0), std::cbrt(500.0) };
   int failures = 0;
   for (size_t k = 0; k < 7; ++k) {
      if (!Near(v[k], expect[k], 10.0)) ++failures;
   }
   std::cout << ";   V7 " << v << std::endl;
   return ReportResult(failures, 7, "components for I 10 10 10 90 90 90");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "V7 does not depend on the basis entered", TestSettingIndependent },
      { "Niggli-reduced edges and cube root of the volume", TestComponents },
      { "a centered cell is made primitive first", TestCenteredCell },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdToV7Tests(const CmdToV7Controls& controls) {
   ShowProgramHeader("CmdToV7 -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdToV7 self-tests" << std::endl;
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

} // namespace CmdToV7Tests

#endif // CMDTOV7_TESTS_H
