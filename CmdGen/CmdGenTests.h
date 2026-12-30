#ifndef CMDGEN_TESTS_H
#define CMDGEN_TESTS_H

// CmdGenTests.h -- the self-tests run by the TEST control, and their runner.
// The tests are listed in one table (MakeTestTable); the runner prints the
// separators and headings and totals the failures.

#include <cstddef>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "CmdGenControls.h"
#include "GenerateLatticeTypeExamples.h"
#include "InputHandler.h"
#include "ProgramHeader.h"

namespace CmdGenTests {

inline void PrintTestSeparator() {
   std::cout << ";" << std::endl;
   std::cout << "; ==============================================================================" << std::endl;
}

inline std::string Joined(const std::vector<std::string>& v, const std::string& open, const std::string& close) {
   std::string out;
   for (const std::string& s : v) out += open + s + close;
   return out;
}

// the command lines the web page and CmdGen.doc use give the expected controls
inline int TestCommandLine(const CmdGenControls& controls) {
   struct Case {
      std::vector<std::string> args;
      std::vector<std::string> expected;
   };
   const std::vector<Case> cases = {
      { {"1", "44", "C1", "T2", "C3", "H4", "C5"}, {"COUNT 1", "TYPE 44 C1 T2 C3 H4 C5"} },  // web page example
      { {"3", "cI"},                               {"COUNT 3", "TYPE cI"} },
      { {"2", "O3", "--x"},                        {"COUNT 2", "TYPE O3"} },
      { {"1"},                                     {"COUNT 1"} },
      { {"COUNT=2", "TYPE", "O3", "cI"},           {"COUNT 2", "TYPE O3 cI"} },
      { {"2", "TYPE", "O3"},                       {"COUNT 2", "TYPE O3"} },
      { {"--host", "x.org", "1", "all"},           {"COUNT 1", "TYPE all"} },
      { {},                                        {} },
   };
   int failures = 0;
   for (const Case& c : cases) {
      const std::vector<std::string> got =
         InputHandler::CommandLineControlLines(c.args, controls.getPositionalControls());
      const bool ok = (got == c.expected);
      if (!ok) ++failures;
      std::cout << ";   " << (ok ? "PASS  " : "FAIL  ") << "CmdGen" << Joined(c.args, " ", "")
         << "  ->  " << (got.empty() ? "(no lines)" : Joined(got, "[", "]")) << std::endl;
   }
   return failures;
}

// every type name listed in HELP selects at least one lattice type
inline int TestTypeNames(const CmdGenControls&) {
   std::vector<std::string> names = {
      "aP", "cF", "cI", "cP", "hP", "hR", "mC", "mP", "mS", "oC", "oF", "oI", "oP", "oS", "tI", "tP",
      "A1", "A2", "A3", "C1", "C3", "C5", "H4", "M1A", "M1B", "M2A", "M2B", "M3", "M4",
      "O1A", "O1B", "O2", "O3", "O4", "O5", "R1", "R3", "T1", "T2", "T5",
      "a", "c", "h", "m", "o", "t" };
   for (int i = 1; i <= 44; ++i) names.push_back(std::to_string(i));
   int failures = 0;
   std::string missing;
   for (const std::string& name : names) {
      const size_t n = GenerateNiggliBase().Select(name).size() + GenerateDeloneBase().Select(name).size();
      if (n == 0) {
         ++failures;
         missing += " " + name;
      }
   }
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << names.size()
      << " type names, each selects at least one lattice type, failures " << failures
      << (missing.empty() ? "" : " (" + missing + " )") << std::endl;
   return failures;
}

struct TestEntry {
   std::string title;
   std::function<int(const CmdGenControls&)> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "command-line words become COUNT and TYPE (positional and keyword forms)", TestCommandLine },
      { "the type names in HELP all select lattice types", TestTypeNames },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdGenTests(const CmdGenControls& controls) {
   ShowProgramHeader("CmdGen -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdGen self-tests" << std::endl;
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

} // namespace CmdGenTests

#endif // CMDGEN_TESTS_H
