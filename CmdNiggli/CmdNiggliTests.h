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
#include "MatG6.h"
#include "Niggli.h"
#include "S6.h"
#include "ProgramHeader.h"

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

// ReduceWithTransforms (used by CmdLMP3): the KrivyGruber cell and a matrix
// that maps the input to it. Dec 2026: before the tie fix, about 1 boundary
// setting in 7 came out as a non-Niggli cell.
inline int TestReduceWithTransforms() {
   const std::vector<std::vector<int> > mats = UnimodularMatrices(250);
   int failures = 0;
   int n = 0;
   for (const BoundaryCase& bc : BoundaryCases()) {
      const G6 g(LatticeConverter::MakePrimitiveCell(bc.lattice, bc.cell));
      const G6 truth = KrivyGruber::Reduce(g).reducedG6;
      for (const std::vector<int>& m : mats) {
         const G6 in = Transformed(g, m.data());
         MatG6 mG6;
         Matrix_3x3 m3d;
         G6 out;
         const bool ok = Niggli::ReduceWithTransforms(in, mG6, m3d, out, 1.0E-5);
         if (!ok || !SameG6(out, truth) || !SameG6(mG6 * in, out)) ++failures;
         ++n;
      }
   }
   ReportResult(failures, n, "ReduceWithTransforms reductions of boundary-lattice settings");
   return failures;
}

// the matrix form of Niggli::Reduce: its matrix maps the input to the output.
// Dec 2026: MKnorm left its sign change out of the matrix, so about 85% of
// these matrices were wrong.
inline int TestReduceMatrix() {
   const std::vector<std::vector<int> > mats = UnimodularMatrices(100);
   int failures = 0;
   int n = 0;
   for (const BoundaryCase& bc : BoundaryCases()) {
      const G6 g(LatticeConverter::MakePrimitiveCell(bc.lattice, bc.cell));
      for (const std::vector<int>& m : mats) {
         const G6 in = Transformed(g, m.data());
         MatG6 mat;
         G6 out;
         Niggli::Reduce(in, mat, out, 1.0E-12);
         if (!SameG6(mat * in, out)) ++failures;
         ++n;
      }
   }
   for (int i = 0; i < 1000; ++i) {
      const G6 in(S6::randDeloneReduced());
      MatG6 mat;
      G6 out;
      Niggli::Reduce(in, mat, out, 1.0E-12);
      if (!SameG6(mat * in, out)) ++failures;
      ++n;
   }
   ReportResult(failures, n, "matrix-form reductions (matrix maps input to output)");
   return failures;
}

// LatticeConverter::NiggliReduceCell with a matrix: same cell as without one,
// and the matrix maps the (centred) input cell to it
inline int TestNiggliReduceCellMatrix() {
   std::mt19937 rng(20261227);
   std::uniform_real_distribution<double> edge(8.0, 20.0);
   std::uniform_real_distribution<double> angle(60.0, 120.0);
   const std::vector<std::string> types = { "P", "A", "B", "C", "I", "F", "R" };
   int failures = 0;
   int n = 0;
   for (const std::string& t : types) {
      for (int i = 0; i < 200; ++i) {
         LRL_Cell cell;
         if (t == "P") {
            cell = LRL_Cell(edge(rng), edge(rng), edge(rng), angle(rng), angle(rng), angle(rng));
         }
         else if (t == "R") {
            const double a = edge(rng);
            cell = LRL_Cell(a, a, edge(rng), 90, 90, 120);
         }
         else {
            cell = LRL_Cell(edge(rng), edge(rng), edge(rng), 90, 90, 90);
         }
         if (!cell.IsValid()) continue;
         MatG6 mat;
         const LRL_Cell withMatrix = LatticeConverter::NiggliReduceCell(t, cell, mat);
         const LRL_Cell without = LatticeConverter::NiggliReduceCell(t, cell);
         if (!SameG6(G6(withMatrix), G6(without)) || !SameG6(mat * G6(cell), G6(withMatrix))) ++failures;
         ++n;
      }
   }
   ReportResult(failures, n, "NiggliReduceCell(lattice, cell, mat) reductions over P A B C I F R");
   return failures;
}

// delta 0, at the original size and 1000 times larger: the reductions must
// still see ties that are equal apart from rounding. Dec 2026: before the
// relative tolerance floor in Niggli.cpp, several hundred of these failed.
inline int TestSmallDeltaAndLargeCells() {
   const std::vector<std::vector<int> > mats = UnimodularMatrices(100);
   int failures = 0;
   int n = 0;
   for (const double scale : { 1.0, 1000.0 }) {
      for (const BoundaryCase& bc : BoundaryCases()) {
         const G6 g = scale * G6(LatticeConverter::MakePrimitiveCell(bc.lattice, bc.cell));
         const G6 truth = KrivyGruber::Reduce(g).reducedG6;
         for (const std::vector<int>& m : mats) {
            const G6 in = Transformed(g, m.data());
            MatG6 mat;
            G6 outMatrix;
            const bool okMatrix = Niggli::Reduce(in, mat, outMatrix, 0.0);
            MatG6 mG6;
            Matrix_3x3 m3d;
            G6 outTransforms;
            const bool okTransforms = Niggli::ReduceWithTransforms(in, mG6, m3d, outTransforms, 0.0);
            G6 outPlain;
            const bool okPlain = Niggli::ReduceWithoutMatrices(in, outPlain, 0.0);
            if (!okMatrix || !SameG6(outMatrix, truth) || !SameG6(mat * in, outMatrix)) ++failures;
            if (!okTransforms || !SameG6(outTransforms, truth) || !SameG6(mG6 * in, outTransforms)) ++failures;
            if (!okPlain || !SameG6(outPlain, truth)) ++failures;
            n += 3;
         }
      }
   }
   ReportResult(failures, n, "reductions with delta 0 (3 routines, normal and 1000x cells)");
   return failures;
}

// IsNiggli and values that should be zero: a g4, g5 or g6 of 0 changed to
// +eps or -eps (rounding from a transformation) must give the same answer as
// the exact 0. Cells with zeros that are Niggli (cP, tP, oP, mP, hP and a
// type II cell with one zero), and one that is not ((+, +, 0) is not a valid
// sign pattern: a zero belongs with the negatives). Dec 2026: IsNiggli tested
// the signs against 0.0, so +eps made the Niggli cells fail and the last
// one pass.
inline int TestIsNiggliNearZero() {
   struct ZeroCase { G6 cell; bool niggli; };
   const std::vector<ZeroCase> cases = {
      { G6(100.0, 100.0, 100.0, 0.0, 0.0, 0.0), true },        // cP
      { G6(100.0, 100.0, 144.0, 0.0, 0.0, 0.0), true },        // tP
      { G6(100.0, 121.0, 144.0, 0.0, 0.0, 0.0), true },        // oP
      { G6(100.0, 121.0, 144.0, 0.0, -50.0, 0.0), true },      // mP
      { G6(100.0, 100.0, 144.0, 0.0, 0.0, -100.0), true },     // hP
      { G6(100.0, 121.0, 144.0, -30.0, -20.0, 0.0), true },    // type II, one zero
      { G6(100.0, 121.0, 144.0, 30.0, 20.0, 0.0), false },     // (+, +, 0): not Niggli
   };
   int failures = 0;
   int nChecks = 0;
   for (const ZeroCase& c : cases) {
      const bool exact = Niggli::IsNiggli(c.cell);
      if (exact != c.niggli) {
         ++failures;
         std::cout << ";   exact zeros: IsNiggli " << exact << " (expect " << c.niggli << ") for " << c.cell << std::endl;
      }
      ++nChecks;
      const double eps = 1.0E-14 * (c.cell[0] + c.cell[1] + c.cell[2]);
      for (size_t i = 3; i < 6; ++i) {
         if (c.cell[i] != 0.0) continue;
         for (const double sign : { 1.0, -1.0 }) {
            G6 noisy(c.cell);
            noisy[i] = sign * eps;
            const bool result = Niggli::IsNiggli(noisy);
            if (result != c.niggli) {
               ++failures;
               std::cout << ";   IsNiggli " << result << " (expect " << c.niggli << ") for " << noisy << std::endl;
            }
            ++nChecks;
         }
      }
   }
   ReportResult(failures, nChecks, "IsNiggli with zeros changed to +-1E-14 * trace");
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
      { "ReduceWithTransforms gives the KrivyGruber cell and a matching matrix", TestReduceWithTransforms },
      { "the matrix form of Reduce: m * input == output", TestReduceMatrix },
      { "NiggliReduceCell with a matrix agrees with NiggliReduceCell without", TestNiggliReduceCellMatrix },
      { "delta 0 and large cells: ties equal apart from rounding are still seen", TestSmallDeltaAndLargeCells },
      { "IsNiggli: zeros changed by rounding give the same answer as exact zeros", TestIsNiggliNearZero },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdNiggliTests(const CmdNiggliControls& controls) {
   ShowProgramHeader("CmdNiggli -- TEST");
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
