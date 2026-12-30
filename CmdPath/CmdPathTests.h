#ifndef CMD_PATH_TESTS_H
#define CMD_PATH_TESTS_H

// CmdPathTests.h -- the self-tests run by the TEST control, and their runner.
// The tests are listed in one table (MakeTestTable); the runner prints the
// separators and headings and totals the failures.

#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdPathControls.h"
#include "InputHandler.h"
#include "S6.h"
#include "ProgramHeader.h"

namespace CmdPathTests {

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
      std::cout << ";   " << (ok ? "PASS  " : "FAIL  ") << "CmdPath" << Joined(c.args, " ", "")
         << "  ->  " << (got.empty() ? "(no lines)" : Joined(got, "[", "]")) << std::endl;
   }
   return failures;
}

inline int TestCommandLine(const CmdPathControls& controls) {
   return CheckCommandLines(controls.getPositionalControls(), {
      { {"20"},                      {"LENGTH 20"} },   // web page form
      { {"5", "--host", "x.org"},    {"LENGTH 5"} },
      { {"LENGTH=7"},                {"LENGTH 7"} },
      { {"points", "9", "SHOW"},     {"points 9", "SHOW"} },
      { {},                          {} },
   });
}

// a path of n points starts at the first cell and, with the step CmdPath
// uses, its last point is the second cell
inline int TestPathEnds(const CmdPathControls&) {
   int failures = 0;
   int n = 0;
   for (const int npts : { 2, 3, 5, 20, 101 }) {
      for (int trial = 0; trial < 50; ++trial) {
         const S6 s1 = S6::rand();
         const S6 s2 = S6::rand();
         const std::vector<S6> path = CreatePathBetweenTwoPoints(npts, (s2 - s1) / double(npts - 1), s1, s2);
         const double scale = 1.0 + s1.norm() + s2.norm();
         const bool ok = static_cast<int>(path.size()) == npts
            && (path.front() - s1).norm() <= 1.0E-12 * scale
            && (path.back() - s2).norm() <= 1.0E-10 * scale;
         if (!ok) ++failures;
         ++n;
      }
   }
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << n
      << " paths (2 to 101 points): n points, first = start cell, last = end cell, failures "
      << failures << std::endl;
   return failures;
}

struct TestEntry {
   std::string title;
   std::function<int(const CmdPathControls&)> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "command-line words become LENGTH (positional and keyword forms)", TestCommandLine },
      { "a path runs from the first cell to the second", TestPathEnds },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdPathTests(const CmdPathControls& controls) {
   ShowProgramHeader("CmdPath -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdPath self-tests" << std::endl;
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

} // namespace CmdPathTests

#endif // CMD_PATH_TESTS_H
