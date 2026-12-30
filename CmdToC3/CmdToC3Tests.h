#ifndef CMD_TO_C3_TESTS_H
#define CMD_TO_C3_TESTS_H

// CmdToC3Tests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <cmath>
#include <complex>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "C3.h"
#include "CmdToC3Controls.h"
#include "S6.h"
#include "ProgramHeader.h"

namespace CmdToC3Tests {

const double testTolerance = 1.0E-10;

inline void PrintTestSeparator() {
   std::cout << ";" << std::endl;
   std::cout << "; ==============================================================================" << std::endl;
}

// c1 = s1 + i s4, c2 = s2 + i s5, c3 = s3 + i s6
inline int TestPairing() {
   const int nCells = 200;
   int failures = 0;
   for (int n = 0; n < nCells; ++n) {
      const S6 s = S6::randDeloneReduced();
      const C3 c(s);
      bool ok = true;
      for (size_t k = 0; k < 3; ++k) {
         if (std::abs(c[k] - std::complex<double>(s[k], s[k + 3])) > testTolerance) ok = false;
      }
      if (!ok) ++failures;
   }
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nCells
      << " random cells: c(k) = s(k) + i s(k+3), failures " << failures << std::endl;
   return failures;
}

// converting to C3 and back gives the original S6
inline int TestRoundTrip() {
   const int nCells = 200;
   int failures = 0;
   for (int n = 0; n < nCells; ++n) {
      const S6 s = S6::randDeloneReduced();
      const C3 c(s);
      const S6 back(c);
      if ((back - s).norm() > testTolerance * s.norm()) ++failures;
   }
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nCells
      << " random cells: S6 -> C3 -> S6 returns the input, failures " << failures << std::endl;
   return failures;
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "each C3 component pairs a Selling scalar with its opposite", TestPairing },
      { "S6 -> C3 -> S6 round trip", TestRoundTrip },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdToC3Tests(const CmdToC3Controls& controls) {
   ShowProgramHeader("CmdToC3 -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdToC3 self-tests" << std::endl;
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

} // namespace CmdToC3Tests

#endif // CMD_TO_C3_TESTS_H
