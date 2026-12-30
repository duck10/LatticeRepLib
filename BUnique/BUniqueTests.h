#ifndef BUNIQUE_TESTS_H
#define BUNIQUE_TESTS_H

// BUniqueTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "BUniqueControls.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "MatrixCellOperator.h"
#include "ProgramHeader.h"

namespace BUniqueTests {

   const double testTolerance = 1.0E-8;

   inline void PrintTestSeparator() {
      std::cout << ";" << std::endl;
      std::cout << "; ==============================================================================" << std::endl;
   }

   inline bool SameCell(const LRL_Cell& c1, const LRL_Cell& c2) {
      for (size_t i = 0; i < 6; ++i) {
         if (std::abs(c1[i] - c2[i]) > testTolerance) return false;
      }
      return true;
   }

   // checks that apply to every accepted result: beta is the unique angle,
   // a <= c, det = +1, and the cell is the input transformed by the matrix
   inline int CheckResult(const std::string& label, const std::string& lattice, const LRL_Cell& input,
      const BUniqueResult& r, const double toleranceDegrees) {
      int failures = 0;
      std::cout << ";   " << label << "  input " << lattice << " " << LRL_Cell_Degrees(input) << std::endl;
      if (!r.accepted) {
         std::cout << ";      FAIL  not accepted" << std::endl;
         return 1;
      }
      std::cout << ";      output " << r.lattice << " " << LRL_Cell_Degrees(r.cell) << std::endl;
      if (UniqueAngleIndex(r.cell, toleranceDegrees) != 1) {
         std::cout << ";      FAIL  beta is not the unique angle" << std::endl;
         ++failures;
      }
      if (r.cell[0] > r.cell[2] + testTolerance) {
         std::cout << ";      FAIL  a > c" << std::endl;
         ++failures;
      }
      if (r.cell[4] <= 2.0 * std::atan(1.0)) {
         std::cout << ";      FAIL  beta is not obtuse" << std::endl;
         ++failures;
      }
      if (std::abs(r.matrix.Det() - 1.0) > testTolerance) {
         std::cout << ";      FAIL  determinant " << r.matrix.Det() << std::endl;
         ++failures;
      }
      if (!SameCell(r.cell, r.matrix * input)) {
         std::cout << ";      FAIL  output cell is not matrix * input" << std::endl;
         ++failures;
      }
      const double pi = 4.0 * std::atan(1.0);
      bool betaFromInput = false;
      for (size_t i = 3; i < 6; ++i) {
         if (std::abs(r.cell[4] - input[i]) <= testTolerance ||
            std::abs(r.cell[4] - (pi - input[i])) <= testTolerance) {
            betaFromInput = true;
         }
      }
      if (!betaFromInput) {
         std::cout << ";      FAIL  beta is not an input angle or its supplement" << std::endl;
         ++failures;
      }
      std::cout << ";      " << ((failures == 0) ? "PASS" : "FAIL") << std::endl;
      return failures;
   }

   struct TransformCase {
      std::string label;
      std::string lattice;
      std::string cell;
      std::string expectedLattice;
   };

   inline int TestTransforms() {
      const std::vector<TransformCase> cases{
         { "beta unique, already a <= c", "P", "10 11 12 90 100 90", "P" },
         { "beta unique, a > c", "P", "12 11 10 90 100 90", "P" },
         { "alpha unique", "P", "10 11 12 100 90 90", "P" },
         { "gamma unique", "P", "10 11 12 90 90 100", "P" },
         { "alpha unique, needs a/c exchange", "P", "12 10 11 100 90 90", "P" },
         { "gamma unique, needs a/c exchange", "P", "11 12 10 90 90 100", "P" },
         { "gamma unique, acute angle", "P", "10 11 12 90 90 80", "P" },
         { "beta unique, acute angle", "P", "10 11 12 90 80 90", "P" },
         { "alpha unique, acute angle, needs a/c exchange", "P", "12 10 11 70 90 90", "P" },
         { "C centered, gamma unique", "C", "10 11 12 90 90 100", "B" },
         { "A centered, alpha unique", "A", "10 11 12 100 90 90", "B" },
         { "I centered, alpha unique", "I", "10 11 12 100 90 90", "I" },
      };
      const double tol = 1.0E-4;
      int failures = 0;
      for (size_t i = 0; i < cases.size(); ++i) {
         const LRL_Cell input(cases[i].cell);
         const BUniqueResult r = MakeBUnique(cases[i].lattice, input, tol);
         failures += CheckResult(cases[i].label, cases[i].lattice, input, r, tol);
         if (r.accepted && r.lattice != cases[i].expectedLattice) {
            std::cout << ";      FAIL  lattice " << r.lattice << ", expected " << cases[i].expectedLattice << std::endl;
            ++failures;
         }
      }
      return failures;
   }

   inline int TestRejections() {
      const std::vector<std::string> cells{
         "10 11 12 90 90 90",      // orthorhombic: three right angles
         "10 11 12 80 100 110",    // triclinic: no right angles
         "10 11 12 90 100 110",    // one right angle
         "10 11 12 90.001 100 90", // just outside the tolerance
      };
      const double tol = 1.0E-4;
      int failures = 0;
      for (size_t i = 0; i < cells.size(); ++i) {
         const LRL_Cell input(cells[i]);
         const BUniqueResult r = MakeBUnique("P", input, tol);
         const bool pass = !r.accepted;
         std::cout << ";   " << ((pass) ? "PASS  " : "FAIL  ") << "rejected: P " << cells[i] << std::endl;
         if (!pass) ++failures;
      }
      return failures;
   }

   struct TestEntry {
      std::string title;
      std::function<int()> run;
   };

   inline std::vector<TestEntry> MakeTestTable() {
      return {
         { "transformations: beta unique and obtuse, a <= c, det +1, output = matrix * input", TestTransforms },
         { "cells without exactly two right angles are rejected", TestRejections },
      };
   }

   inline void ListTests(const std::vector<TestEntry>& tests) {
      std::cout << "; Available tests" << std::endl;
      for (size_t i = 0; i < tests.size(); ++i) {
         std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
      }
   }

   inline int RunBUniqueTests(const BUniqueControls& controls) {
      ShowProgramHeader("BUnique -- TEST");
      const std::vector<TestEntry> tests = MakeTestTable();
      const int nTests = static_cast<int>(tests.size());
      std::cout << "; BUnique self-tests" << std::endl;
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

} // namespace BUniqueTests

#endif // BUNIQUE_TESTS_H
