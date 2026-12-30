#ifndef CMD_TO_S6L_TESTS_H
#define CMD_TO_S6L_TESTS_H

// CmdToS6LTests.h -- the self-tests run by the TEST control, and their runner.
// The tests are listed in one table (MakeTestTable); the runner prints the
// separators and headings and totals the failures.

#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdToS6LControls.h"
#include "InputHandler.h"
#include "ProgramHeader.h"

namespace CmdToS6LTests {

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
      std::cout << ";   " << (ok ? "PASS  " : "FAIL  ") << "CmdToS6L" << Joined(c.args, " ", "")
         << "  ->  " << (got.empty() ? "(no lines)" : Joined(got, "[", "]")) << std::endl;
   }
   return failures;
}

inline int TestCommandLine(const CmdToS6LControlVariables& controls) {
   return CheckCommandLines(controls.getPositionalControls(), {
      { {"S6L"},                     {"TYPE S6L"} },   // web page forms
      { {"RI"},                      {"TYPE RI"} },
      { {"RI", "--host", "x.org"},   {"TYPE RI"} },
      { {"FORMAT=RS"},               {"FORMAT RS"} },
      { {"ROOT"},                    {"ROOT"} },
      { {},                          {} },
   });
}

struct TestEntry {
   std::string title;
   std::function<int(const CmdToS6LControlVariables&)> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "command-line words become TYPE (positional and keyword forms)", TestCommandLine },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdToS6LTests(const CmdToS6LControlVariables& controls) {
   ShowProgramHeader("CmdToS6L -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdToS6L self-tests" << std::endl;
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

} // namespace CmdToS6LTests

#endif // CMD_TO_S6L_TESTS_H
