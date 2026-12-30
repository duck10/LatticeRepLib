#ifndef CMDPRIM_TESTS_H
#define CMDPRIM_TESTS_H

// CmdPrimTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CenteringMatrices.h"
#include "CmdPrimControls.h"
#include "G6.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "LRL_Vector3.h"
#include "Niggli.h"
#include "ProgramHeader.h"
#include "S6.h"
#include "Selling.h"

namespace CmdPrimTests {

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

// One kind of input: a lattice letter and the setting of its cells
struct LetterCase {
   std::string letter;
   std::string setting;   // "any", "hexagonal" or "rhombohedral"
};

inline std::vector<LetterCase> LetterCases() {
   return {
      { "P", "any" }, { "A", "any" }, { "B", "any" }, { "C", "any" }, { "I", "any" }, { "F", "any" },
      { "R", "hexagonal" }, { "H", "hexagonal" }, { "R", "rhombohedral" }, { "H", "rhombohedral" } };
}

inline std::string CaseName(const LetterCase& lc) {
   return (lc.setting == "any") ? lc.letter : lc.letter + " (" + lc.setting + " setting)";
}

// a random cell for a case: Delone-reduced (so valid) for "any", otherwise a
// cell in the hexagonal or rhombohedral setting
inline LRL_Cell RandomCellFor(const LetterCase& lc, const int n) {
   if (lc.setting == "hexagonal") {
      const double a = 8.0 + 0.037 * n;
      return LRL_Cell(a, a, 11.0 + 0.051 * n, 90.0, 90.0, 120.0);
   }
   if (lc.setting == "rhombohedral") {
      const double a = 8.0 + 0.037 * n;
      const double angle = 20.0 + 0.49 * n;  // 20 to 117.5 degrees
      return LRL_Cell(a, a, a, angle, angle, angle);
   }
   return LRL_Cell(S6::randDeloneReduced());
}

// the conventional-cell translations of a centering letter (fractional
// coordinates), unit translations included
inline std::vector<std::vector<double>> Translations(const char letter) {
   std::vector<std::vector<double>> t = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
   if (letter == 'A') t.push_back({ 0, 0.5, 0.5 });
   if (letter == 'B') t.push_back({ 0.5, 0, 0.5 });
   if (letter == 'C') t.push_back({ 0.5, 0.5, 0 });
   if (letter == 'I') t.push_back({ 0.5, 0.5, 0.5 });
   if (letter == 'F') {
      t.push_back({ 0, 0.5, 0.5 });
      t.push_back({ 0.5, 0, 0.5 });
      t.push_back({ 0.5, 0.5, 0 });
   }
   if (letter == 'R') {
      t.push_back({ 2.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0 });
      t.push_back({ 1.0 / 3.0, 2.0 / 3.0, 2.0 / 3.0 });
   }
   return t;
}

inline Matrix_3x3 MatrixForLetter(const char letter) {
   if (letter == 'A') return CenteringMatrices::A();
   if (letter == 'B') return CenteringMatrices::B();
   if (letter == 'C') return CenteringMatrices::C();
   if (letter == 'I') return CenteringMatrices::I();
   if (letter == 'F') return CenteringMatrices::F();
   if (letter == 'R') return CenteringMatrices::R();
   return CenteringMatrices::P();
}

inline bool IsInteger(const double x) {
   return std::abs(x - std::round(x)) <= 1.0E-9;
}

// Each matrix is a primitive basis of its centered lattice: every row is a
// lattice vector, every lattice translation has integer coordinates on the
// rows, and |det M| = 1 / (number of lattice points per conventional cell)
inline int TestMatricesArePrimitiveBases() {
   const std::string letters = "PABCIFR";
   int failures = 0;
   for (const char letter : letters) {
      const Matrix_3x3 M = MatrixForLetter(letter);
      const std::vector<std::vector<double>> t = Translations(letter);
      const double nPoints = static_cast<double>(t.size() - 2);
      bool ok = std::abs(std::abs(M.Det()) - 1.0 / nPoints) <= 1.0E-12;
      // coordinates of t on the primitive edges: t M^-1 (t a row vector)
      const Matrix_3x3 Minv = M.Inverse();
      for (const std::vector<double>& v : t) {
         for (int j = 0; j < 3; ++j) {   // int: Matrix_3x3 is indexed by int
            const double x = v[0] * Minv[j] + v[1] * Minv[3 + j] + v[2] * Minv[6 + j];
            if (!IsInteger(x)) ok = false;
         }
      }
      // each row of M is a lattice vector: an integer vector plus a translation
      for (int row = 0; row < 3; ++row) {
         bool rowOk = false;
         for (const std::vector<double>& v : t) {
            if (IsInteger(M[3 * row] - v[0]) && IsInteger(M[3 * row + 1] - v[1]) && IsInteger(M[3 * row + 2] - v[2])) rowOk = true;
         }
         if (!rowOk) ok = false;
      }
      if (!ok) {
         ++failures;
         std::cout << ";   matrix for " << letter << " is not a primitive basis: "
            << CenteringMatrices::ToString(M) << std::endl;
      }
   }
   return ReportResult(failures, static_cast<int>(letters.size()),
      "letters P A B C I F R: the matrix is a primitive basis of the centered lattice");
}

// Cartesian edges of a cell (rows a, b, c)
inline std::vector<std::vector<double>> CartesianEdges(const LRL_Cell& cell) {
   const double a = cell[0];
   const double b = cell[1];
   const double c = cell[2];
   const double cx = c * std::cos(cell[4]);
   const double cy = c * (std::cos(cell[3]) - std::cos(cell[4]) * std::cos(cell[5])) / std::sin(cell[5]);
   return {
      { a, 0.0, 0.0 },
      { b * std::cos(cell[5]), b * std::sin(cell[5]), 0.0 },
      { cx, cy, std::sqrt(std::max(0.0, c * c - cx * cx - cy * cy)) } };
}

inline double Dot(const std::vector<double>& u, const std::vector<double>& v) {
   return u[0] * v[0] + u[1] * v[1] + u[2] * v[2];
}

// the cell (a b c in length units, angles in degrees) of three edges
inline std::vector<double> CellOfEdges(const std::vector<std::vector<double>>& e) {
   const double pi = 4.0 * std::atan(1.0);
   const double la = std::sqrt(Dot(e[0], e[0]));
   const double lb = std::sqrt(Dot(e[1], e[1]));
   const double lc = std::sqrt(Dot(e[2], e[2]));
   return { la, lb, lc,
      std::acos(Dot(e[1], e[2]) / (lb * lc)) * 180.0 / pi,
      std::acos(Dot(e[0], e[2]) / (la * lc)) * 180.0 / pi,
      std::acos(Dot(e[0], e[1]) / (la * lb)) * 180.0 / pi };
}

// The printed cell is the cell of the edges the printed matrix gives:
// a_p = M11 a + M12 b + M13 c, and so on, computed here from Cartesian edges
inline int TestMatrixGivesPrintedCell() {
   const double pi = 4.0 * std::atan(1.0);
   int failures = 0;
   int nChecked = 0;
   for (const LetterCase& lc : LetterCases()) {
      int caseFailures = 0;
      for (int n = 0; n < nRandomCells; ++n) {
         const LRL_Cell cell = RandomCellFor(lc, n);
         const Matrix_3x3 M = CenteringMatrices::ForLattice(lc.letter, cell);
         const LRL_Cell printed = CenteringMatrices::ApplyToCell(M, cell);
         const std::vector<std::vector<double>> e = CartesianEdges(cell);
         std::vector<std::vector<double>> p(3, std::vector<double>(3, 0.0));
         for (int row = 0; row < 3; ++row) {
            for (size_t k = 0; k < 3; ++k) {
               p[static_cast<size_t>(row)][k] = M[3 * row] * e[0][k] + M[3 * row + 1] * e[1][k] + M[3 * row + 2] * e[2][k];
            }
         }
         const std::vector<double> expected = CellOfEdges(p);
         bool ok = true;
         for (size_t k = 0; k < 3; ++k) {
            if (std::abs(printed[k] - expected[k]) > 1.0E-9 * expected[k]) ok = false;
            if (std::abs(printed[k + 3] * 180.0 / pi - expected[k + 3]) > 1.0E-7) ok = false;
         }
         if (!ok) ++caseFailures;
         ++nChecked;
      }
      std::cout << ";   " << CaseName(lc) << ": wrong " << caseFailures << " of " << nRandomCells << std::endl;
      failures += caseFailures;
   }
   return ReportResult(failures, nChecked, "cells: the printed matrix applied to the input edges gives the printed cell");
}

// two G6 of the same lattice: equal Niggli cells, or (for a cell on a Niggli
// boundary, where rounding can give either of two settings) Selling-reduced
// S6 that agree under one of the 24 S6 reflections
inline bool SameLattice(const G6& a, const G6& b) {
   G6 na;
   G6 nb;
   Niggli::Reduce(a, na);
   Niggli::Reduce(b, nb);
   double diff = 0.0;
   double size = 0.0;
   for (size_t i = 0; i < 6; ++i) {
      diff += (na[i] - nb[i]) * (na[i] - nb[i]);
      size += nb[i] * nb[i];
   }
   if (diff <= 1.0E-12 * size) return true;
   S6 sa;
   S6 sb;
   Selling::Reduce(S6(a), sa);
   Selling::Reduce(S6(b), sb);
   const S6 match = sa.FindBestMatchAmongReflections(sb);
   return (sa - match).norm() <= 1.0E-6 * sa.norm();
}

// The printed cell is the same lattice as the primitive cell from
// LatticeConverter::MakePrimitiveCell, and its volume is the input volume
// times |det M|
inline int TestSameLatticeAndVolume() {
   int failures = 0;
   int nChecked = 0;
   for (const LetterCase& lc : LetterCases()) {
      int caseFailures = 0;
      for (int n = 0; n < nRandomCells; ++n) {
         const LRL_Cell cell = RandomCellFor(lc, n);
         const Matrix_3x3 M = CenteringMatrices::ForLattice(lc.letter, cell);
         const LRL_Cell printed = CenteringMatrices::ApplyToCell(M, cell);
         const LRL_Cell library = LatticeConverter::MakePrimitiveCell(lc.letter, cell);
         bool ok = SameLattice(G6(printed), G6(library));
         const double expectedVolume = cell.Volume() * std::abs(M.Det());
         if (std::abs(printed.Volume() - expectedVolume) > 1.0E-9 * expectedVolume) ok = false;
         if (!ok) ++caseFailures;
         ++nChecked;
      }
      std::cout << ";   " << CaseName(lc) << ": wrong " << caseFailures << " of " << nRandomCells << std::endl;
      failures += caseFailures;
   }
   return ReportResult(failures, nChecked,
      "cells: same lattice as MakePrimitiveCell, volume = input volume times |det M|");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "each matrix is a primitive basis of its centered lattice", TestMatricesArePrimitiveBases },
      { "the printed matrix gives the printed cell", TestMatrixGivesPrintedCell },
      { "same lattice as MakePrimitiveCell, and the right volume", TestSameLatticeAndVolume },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdPrimTests(const CmdPrimControls& controls) {
   ShowProgramHeader("CmdPrim -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdPrim self-tests" << std::endl;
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

} // namespace CmdPrimTests

#endif // CMDPRIM_TESTS_H
