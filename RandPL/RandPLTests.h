#ifndef RANDPL_TESTS_H
#define RANDPL_TESTS_H

// RandPLTests.h -- the self-tests run by the TEST control, and their runner.
// The tests are listed in one table (MakeTestTable); the runner prints the
// separators and headings and totals the failures.

#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "InputHandler.h"
#include "LRL_Cell.h"
#include "Polar.h"
#include "RandPLControls.h"
#include "Vector_2.h"
#include "ProgramHeader.h"

namespace RandPLTests {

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
      std::cout << ";   " << (ok ? "PASS  " : "FAIL  ") << "RandPL" << Joined(c.args, " ", "")
         << "  ->  " << (got.empty() ? "(no lines)" : Joined(got, "[", "]")) << std::endl;
   }
   return failures;
}

inline int TestCommandLine(const RandPLControls& controls) {
   return CheckCommandLines(controls.getPositionalControls(), {
      { {"20"},                {"COUNT 20"} },
      { {"COUNT=5"},           {"COUNT 5"} },
      { {"20", "SHOW"},        {"COUNT 20", "SHOW"} },
      { {},                    {} },
   });
}

// the cells RandPL writes (those that pass CheckValid) are valid cells
inline int TestCellsValid(const RandPLControls&) {
   int failures = 0;
   int written = 0;
   Polar test;
   for (int i = 0; i < 2000; ++i) {
      test = test.rand();
      const Polar_2 v1 = Polar::ConvertUnitSphereProjectionToLengthAndAngle(test[0]);
      const Polar_2 v2 = Polar::ConvertUnitSphereProjectionToLengthAndAngle(test[1]);
      const Polar_2 v3 = Polar::ConvertUnitSphereProjectionToLengthAndAngle(test[2]);
      if (LRL_Cell::CheckValid(v1[0], v2[0], v3[0], v1[1], v2[1], v3[1])) {
         ++written;
         if (!LRL_Cell(Polar::ConvertPolarToCell(test)).IsValid()) ++failures;
      }
   }
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << written
      << " cells written (of 2000 tried) are all valid, failures " << failures << std::endl;
   return failures;
}

struct TestEntry {
   std::string title;
   std::function<int(const RandPLControls&)> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "command-line words become COUNT", TestCommandLine },
      { "the cells written are valid", TestCellsValid },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunRandPLTests(const RandPLControls& controls) {
   ShowProgramHeader("RandPL -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; RandPL self-tests" << std::endl;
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

} // namespace RandPLTests

#endif // RANDPL_TESTS_H
