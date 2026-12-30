#ifndef CMDINVERSE_TESTS_H
#define CMDINVERSE_TESTS_H

// CmdInverseTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "CmdInverseControls.h"
#include "G6.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "Niggli.h"
#include "ReciprocalLattice.h"
#include "ProgramHeader.h"
#include "S6.h"

namespace CmdInverseTests {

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

// the reciprocal of the reciprocal is the original cell
inline int TestInverseTwice() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const LRL_Cell back = cell.Inverse().Inverse();
      bool ok = true;
      for (size_t k = 0; k < 6; ++k) {
         if (!Near(back[k], cell[k], cell[k])) ok = false;
      }
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: inverse of the inverse is the cell");
}

// V * V* = 1, and the reciprocal metric tensor is the inverse of the metric
// tensor (checked through G G* = identity)
inline int TestMetricInverse() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const LRL_Cell inv = cell.Inverse();
      const G6 g(cell);
      const G6 h(inv);
      const double G[3][3] = { { g[0], g[5] / 2.0, g[4] / 2.0 }, { g[5] / 2.0, g[1], g[3] / 2.0 }, { g[4] / 2.0, g[3] / 2.0, g[2] } };
      const double H[3][3] = { { h[0], h[5] / 2.0, h[4] / 2.0 }, { h[5] / 2.0, h[1], h[3] / 2.0 }, { h[4] / 2.0, h[3] / 2.0, h[2] } };
      bool ok = Near(cell.Volume() * inv.Volume(), 1.0, 1.0);
      for (int i = 0; i < 3; ++i) {
         for (int j = 0; j < 3; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k) sum += G[i][k] * H[k][j];
            if (!Near(sum, (i == j) ? 1.0 : 0.0, 1.0)) ok = false;
         }
      }
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: V V* = 1 and G G* = identity");
}

// a random conventional cell for a lattice letter: for R and H a hexagonal
// cell (a = b, 90 90 120), for "Rrhomb" a rhombohedral cell (a = b = c,
// alpha = beta = gamma), otherwise a random cell
inline LRL_Cell RandomCellFor(const std::string& letter, const int n) {
   if (letter == "R" || letter == "H") {
      const double a = 8.0 + 0.037 * n;
      return LRL_Cell(a, a, 11.0 + 0.051 * n, 90.0, 90.0, 120.0);
   }
   if (letter == "Rrhomb") {
      const double a = 8.0 + 0.037 * n;
      const double angle = 20.0 + 0.49 * n;  // 20 to 117.5 degrees
      return LRL_Cell(a, a, a, angle, angle, angle);
   }
   return RandomCell();
}

// the letter as entered: "Rrhomb" is R in the rhombohedral setting
inline std::string EnteredLetter(const std::string& letter) {
   return (letter == "Rrhomb") ? std::string("R") : letter;
}

// for each letter the result is the reciprocal lattice (same Niggli cell as
// the reciprocal of the primitive cell) without falling back to P
inline int TestLetterRules() {
   const std::vector<std::pair<std::string, std::string>> letters = {
      { "P", "P" }, { "I", "F" }, { "F", "I" }, { "C", "C" }, { "A", "A" }, { "B", "B" }, { "R", "R" }, { "H", "H" },
      { "Rrhomb", "R" } };
   int failures = 0;
   int nChecked = 0;
   for (const auto& lt : letters) {
      int letterFailures = 0;
      int fallbacks = 0;
      for (int n = 0; n < nRandomCells; ++n) {
         const LRL_Cell cell = RandomCellFor(lt.first, n);
         const std::string entered = EnteredLetter(lt.first);
         const ReciprocalLattice::Result r = ReciprocalLattice::Reciprocal(entered, cell);
         G6 truth;
         Niggli::Reduce(G6(LatticeConverter::MakePrimitiveCell(entered, cell).Inverse()), truth);
         if (r.primitiveFallback) ++fallbacks;
         // a fallback is still correct, but for these letters it should not happen
         if (r.primitiveFallback || r.lattice != lt.second
            || !ReciprocalLattice::SameLattice(ReciprocalLattice::ReducedPrimitive(r.lattice, r.cell), truth)) {
            ++letterFailures;
         }
         ++nChecked;
      }
      std::cout << ";   " << ((lt.first == "Rrhomb") ? std::string("R (rhombohedral setting)") : lt.first)
         << " -> " << lt.second << ": wrong " << letterFailures
         << " of " << nRandomCells << " (fell back to P: " << fallbacks << ")" << std::endl;
      failures += letterFailures;
   }
   return ReportResult(failures, nChecked, "cells: the result is the reciprocal lattice, with the expected letter");
}

// the reciprocal of the reciprocal is the original lattice letter and cell
inline int TestReciprocalTwice() {
   const std::vector<std::string> letters = { "P", "I", "F", "C", "A", "B", "R", "H", "Rrhomb" };
   int failures = 0;
   int nChecked = 0;
   for (const std::string& letter : letters) {
      for (int n = 0; n < nRandomCells; ++n) {
         const LRL_Cell cell = RandomCellFor(letter, n);
         const std::string entered = EnteredLetter(letter);
         const ReciprocalLattice::Result once = ReciprocalLattice::Reciprocal(entered, cell);
         const ReciprocalLattice::Result twice = ReciprocalLattice::Reciprocal(once.lattice, once.cell);
         bool ok = (twice.lattice == entered);
         for (size_t k = 0; k < 6; ++k) {
            if (!Near(twice.cell[k], cell[k], cell[k])) ok = false;
         }
         if (!ok) ++failures;
         ++nChecked;
      }
   }
   return ReportResult(failures, nChecked, "cells, all letters: reciprocal of the reciprocal is the input");
}

// R in neither the hexagonal nor the rhombohedral setting: no letter rule,
// so the reciprocal of the primitive cell is given (letter P), and it is
// still the reciprocal lattice
inline int TestFallback() {
   const LRL_Cell cell(10.0, 11.0, 14.0, 90.0, 90.0, 100.0);  // not a = b, 90 90 120
   const ReciprocalLattice::Result r = ReciprocalLattice::Reciprocal("R", cell);
   G6 truth;
   Niggli::Reduce(G6(LatticeConverter::MakePrimitiveCell("R", cell).Inverse()), truth);
   int failures = 0;
   if (!r.primitiveFallback || r.lattice != "P") ++failures;
   if (!ReciprocalLattice::SameLattice(ReciprocalLattice::ReducedPrimitive(r.lattice, r.cell), truth)) ++failures;
   std::cout << ";   R 10 11 14 90 90 100 -> " << r.lattice << " " << LRL_Cell_Degrees(r.cell)
      << (r.primitiveFallback ? "  (fell back to P)" : "") << std::endl;
   return ReportResult(failures, 2, "checks: R in neither setting falls back to P");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "inverse of the inverse", TestInverseTwice },
      { "reciprocal metric is the inverse metric", TestMetricInverse },
      { "each lattice letter gives the reciprocal lattice", TestLetterRules },
      { "reciprocal of the reciprocal, all letters", TestReciprocalTwice },
      { "a letter rule that does not apply falls back to P", TestFallback },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdInverseTests(const CmdInverseControls& controls) {
   ShowProgramHeader("CmdInverse -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdInverse self-tests" << std::endl;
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

} // namespace CmdInverseTests

#endif // CMDINVERSE_TESTS_H
