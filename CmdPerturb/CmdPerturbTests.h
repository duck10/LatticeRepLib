#ifndef CMD_PERTURB_TESTS_H
#define CMD_PERTURB_TESTS_H

// CmdPerturbTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdPerturbControls.h"
#include "G6.h"
#include "InputHandler.h"
#include "LatticeCell.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "VecN.h"
#include "rhrand.h"
#include "S6.h"
#include "ProgramHeader.h"

namespace CmdPerturbTests {

inline void PrintTestSeparator() {
   std::cout << ";" << std::endl;
   std::cout << "; ==============================================================================" << std::endl;
}

inline double AngleBetween(const S6& s1, const S6& s2) {
   const double c = dot(VecN(s1.GetVector()), VecN(s2.GetVector())) / (s1.norm() * s2.norm());
   return std::acos(std::max(-1.0, std::min(1.0, c)));
}

// every copy is a valid cell, has the input's S6 norm, and lies at an
// angle of atan(delta/1000) from the input
inline int TestPerturbationSize() {
   const double deltas[3] = { 1.0, 4.0, 20.0 };
   const int nCells = 100;
   int failures = 0;
   for (int k = 0; k < 3; ++k) {
      const double delta = deltas[k];
      const double expectedAngle = std::atan(delta / 1000.0);
      int bad = 0;
      int unperturbable = 0;
      for (int n = 0; n < nCells; ++n) {
         const S6 base = S6::randDeloneReduced();
         S6 p;
         if (!PerturbOneVector(base, delta, p)) {
            ++unperturbable;
            continue;
         }
         const bool ok = LRL_Cell(p).IsValid()
            && std::abs(p.norm() - base.norm()) <= 1.0E-8 * base.norm()
            && std::abs(AngleBetween(p, base) - expectedAngle) <= 1.0E-8;
         if (!ok) ++bad;
      }
      std::cout << ";   " << ((bad == 0) ? "PASS  " : "FAIL  ") << "delta " << delta
         << ": " << nCells << " random cells, wrong size " << bad
         << ", no valid perturbation " << unperturbable << std::endl;
      failures += bad;
   }
   return failures;
}

struct FormCase {
   std::string line;
   std::string lattice;
   std::string expectedStart;
};

// the output line keeps the form of the input: lattice letter, S6 or G6
inline int TestOutputForm() {
   const std::vector<FormCase> cases{
      { "P 10 11 12 90 100 90", "P", "P " },
      { "A 10 11 12 90 100 90", "A", "A " },
      { "B 10 11 12 90 100 90", "B", "B " },
      { "C 10 11 12 90 100 90", "C", "C " },
      { "I 10 11 12 90 100 90", "I", "I " },
      { "S6 -10 -20 -30 -40 -50 -60", "P", "S6 " },
      { "G6 100 121 144 0 -41.676 0", "P", "G6 " },
   };
   int failures = 0;
   for (size_t i = 0; i < cases.size(); ++i) {
      const S6 s6 = S6::randDeloneReduced();
      const LatticeCell input(G6(s6), cases[i].lattice, cases[i].line);
      const std::string out = FormatPerturbedLine(InputKind(input), input.getLatticeType(), s6, "");
      const bool ok = out.compare(0, cases[i].expectedStart.size(), cases[i].expectedStart) == 0;
      std::cout << ";   " << ((ok) ? "PASS  " : "FAIL  ") << "input  " << cases[i].line
         << "   output starts \"" << out.substr(0, 3) << "\"" << std::endl;
      if (!ok) ++failures;
   }
   return failures;
}

inline std::vector<S6> FivePerturbations(const S6& base) {
   std::vector<S6> out;
   for (int i = 0; i < 5; ++i) {
      S6 p;
      PerturbOneVector(base, 4.0, p);
      out.push_back(p);
   }
   return out;
}

inline bool SameVectors(const std::vector<S6>& v1, const std::vector<S6>& v2) {
   for (size_t i = 0; i < v1.size(); ++i) {
      if ((v1[i] - v2[i]).norm() > 1.0E-12) return false;
   }
   return true;
}

// the same seed gives the same perturbations; a different seed does not
inline int TestSeed() {
   const S6 base = S6(-10, -20, -30, -40, -50, -60);
   SharedRHrand().srandom(19195);
   const std::vector<S6> first = FivePerturbations(base);
   SharedRHrand().srandom(19195);
   const std::vector<S6> again = FivePerturbations(base);
   SharedRHrand().srandom(1234);
   const std::vector<S6> other = FivePerturbations(base);
   int failures = 0;
   const bool same = SameVectors(first, again);
   const bool different = !SameVectors(first, other);
   std::cout << ";   " << ((same) ? "PASS  " : "FAIL  ") << "seed 19195 twice gives the same 5 perturbations" << std::endl;
   std::cout << ";   " << ((different) ? "PASS  " : "FAIL  ") << "seed 1234 gives different perturbations" << std::endl;
   if (!same) ++failures;
   if (!different) ++failures;
   return failures;
}

// the command-line forms (positional COUNT and DELTA, as the web page sends
// them, and keywords) become the expected control lines
inline int TestCommandLine() {
   struct Case {
      std::vector<std::string> args;
      std::vector<std::string> expected;
   };
   const std::vector<Case> cases = {
      { {"20", "10"},                      {"COUNT 20", "DELTA 10"} },   // web page form
      { {"5"},                             {"COUNT 5"} },
      { {"2", "3", "--host", "x.org"},     {"COUNT 2", "DELTA 3"} },
      { {"COUNT=4", "DELTA", "0.5"},       {"COUNT 4", "DELTA 0.5"} },
      { {"3", "SEED", "7"},                {"COUNT 3", "SEED 7"} },
      { {},                                {} },
   };
   int failures = 0;
   for (const Case& c : cases) {
      const std::vector<std::string> got =
         InputHandler::CommandLineControlLines(c.args, CmdPerturbControls::PositionalControlNames());
      const bool ok = (got == c.expected);
      if (!ok) ++failures;
      std::string shown;
      for (const std::string& a : c.args) shown += " " + a;
      std::string result;
      for (const std::string& g : got) result += "[" + g + "]";
      std::cout << ";   " << (ok ? "PASS  " : "FAIL  ") << "CmdPerturb" << shown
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
      { "perturbations are valid, keep |S6|, and lie at atan(DELTA/1000) from the input", TestPerturbationSize },
      { "output keeps the form of the input (lattice letter, S6, G6)", TestOutputForm },
      { "SEED makes the perturbations reproducible", TestSeed },
      { "command-line words become COUNT and DELTA (positional and keyword forms)", TestCommandLine },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdPerturbTests(const CmdPerturbControls& controls) {
   ShowProgramHeader("CmdPerturb -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdPerturb self-tests" << std::endl;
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

} // namespace CmdPerturbTests

#endif // CMD_PERTURB_TESTS_H
