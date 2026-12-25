#ifndef CMD_TO_U_TESTS_H
#define CMD_TO_U_TESTS_H

// CmdToUTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdToUControls.h"
#include "DC.h"
#include "DC7u.h"
#include "G6.h"
#include "LRL_Cell.h"
#include "LRL_Vector3.h"
#include "Niggli.h"
#include "S6.h"

namespace CmdToUTests {

const double testTolerance = 1.0E-8;

inline void PrintTestSeparator() {
   std::cout << ";" << std::endl;
   std::cout << "; ==============================================================================" << std::endl;
}

inline double SquaredLength(const Matrix_3x3& cart, const double i, const double j, const double k) {
   const double n = (cart * Vector_3(i, j, k)).Norm();
   return n * n;
}

// the seven DC7u values computed directly from the Cartesian vectors of the
// Niggli-reduced cell, as minima over the candidate diagonals
inline std::vector<double> BruteForceU(const S6& s) {
   G6 red;
   Niggli::Reduce(G6(s), red);
   const Matrix_3x3 cart = LRL_Cell(red).Cart();
   std::vector<double> u(7);
   u[0] = SquaredLength(cart, 1, 0, 0);
   u[1] = SquaredLength(cart, 0, 1, 0);
   u[2] = SquaredLength(cart, 0, 0, 1);
   u[3] = std::min(SquaredLength(cart, 0, 1, 1), SquaredLength(cart, 0, 1, -1));
   u[4] = std::min(SquaredLength(cart, 1, 0, 1), SquaredLength(cart, 1, 0, -1));
   u[5] = std::min(SquaredLength(cart, 1, 1, 0), SquaredLength(cart, 1, -1, 0));
   u[6] = std::min(std::min(SquaredLength(cart, 1, 1, 1), SquaredLength(cart, 1, 1, -1)),
      std::min(SquaredLength(cart, 1, -1, 1), SquaredLength(cart, -1, 1, 1)));
   return u;
}

// each DC7u component equals the brute-force minimum from the reduced cell
inline int TestAgainstBruteForce() {
   const int nCells = 200;
   int failures = 0;
   for (int n = 0; n < nCells; ++n) {
      const S6 s = S6::randDeloneReduced();
      const LRL_Cell cell = LRL_Cell(G6(s));
      const DC7u u(cell);
      const std::vector<double> expected = BruteForceU(s);
      bool ok = u.GetValid();
      for (size_t i = 0; i < 7; ++i) {
         if (std::abs(u[i] - expected[i]) > testTolerance * (1.0 + expected[i])) ok = false;
      }
      if (!ok) ++failures;
   }
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nCells
      << " random cells: U equals the minimum edge, face- and body-diagonal squared lengths, failures "
      << failures << std::endl;
   return failures;
}

// the seven DC7u values are seven of the 13 sorted squared lengths of DC
inline int TestSubsetOfDC13() {
   const int nCells = 200;
   int failures = 0;
   for (int n = 0; n < nCells; ++n) {
      const S6 s = S6::randDeloneReduced();
      const LRL_Cell cell = LRL_Cell(G6(s));
      const DC7u u(cell);
      // all 13 values (DC::GetVector returns only the 7 shortest)
      const DC dcAll(cell);
      std::vector<double> dc;
      for (size_t k = 0; k < dcAll.size(); ++k) dc.push_back(dcAll[k]);
      bool ok = true;
      for (size_t i = 0; i < 7; ++i) {
         size_t best = 0;
         double bestDiff = DBL_MAX;
         for (size_t k = 0; k < dc.size(); ++k) {
            const double d = std::abs(dc[k] - u[i]);
            if (d < bestDiff) {
               bestDiff = d;
               best = k;
            }
         }
         if (dc.empty() || bestDiff > testTolerance * (1.0 + u[i])) {
            ok = false;
            break;
         }
         dc.erase(dc.begin() + static_cast<std::ptrdiff_t>(best));  // each DC value used once
      }
      if (!ok) ++failures;
   }
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nCells
      << " random cells: the 7 U values are found among the 13 DC values, failures "
      << failures << std::endl;
   return failures;
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "U components are the minimum edge, face- and body-diagonal lengths", TestAgainstBruteForce },
      { "U is a subset of the 13 Dirichlet-cell squared lengths (DC)", TestSubsetOfDC13 },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdToUTests(const CmdToUControls& controls) {
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdToU self-tests" << std::endl;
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
      std::cout << "; TEST " << n << "  " << tests[n - 1].title << std::endl;
      failures += tests[n - 1].run();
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

} // namespace CmdToUTests

#endif // CMD_TO_U_TESTS_H
