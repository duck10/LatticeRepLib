#ifndef CMD_TO_DC_TESTS_H
#define CMD_TO_DC_TESTS_H

// CmdToDCTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "G6.h"
#include "LRL_Cell.h"
#include "LRL_Vector3.h"
#include "MatS6.h"
#include "Niggli.h"
#include "S6.h"

#include "CmdToDCControls.h"
#include "DC.h"
#include "ProgramHeader.h"

namespace CmdToDCTests {

const double testTolerance = 1.0E-8;

inline void PrintTestSeparator() {
   std::cout << ";" << std::endl;
   std::cout << "; ==============================================================================" << std::endl;
}

// squared length of i a + j b + k c for the cell with Cartesian matrix cart
inline double SquaredLength(const Matrix_3x3& cart, const double i, const double j, const double k) {
   const double n = (cart * Vector_3(i, j, k)).Norm();
   return n * n;
}

// the 13 squared lengths of the Niggli-reduced cell's edges, face diagonals
// and body diagonals, computed directly from its Cartesian vectors, sorted
inline std::vector<double> BruteForce13(const S6& s) {
   G6 red;
   Niggli::Reduce(G6(s), red);
   const Matrix_3x3 cart = LRL_Cell(red).Cart();
   std::vector<double> v = {
      SquaredLength(cart, 1, 0, 0), SquaredLength(cart, 0, 1, 0), SquaredLength(cart, 0, 0, 1),
      SquaredLength(cart, 0, 1, 1), SquaredLength(cart, 0, 1, -1),
      SquaredLength(cart, 1, 0, 1), SquaredLength(cart, 1, 0, -1),
      SquaredLength(cart, 1, 1, 0), SquaredLength(cart, 1, -1, 0),
      SquaredLength(cart, 1, 1, 1), SquaredLength(cart, 1, 1, -1),
      SquaredLength(cart, 1, -1, 1), SquaredLength(cart, -1, 1, 1) };
   std::sort(v.begin(), v.end());
   return v;
}

inline void ReportResult(const int failures, const int nCells, const std::string& what) {
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nCells
      << " random cells: " << what << ", failures " << failures << std::endl;
}

// all 13 values of a DC
inline std::vector<double> All13(const DC& dc) {
   return dc.GetVector();
}

// DC equals the sorted squared lengths computed from the reduced cell
inline int TestAgainstBruteForce() {
   const int nCells = 200;
   int failures = 0;
   for (int n = 0; n < nCells; ++n) {
      const S6 s = S6::randDeloneReduced();
      const std::vector<double> dc = All13(DC(LRL_Cell(G6(s))));
      const std::vector<double> expected = BruteForce13(s);
      bool ok = (dc.size() == expected.size());
      for (size_t i = 0; ok && i < dc.size(); ++i) {
         if (std::abs(dc[i] - expected[i]) > testTolerance * (1.0 + expected[i])) ok = false;
      }
      if (!ok) ++failures;
   }
   ReportResult(failures, nCells, "DC equals the 13 sorted squared edge and diagonal lengths");
   return failures;
}

// the same lattice given as a different cell (an S6 reflection) gives the same DC
inline int TestSameLatticeSameDC() {
   static const std::vector<MatS6> refl = MatS6::GetReflections();
   const int nCells = 2000;  // the Dec 2026 gcc abs() fault showed in about 1 cell in 1000
   int failures = 0;
   for (int n = 0; n < nCells; ++n) {
      const S6 s = S6::randDeloneReduced();
      const S6 other = refl[static_cast<size_t>(n) % refl.size()] * s;
      const std::vector<double> a = All13(DC(LRL_Cell(G6(s))));
      const std::vector<double> b = All13(DC(LRL_Cell(G6(other))));
      bool ok = (a.size() == b.size());
      for (size_t i = 0; ok && i < a.size(); ++i) {
         if (std::abs(a[i] - b[i]) > testTolerance * (1.0 + a[i])) ok = false;
      }
      if (!ok) ++failures;
   }
   ReportResult(failures, nCells, "a reflected (equivalent) cell gives the same DC");
   return failures;
}

// GetVector gives all 13 values; GetDC7Vector gives the first (shortest) 7
inline int TestGetVectorSizes() {
   const int nCells = 100;
   int failures = 0;
   for (int n = 0; n < nCells; ++n) {
      const DC dc = DC(LRL_Cell(G6(S6::randDeloneReduced())));
      const std::vector<double> all = dc.GetVector();
      const std::vector<double> dc7 = dc.GetDC7Vector();
      bool ok = (all.size() == 13) && (dc7.size() == 7);
      for (size_t i = 0; ok && i < 7; ++i) {
         if (dc7[i] != all[i]) ok = false;
      }
      if (!ok) ++failures;
   }
   ReportResult(failures, nCells, "GetVector has 13 values, GetDC7Vector the first 7");
   return failures;
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "DC is the sorted 13 squared edge, face- and body-diagonal lengths", TestAgainstBruteForce },
      { "equivalent cells give the same DC", TestSameLatticeSameDC },
      { "GetVector gives all 13 values, GetDC7Vector the shortest 7", TestGetVectorSizes },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdToDCTests(const CmdToDCControls& controls) {
   ShowProgramHeader("CmdToDC -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdToDC self-tests" << std::endl;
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

} // namespace CmdToDCTests

#endif // CMD_TO_DC_TESTS_H
