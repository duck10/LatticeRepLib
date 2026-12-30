#ifndef CMD_P3_ASYM_TESTS_H
#define CMD_P3_ASYM_TESTS_H

// CmdP3AsymTests.h -- the self-tests run by the TEST control, and their runner.
// The tests are listed in one table (MakeTestTable); the runner prints the
// separators and headings and totals the failures.

#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include <cmath>

#include "CmdP3AsymControls.h"
#include "G6.h"
#include "InputHandler.h"
#include "LRL_Cell.h"
#include "S6.h"
#include "ProgramHeader.h"

namespace CmdP3AsymTests {

inline void PrintTestSeparator() {
   std::cout << ";" << std::endl;
   std::cout << "; ==============================================================================" << std::endl;
}

inline std::string Joined(const std::vector<std::string>& v, const std::string& open, const std::string& close) {
   std::string out;
   for (const std::string& s : v) out += open + s + close;
   return out;
}

struct CommandLineCase {
   std::vector<std::string> args;
   std::vector<std::string> expected;
};

// the command-line words become the expected control lines
inline int CheckCommandLines(const std::vector<std::string>& positional, const std::vector<CommandLineCase>& cases) {
   int failures = 0;
   for (const CommandLineCase& c : cases) {
      const std::vector<std::string> got = InputHandler::CommandLineControlLines(c.args, positional);
      const bool ok = (got == c.expected);
      if (!ok) ++failures;
      std::cout << ";   " << (ok ? "PASS  " : "FAIL  ") << "CmdP3Asym" << Joined(c.args, " ", "")
         << "  ->  " << (got.empty() ? "(no lines)" : Joined(got, "[", "]")) << std::endl;
   }
   return failures;
}

inline int TestCommandLine(const CmdP3AsymControls& controls) {
   return CheckCommandLines(controls.getPositionalControls(), {
      { {"5", "0.1", "2"},           {"STRIDE 5", "EPSILON 0.1", "TARGET 2"} },
      { {"5"},                       {"STRIDE 5"} },
      { {"EPSILON=0"},               {"EPSILON 0"} },
      { {},                          {} },
   });
}

inline bool SameCell(const LRL_Cell& x, const LRL_Cell& y) {
   const G6 gx(x);
   const G6 gy(y);
   return (gx - gy).norm() <= 1.0E-9 * (1.0 + gx.norm());
}

// EPSILON 0 gives back the input cell; a nonzero EPSILON changes only the
// target vector's length and the angles that involve it
inline int TestAsymmetry(const CmdP3AsymControls&) {
   int failures = 0;
   int n = 0;
   for (int trial = 0; trial < 200; ++trial) {
      const LRL_Cell cell = LRL_Cell(G6(S6::randDeloneReduced()));
      if (!cell.IsValid()) continue;
      for (size_t target = 0; target < 3; ++target) {
         ++n;
         if (!SameCell(applyAsymmetry(cell, 0.0, target), cell)) ++failures;
         const G6 before(cell);
         const G6 after(applyAsymmetry(cell, 0.05, target));
         // G6 entries not involving the target vector are unchanged
         // (g1 g2 g3 = a.a b.b c.c; g4 g5 g6 = 2 b.c, 2 a.c, 2 a.b)
         const std::vector<std::vector<size_t> > untouched = { {1, 2, 3}, {0, 2, 4}, {0, 1, 5} };
         for (const size_t k : untouched[target]) {
            if (std::fabs(after[k] - before[k]) > 1.0E-9 * (1.0 + std::fabs(before[k]))) {
               ++failures;
               break;
            }
         }
      }
   }
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << n
      << " cell/target pairs: EPSILON 0 returns the cell; otherwise only terms with the target vector change, failures "
      << failures << std::endl;
   return failures;
}

struct TestEntry {
   std::string title;
   std::function<int(const CmdP3AsymControls&)> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "command-line words become STRIDE, EPSILON, TARGET", TestCommandLine },
      { "EPSILON 0 returns the input cell; only the target vector changes", TestAsymmetry },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdP3AsymTests(const CmdP3AsymControls& controls) {
   ShowProgramHeader("CmdP3Asym -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdP3Asym self-tests" << std::endl;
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
      failures += tests[n - 1].run(controls);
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

} // namespace CmdP3AsymTests

#endif // CMD_P3_ASYM_TESTS_H
