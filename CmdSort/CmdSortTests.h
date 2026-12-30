#ifndef CMD_SORT_TESTS_H
#define CMD_SORT_TESTS_H

// CmdSortTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "C3.h"
#include "CmdSortControls.h"
#include "InputHandler.h"
#include "MatS6.h"
#include "S6.h"
#include "ProgramHeader.h"

namespace CmdSortTests {

const double testTolerance = 1.0E-10;

inline void PrintTestSeparator() {
   std::cout << ";" << std::endl;
   std::cout << "; ==============================================================================" << std::endl;
}

// is b one of the 24 reflections of a?
inline bool IsReflectionOf(const S6& a, const S6& b) {
   static const std::vector<MatS6> refl = MatS6::GetReflections();
   for (const MatS6& m : refl) {
      if ((m * a - b).norm() <= testTolerance * (1.0 + a.norm())) return true;
   }
   return false;
}

inline std::vector<S6> RandomSequence(const int n) {
   std::vector<S6> v;
   for (int i = 0; i < n; ++i) v.push_back(S6::randDeloneReduced());
   return v;
}

// SORT SEQ: first cell unchanged; every output is a reflection of its input;
// no other reflection is nearer to the previous output
inline int TestSequential() {
   static const std::vector<MatS6> refl = MatS6::GetReflections();
   const int nCells = 100;
   const std::vector<S6> in = RandomSequence(nCells);
   const std::vector<S6> out = FindNearestReflection(in);
   int failures = 0;
   if (out.size() != in.size() || (out[0] - in[0]).norm() > testTolerance) ++failures;
   for (size_t i = 1; i < out.size() && i < in.size(); ++i) {
      bool ok = IsReflectionOf(in[i], out[i]);
      const double d = (out[i] - out[i - 1]).norm();
      for (const MatS6& m : refl) {
         if ((m * in[i] - out[i - 1]).norm() < d - testTolerance) ok = false;
      }
      if (!ok) ++failures;
   }
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nCells
      << " random cells: each output is the input's reflection nearest the previous output, failures "
      << failures << std::endl;
   return failures;
}

// SORT C3: output is a reflection of the input, and is already in the
// fundamental unit (converting again changes nothing)
inline int TestC3FundamentalUnit() {
   const int nCells = 200;
   int failures = 0;
   for (int n = 0; n < nCells; ++n) {
      const S6 s = S6::randDeloneReduced();
      const S6 out(C3::ConvertToFundamentalUnit(s));
      const S6 again(C3::ConvertToFundamentalUnit(out));
      if (!IsReflectionOf(s, out) || (again - out).norm() > testTolerance * (1.0 + s.norm())) ++failures;
   }
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nCells
      << " random cells: C3 output is a reflection of the input and is unchanged by a second conversion, failures "
      << failures << std::endl;
   return failures;
}

// command-line arguments -> control lines (InputHandler::CommandLineControlLines)
inline int TestCommandLineLines() {
   struct Case {
      std::vector<std::string> args;
      std::vector<std::string> expected;
      std::vector<std::string> positional;  // the program's positional controls
   };
   const std::vector<Case> cases = {
      { {"SORT=SEQ"},                       {"SORT SEQ"} },
      { {"sort", "=", "c3"},                {"sort c3"} },
      { {"sort", "seq"},                    {"sort seq"} },
      { {"SORT", "C3", "SHOW"},             {"SORT C3", "SHOW"} },
      { {"SORT = SEQ TEST 1 2"},            {"SORT SEQ", "TEST 1 2"} },
      { {"--host", "x.org", "SORT=SEQ"},    {"SORT SEQ"} },
      { {"SORT=RI", "--usetimestamp", "true"}, {"SORT RI"} },
      { {"junk", "SORT", "RI"},             {"SORT RI"} },
      { {},                                 {} },
      // positional controls: leading words fill them in order, the last
      // taking all the rest (BaseControlVariables::setPositionalControls)
      { {"seq"},                            {"SORT seq"},             {"SORT"} },
      { {"c3", "SHOW"},                     {"SORT c3", "SHOW"},      {"SORT"} },
      { {"seq", "1", "2"},                  {"SORT seq", "TEST 1 2"}, {"SORT", "TEST"} },
      { {"seq"},                            {"SORT seq"},             {"SORT", "TEST"} },
      { {"SORT", "c3"},                     {"SORT c3"},              {"SORT", "TEST"} },
      { {"seq", "--host", "x.org", "SHOW"}, {"SORT seq", "SHOW"},     {"SORT"} },
   };
   int failures = 0;
   for (const Case& c : cases) {
      const std::vector<std::string> got = InputHandler::CommandLineControlLines(c.args, c.positional);
      const bool ok = (got == c.expected);
      if (!ok) ++failures;
      std::string shown;
      for (const std::string& a : c.args) shown += (shown.empty() ? "" : " | ") + a;
      std::string result;
      for (const std::string& g : got) result += "[" + g + "]";
      std::string pos;
      for (const std::string& a : c.positional) pos += (pos.empty() ? "" : " ") + a;
      std::cout << ";   " << (ok ? "PASS  " : "FAIL  ") << "args {" << shown << "}"
         << (pos.empty() ? "" : "  positional {" + pos + "}") << "  ->  "
         << (result.empty() ? "(no lines)" : result) << std::endl;
   }
   return failures;
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "SORT SEQ chooses the reflection nearest the previous cell", TestSequential },
      { "SORT C3 gives the C3 fundamental unit", TestC3FundamentalUnit },
      { "command-line arguments become control lines", TestCommandLineLines },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdSortTests(const CmdSortControls& controls) {
   ShowProgramHeader("CmdSort -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdSort self-tests" << std::endl;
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

} // namespace CmdSortTests

#endif // CMD_SORT_TESTS_H
