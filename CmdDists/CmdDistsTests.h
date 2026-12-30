#ifndef CMDDISTS_TESTS_H
#define CMDDISTS_TESTS_H

// CmdDistsTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdDistsControls.h"
#include "CmdDistsDistances.h"
#include "G6.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "ProgramHeader.h"
#include "S6.h"

namespace CmdDistsTests {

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

// a random cell (Delone-reduced, so valid)
inline LRL_Cell RandomCell() {
   return LRL_Cell(S6::randDeloneReduced());
}

// distances are compared with a tolerance scaled by the size of the cells
inline double Scale(const LRL_Cell& a, const LRL_Cell& b) {
   return std::max(G6(a).norm(), G6(b).norm());
}

// CS6Dist (and NCDist) take a square root of a difference of squares, so a
// zero distance comes out as about sqrt(machine epsilon) times the size of
// the cells (CS6Dist of a cell with itself is often 2E-6 for |G6| about
// 300), not 1E-15. A tolerance of 1E-7 times the size allows for that.
const double distanceTolerance = 1.0E-7;

// Every distance from a cell to itself is zero
inline int TestZeroToItself() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const CmdDistsDistances::PreparedCell p = CmdDistsDistances::Prepare("P", cell);
      const CmdDistsDistances::Distances d = CmdDistsDistances::Between(p, p);
      const double tol = distanceTolerance * Scale(cell, cell);
      if (std::abs(d.euclid) > tol || std::abs(d.ncdist) > tol || std::abs(d.cs6dist) > tol) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random cells: G6-Euclid, NCDist and CS6Dist from a cell to itself are 0");
}

// d(a, b) = d(b, a) for all three reported distances (NCDist is reported
// as the smaller of its two directions)
inline int TestSymmetric() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell c1 = RandomCell();
      const LRL_Cell c2 = RandomCell();
      const CmdDistsDistances::PreparedCell p1 = CmdDistsDistances::Prepare("P", c1);
      const CmdDistsDistances::PreparedCell p2 = CmdDistsDistances::Prepare("P", c2);
      const CmdDistsDistances::Distances d12 = CmdDistsDistances::Between(p1, p2);
      const CmdDistsDistances::Distances d21 = CmdDistsDistances::Between(p2, p1);
      const double tol = distanceTolerance * Scale(c1, c2);
      if (std::abs(d12.euclid - d21.euclid) > tol || std::abs(d12.ncdist - d21.ncdist) > tol
         || std::abs(d12.cs6dist - d21.cs6dist) > tol) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random pairs: each distance is the same both ways");
}

// The same lattice described two ways: a centered cell and its primitive
// cell (letter P). NCDist and CS6Dist are 0; G6-Euclid is not (it compares
// the cells as entered)
inline int TestSameLatticeTwoDescriptions() {
   const std::string letters = "ABCIF";
   int failures = 0;
   int nChecked = 0;
   int euclidNonzero = 0;
   for (const char letter : letters) {
      for (int n = 0; n < nRandomCells; ++n) {
         const std::string lattice(1, letter);
         const LRL_Cell cell = RandomCell();
         const LRL_Cell primitive = LatticeConverter::MakePrimitiveCell(lattice, cell);
         const CmdDistsDistances::PreparedCell pc = CmdDistsDistances::Prepare(lattice, cell);
         const CmdDistsDistances::PreparedCell pp = CmdDistsDistances::Prepare("P", primitive);
         const CmdDistsDistances::Distances d = CmdDistsDistances::Between(pc, pp);
         const double tol = distanceTolerance * Scale(cell, primitive);
         if (std::abs(d.ncdist) > tol || std::abs(d.cs6dist) > tol) ++failures;
         if (d.euclid > tol) ++euclidNonzero;
         ++nChecked;
      }
   }
   std::cout << ";   (G6-Euclid was nonzero for " << euclidNonzero << " of " << nChecked
      << ", as expected: it compares the cells as entered)" << std::endl;
   return ReportResult(failures, nChecked,
      "cells A B C I F and their primitive cells: NCDist and CS6Dist are 0");
}

// NCDist and CS6Dist obey the triangle inequality d(a,c) <= d(a,b) + d(b,c)
inline int TestTriangleInequality() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell c1 = RandomCell();
      const LRL_Cell c2 = RandomCell();
      const LRL_Cell c3 = RandomCell();
      const CmdDistsDistances::PreparedCell p1 = CmdDistsDistances::Prepare("P", c1);
      const CmdDistsDistances::PreparedCell p2 = CmdDistsDistances::Prepare("P", c2);
      const CmdDistsDistances::PreparedCell p3 = CmdDistsDistances::Prepare("P", c3);
      const CmdDistsDistances::Distances d12 = CmdDistsDistances::Between(p1, p2);
      const CmdDistsDistances::Distances d23 = CmdDistsDistances::Between(p2, p3);
      const CmdDistsDistances::Distances d13 = CmdDistsDistances::Between(p1, p3);
      const double tol = distanceTolerance * std::max(Scale(c1, c2), G6(c3).norm());
      if (d13.ncdist > d12.ncdist + d23.ncdist + tol || d13.cs6dist > d12.cs6dist + d23.cs6dist + tol) ++failures;
   }
   return ReportResult(failures, nRandomCells, "random triples: NCDist and CS6Dist obey the triangle inequality");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "distance from a cell to itself is 0", TestZeroToItself },
      { "distances are symmetric", TestSymmetric },
      { "one lattice, two descriptions: NCDist and CS6Dist are 0", TestSameLatticeTwoDescriptions },
      { "triangle inequality for NCDist and CS6Dist", TestTriangleInequality },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdDistsTests(const CmdDistsControls& controls) {
   ShowProgramHeader("CmdDists -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdDists self-tests" << std::endl;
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

} // namespace CmdDistsTests

#endif // CMDDISTS_TESTS_H
