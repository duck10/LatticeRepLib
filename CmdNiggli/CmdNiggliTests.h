#ifndef CMD_NIGGLI_TESTS_H
#define CMD_NIGGLI_TESTS_H

// CmdNiggliTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "CmdNiggliControls.h"
#include "G6.h"
#include "KrivyGruber.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "LRL_Vector3.h"
#include "Niggli.h"
#include "S6.h"

namespace CmdNiggliTests {

const double testTolerance = 1.0E-6;

inline void PrintTestSeparator() {
   std::cout << ";" << std::endl;
   std::cout << "; ==============================================================================" << std::endl;
}

inline bool SameG6(const G6& x, const G6& y) {
   for (size_t i = 0; i < 6; ++i) {
      if (std::fabs(x[i] - y[i]) > testTolerance * (1.0 + std::fabs(y[i]))) return false;
   }
   return true;
}

// the cell of the same lattice with basis rows m (integers, det +-1) applied to a, b, c
inline G6 Transformed(const G6& g, const int m[9]) {
   const Matrix_3x3 cart = LRL_Cell(g).Cart();
   const Vector_3 a = cart * Vector_3(1, 0, 0);
   const Vector_3 b = cart * Vector_3(0, 1, 0);
   const Vector_3 c = cart * Vector_3(0, 0, 1);
   const Vector_3 na = m[0] * a + m[1] * b + m[2] * c;
   const Vector_3 nb = m[3] * a + m[4] * b + m[5] * c;
   const Vector_3 nc = m[6] * a + m[7] * b + m[8] * c;
   G6 out;
   out[0] = na.Dot(na);
   out[1] = nb.Dot(nb);
   out[2] = nc.Dot(nc);
   out[3] = 2.0 * nb.Dot(nc);
   out[4] = 2.0 * na.Dot(nc);
   out[5] = 2.0 * na.Dot(nb);
   return out;
}

// n random integer matrices with entries -2..2 and determinant +-1 (fixed seed,
// so the test is the same on every run)
inline std::vector<std::vector<int> > UnimodularMatrices(const int n) {
   std::mt19937 rng(20261226);
   std::uniform_int_distribution<int> dist(-2, 2);
   std::vector<std::vector<int> > out;
   while (static_cast<int>(out.size()) < n) {
      std::vector<int> m(9);
      for (int& v : m) v = dist(rng);
      const int det = m[0] * (m[4] * m[8] - m[5] * m[7]) - m[1] * (m[3] * m[8] - m[5] * m[6])
         + m[2] * (m[3] * m[7] - m[4] * m[6]);
      if (std::abs(det) == 1) out.push_back(m);
   }
   return out;
}

inline void ReportResult(const int failures, const int n, const std::string& what) {
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << n << " " << what
      << ", failures " << failures << std::endl;
}

struct BoundaryCase {
   std::string lattice;
   LRL_Cell cell;
};

inline std::vector<BoundaryCase> BoundaryCases() {
   return {
      { "F", LRL_Cell(10, 10, 10, 90, 90, 90) },
      { "I", LRL_Cell(10, 10, 10, 90, 90, 90) },
      { "P", LRL_Cell(10, 10, 10, 90, 90, 90) },
      { "R", LRL_Cell(10, 10, 10, 90, 90, 120) },
      { "P", LRL_Cell(10, 10, 12, 90, 90, 120) },
      { "I", LRL_Cell(10, 10, 14, 90, 90, 90) },
      { "F", LRL_Cell(10, 12, 14, 90, 90, 90) },
      { "P", LRL_Cell(10, 11, 12, 80, 85, 95) },
   };
}

// Dec 2026: before the MKnorm tie fix, cubic F and tetragonal I came out
// wrong in about a third of their settings
inline int TestBoundaryLattices() {
   const std::vector<std::vector<int> > mats = UnimodularMatrices(500);
   int failures = 0;
   int n = 0;
   for (const BoundaryCase& bc : BoundaryCases()) {
      const G6 g(LatticeConverter::MakePrimitiveCell(bc.lattice, bc.cell));
      const G6 truth = KrivyGruber::Reduce(g).reducedG6;
      int caseFailures = 0;
      for (const std::vector<int>& m : mats) {
         G6 out;
         Niggli::Reduce(Transformed(g, m.data()), out);
         if (!SameG6(out, truth)) ++caseFailures;
         ++n;
      }
      if (caseFailures > 0) {
         std::cout << ";   " << caseFailures << " of " << mats.size() << " settings wrong for "
            << bc.lattice << " " << LRL_Cell_Degrees(bc.cell) << std::endl;
      }
      failures += caseFailures;
   }
   ReportResult(failures, n, "settings of 8 boundary lattices");
   return failures;
}

inline int TestRandomCells() {
   const int nCells = 5000;
   int failures = 0;
   for (int n = 0; n < nCells; ++n) {
      const G6 g(S6::randDeloneReduced());
      G6 out;
      const bool ok = Niggli::Reduce(g, out);
      if (!ok || !Niggli::IsNiggli(out) || !SameG6(out, KrivyGruber::Reduce(g).reducedG6)) ++failures;
   }
   ReportResult(failures, nCells, "random cells");
   return failures;
}

inline int TestNiggliUnchanged() {
   const int nCells = 2000;
   int failures = 0;
   for (int n = 0; n < nCells; ++n) {
      const G6 reduced = KrivyGruber::Reduce(G6(S6::randDeloneReduced())).reducedG6;
      G6 out;
      Niggli::Reduce(reduced, out);
      if (!SameG6(out, reduced)) ++failures;
   }
   ReportResult(failures, nCells, "Niggli cells reduced again");
   return failures;
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "boundary lattices in many settings reduce to the KrivyGruber cell", TestBoundaryLattices },
      { "random cells reduce to the KrivyGruber cell and pass IsNiggli", TestRandomCells },
      { "a Niggli cell is returned unchanged", TestNiggliUnchanged },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdNiggliTests(const CmdNiggliControls& controls) {
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdNiggli self-tests" << std::endl;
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

} // namespace CmdNiggliTests

#endif // CMD_NIGGLI_TESTS_H
