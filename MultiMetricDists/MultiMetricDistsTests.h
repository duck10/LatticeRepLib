#ifndef MULTI_METRIC_DISTS_TESTS_H
#define MULTI_METRIC_DISTS_TESTS_H

// MultiMetricDistsTests.h -- the self-tests run by the TEST control, and their runner.
// The tests are listed in one table (MakeTestTable); the runner prints the
// separators and headings and totals the failures.

#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "InputHandler.h"
#include "MultiMetricDistsControls.h"
#include "ProgramHeader.h"

namespace MultiMetricDistsTests {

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
      std::cout << ";   " << (ok ? "PASS  " : "FAIL  ") << "MultiMetricDists" << Joined(c.args, " ", "")
         << "  ->  " << (got.empty() ? "(no lines)" : Joined(got, "[", "]")) << std::endl;
   }
   return failures;
}

inline int TestCommandLine(const MultiMetricDistsControls& controls) {
   return CheckCommandLines(controls.getPositionalControls(), {
      { {"Y"},                       {"MAXIMA Y"} },
      { {"yes", "--host", "x.org"},  {"MAXIMA yes"} },
      { {"MAXIMA"},                  {"MAXIMA"} },
      { {},                          {} },
   });
}

// MAXIMA is on for Y..., TRUE, 1, ON or no value, off otherwise
inline int TestMaximaValues(const MultiMetricDistsControls&) {
   struct Case {
      std::string value;
      bool expected;
   };
   const std::vector<Case> cases = {
      { "Y", true }, { "YES", true }, { "", true }, { "TRUE", true }, { "1", true }, { "ON", true },
      { "N", false }, { "NO", false }, { "0", false }, { "OFF", false }, { "XX", false } };
   int failures = 0;
   for (const Case& c : cases) {
      const bool got = IsMaximaOn(c.value);
      if (got != c.expected) ++failures;
      std::cout << ";   " << ((got == c.expected) ? "PASS  " : "FAIL  ") << "MAXIMA '" << c.value
         << "' -> " << (got ? "on" : "off") << std::endl;
   }
   return failures;
}

struct TestEntry {
   std::string title;
   std::function<int(const MultiMetricDistsControls&)> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "command-line words become MAXIMA", TestCommandLine },
      { "MAXIMA values: Y, TRUE, 1, ON or none give on; others off", TestMaximaValues },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunMultiMetricDistsTests(const MultiMetricDistsControls& controls) {
   ShowProgramHeader("MultiMetricDists -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; MultiMetricDists self-tests" << std::endl;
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

} // namespace MultiMetricDistsTests

#endif // MULTI_METRIC_DISTS_TESTS_H
