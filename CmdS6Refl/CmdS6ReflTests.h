#ifndef CMDS6REFL_TESTS_H
#define CMDS6REFL_TESTS_H

// CmdS6ReflTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdS6ReflControls.h"
#include "InputHandler.h"
#include "G6.h"
#include "LatticeCell.h"
#include "LRL_Cell.h"
#include "S6.h"
#include "ProgramHeader.h"

namespace CmdS6ReflTests {

   inline void PrintTestSeparator() {
      std::cout << ";" << std::endl;
      std::cout << "; ====================================================================" << std::endl;
   }

   inline bool IsPermutationOf(const S6& a, const S6& b, const double tolerance) {
      std::vector<double> va(6);
      std::vector<double> vb(6);
      for (size_t i = 0; i < 6; ++i) {
         va[i] = a[i];
         vb[i] = b[i];
      }
      std::sort(va.begin(), va.end());
      std::sort(vb.begin(), vb.end());
      for (size_t i = 0; i < 6; ++i) {
         if (std::abs(va[i] - vb[i]) > tolerance) return false;
      }
      return true;
   }

   // how many distinct reflections, for vectors with different coincidences.
   // The 24 reflections permute the four vectors a, b, c, d = -(a+b+c); a
   // reflection leaves a vector unchanged only when the scalars it exchanges are
   // equal in pairs (swapping a and b exchanges s1 with s2 and s4 with s5).
   inline int TestCounts() {
      struct Case {
         std::string label;
         std::string s6;
         size_t expected;
      };
      const std::vector<Case> cases{
         { "general (all six different)",      "-10 -20 -30 -40 -50 -60", 24 },
         { "cubic P",                          "0 0 0 -100 -100 -100",      4 },
         { "all six equal",                    "-25 -25 -25 -25 -25 -25",   1 },
         { "s1 = s2 only (no reflection fixes it)", "-10 -10 -30 -40 -50 -60", 24 },
         { "s1 = s4 only (no reflection fixes it)", "-10 -20 -30 -10 -50 -60", 24 },
         { "s1 = s2 and s4 = s5 (swap of a and b)",  "-10 -10 -30 -40 -40 -60", 12 },
      };
      int failures = 0;
      for (size_t i = 0; i < cases.size(); ++i) {
         const std::vector<S6> refl = DistinctReflections(S6(cases[i].s6), 1.0E-6);
         const bool ok = refl.size() == cases[i].expected;
         std::cout << ";   " << ((ok) ? "PASS  " : "FAIL  ") << "S6 " << cases[i].s6 << "  (" << cases[i].label
            << ")  " << refl.size() << " distinct, expected " << cases[i].expected << std::endl;
         if (!ok) ++failures;
      }
      return failures;
   }

   // every reflection permutes the six scalars, and the input itself is first
   inline int TestPermutations() {
      const S6 s("-11 -23 -37 -41 -53 -67");
      const std::vector<S6> refl = DistinctReflections(s, 1.0E-6);
      int failures = 0;
      const bool firstIsInput = !refl.empty() && (refl[0] - s).norm() < 1.0E-10;
      std::cout << ";   " << ((firstIsInput) ? "PASS  " : "FAIL  ") << "the first vector is the input" << std::endl;
      if (!firstIsInput) ++failures;
      int notPermutations = 0;
      for (size_t i = 0; i < refl.size(); ++i) {
         if (!IsPermutationOf(refl[i], s, 1.0E-10)) ++notPermutations;
      }
      const bool ok = notPermutations == 0;
      std::cout << ";   " << ((ok) ? "PASS  " : "FAIL  ") << refl.size()
         << " vectors, " << notPermutations << " not a permutation of S6 " << s << std::endl;
      if (!ok) ++failures;
      return failures;
   }

   // a centered cell gives the same reflections as its primitive cell
   inline int TestCentered() {
      struct Case {
         std::string lattice;
         std::string centered;
         std::string primitive;
      };
      const std::vector<Case> cases{
         { "F", "10 10 10 90 90 90", "7.0710678 7.0710678 7.0710678 60 60 60" },
         { "I", "10 10 14 90 90 90", "10 10 9.9498744 59.83321 59.83321 90" },
      };
      int failures = 0;
      for (size_t i = 0; i < cases.size(); ++i) {
         const LatticeCell c(G6(LRL_Cell(cases[i].centered)), cases[i].lattice);
         const LatticeCell p(G6(LRL_Cell(cases[i].primitive)), "P");
         const std::vector<S6> rc = DistinctReflections(PrimitiveS6(c), 1.0E-4);
         const std::vector<S6> rp = DistinctReflections(PrimitiveS6(p), 1.0E-4);
         bool ok = rc.size() == rp.size();
         for (size_t k = 0; ok && k < rc.size(); ++k) {
            ok = (rc[k] - rp[k]).norm() < 1.0E-4;
         }
         std::cout << ";   " << ((ok) ? "PASS  " : "FAIL  ") << cases[i].lattice << " " << cases[i].centered
            << "  vs  P " << cases[i].primitive
            << "   " << rc.size() << " and " << rp.size() << " distinct" << std::endl;
         if (!ok) ++failures;
      }
      return failures;
   }

   // DELTA decides whether nearly equal reflections are merged
   inline int TestDelta() {
      const S6 s("-10 -10.0001 -30 -40 -40.0001 -60");
      struct Case {
         double delta;
         size_t expected;
      };
      const std::vector<Case> cases{ { 1.0E-6, 24 }, { 1.0E-2, 12 } };
      int failures = 0;
      for (size_t i = 0; i < cases.size(); ++i) {
         const std::vector<S6> refl = DistinctReflections(s, cases[i].delta);
         const bool ok = refl.size() == cases[i].expected;
         std::cout << ";   " << ((ok) ? "PASS  " : "FAIL  ") << "S6 " << s << "  DELTA " << cases[i].delta
            << "  " << refl.size() << " distinct, expected " << cases[i].expected << std::endl;
         if (!ok) ++failures;
      }
      return failures;
   }

   // the first command-line word is DELTA
   inline int TestCommandLine() {
      struct Case {
         std::vector<std::string> args;
         std::vector<std::string> expected;
      };
      const std::vector<Case> cases = {
         { {"0.01"},                    {"DELTA 0.01"} },
         { {"DELTA=0.5", "SHOW"},       {"DELTA 0.5", "SHOW"} },
         { {"0.01", "--host", "x.org"}, {"DELTA 0.01"} },
         { {},                          {} },
      };
      int failures = 0;
      for (const Case& c : cases) {
         const std::vector<std::string> got =
            InputHandler::CommandLineControlLines(c.args, CmdS6ReflControls::PositionalControlNames());
         const bool ok = (got == c.expected);
         if (!ok) ++failures;
         std::string shown;
         for (const std::string& a : c.args) shown += " " + a;
         std::string result;
         for (const std::string& g : got) result += "[" + g + "]";
         std::cout << ";   " << (ok ? "PASS  " : "FAIL  ") << "CmdS6Refl" << shown
            << "  ->  " << (result.empty() ? "(no lines)" : result) << std::endl;
      }
      return failures;
   }

   struct TestEntry {
      std::string title;
      std::function<int()> run;
   };

   inline std::vector<TestEntry> MakeTestTable() {
      return {
         { "number of distinct reflections", TestCounts },
         { "reflections permute the six scalars", TestPermutations },
         { "centered input is converted to primitive", TestCentered },
         { "DELTA merges nearly equal reflections", TestDelta },
         { "the first command-line word is DELTA", TestCommandLine },
      };
   }

   inline void ListTests(const std::vector<TestEntry>& tests) {
      std::cout << "; Available tests" << std::endl;
      for (size_t i = 0; i < tests.size(); ++i) {
         std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
      }
   }

   inline int RunCmdS6ReflTests(const CmdS6ReflControls& controls) {
      ShowProgramHeader("CmdS6Refl -- TEST");
      const std::vector<TestEntry> tests = MakeTestTable();
      const int nTests = static_cast<int>(tests.size());
      std::cout << "; CmdS6Refl self-tests" << std::endl;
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

} // namespace CmdS6ReflTests

#endif // CMDS6REFL_TESTS_H
