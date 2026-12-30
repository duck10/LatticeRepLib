#ifndef CMD_SCALE_TESTS_H
#define CMD_SCALE_TESTS_H

// CmdScaleTests.h -- the self-tests run by the TEST control, and their runner.
// The tests are listed in one table (MakeTestTable); the runner prints the
// separators and headings and totals the failures.

#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdScaleControls.h"
#include "CmdScaleUtils.h"
#include "InputHandler.h"
#include "ProgramHeader.h"

namespace CmdScaleTests {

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
      std::cout << ";   " << (ok ? "PASS  " : "FAIL  ") << "CmdScale" << Joined(c.args, " ", "")
         << "  ->  " << (got.empty() ? "(no lines)" : Joined(got, "[", "]")) << std::endl;
   }
   return failures;
}

inline int TestCommandLine(const CmdScaleControls& controls) {
   return CheckCommandLines(controls.getPositionalControls(), {
      { {"S6"},                      {"TYPE S6"} },   // web page form
      { {"V", "--host", "x.org"},    {"TYPE V"} },
      { {"TYPE=volume"},             {"TYPE volume"} },
      { {"S6", "SHOW"},              {"TYPE S6", "SHOW"} },
      { {},                          {} },
   });
}

// the accepted types are exactly S6, V and VOLUME (any case); others give VOLUME
inline int TestTypeNames(const CmdScaleControls&) {
   struct Case {
      std::string in;
      std::string expected;
   };
   const std::vector<Case> cases = {
      { "S6", "S6" }, { "s6", "S6" }, { "V", "V" }, { "volume", "VOLUME" },
      { "S", "VOLUME" }, { "6", "VOLUME" }, { "OLU", "VOLUME" }, { "V7", "VOLUME" }, { "", "VOLUME" } };
   int failures = 0;
   for (const Case& c : cases) {
      const std::string got = CmdScaleUtils::verifyScaleType(c.in);
      const bool ok = (got == c.expected);
      if (!ok) ++failures;
      std::cout << ";   " << (ok ? "PASS  " : "FAIL  ") << "'" << c.in << "' -> " << got << std::endl;
   }
   return failures;
}

struct TestEntry {
   std::string title;
   std::function<int(const CmdScaleControls&)> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "command-line words become TYPE (positional and keyword forms)", TestCommandLine },
      { "TYPE accepts S6, V and VOLUME; anything else gives VOLUME", TestTypeNames },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdScaleTests(const CmdScaleControls& controls) {
   ShowProgramHeader("CmdScale -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdScale self-tests" << std::endl;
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

} // namespace CmdScaleTests

#endif // CMD_SCALE_TESTS_H
