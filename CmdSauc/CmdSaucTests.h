#ifndef CMDSAUC_TESTS_H
#define CMDSAUC_TESTS_H

// CmdSaucTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.
//
// They check that each control value is read correctly and lands in the
// link to the SAUC web search. They do not run the search.

#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdSaucControls.h"
#include "CmdSaucSettings.h"
#include "LRL_Cell_Degrees.h"
#include "ProgramHeader.h"

namespace CmdSaucTests {

inline void PrintTestSeparator() {
   std::cout << ";" << std::endl;
   std::cout << "; ==============================================================================" << std::endl;
}

inline int ReportResult(const int failures, const int nChecked, const std::string& what) {
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nChecked
      << " " << what << ", failures " << failures << std::endl;
   return failures;
}

// METRIC values and the SAUC Algorithm number each should give (-1: rejected)
inline int TestMetric() {
   struct Case { std::string input; int expected; };
   const std::vector<Case> cases = {
      { "L1", 1 }, { "L2", 2 }, { "NCDIST", 3 }, { "ncdist", 3 }, { "NCDist", 3 }, { "G6", 3 },
      { "V7", 4 }, { "D7", 5 }, { "S6", 6 }, { "CS6DIST", 6 }, { "cs6dist", 6 },
      { "DC7UNSRT", 7 }, { "DC7U", 7 },
      { "1", 1 }, { "3", 3 }, { "6", 6 }, { "7", 7 },
      { "8", -1 }, { "0", -1 }, { "XYZZY", -1 }, { "", -1 } };
   int failures = 0;
   for (const Case& c : cases) {
      const int got = CmdSaucSettings::ParseMetric(c.input);
      if (got != c.expected) {
         ++failures;
         std::cout << ";   METRIC '" << c.input << "' gave " << got << ", expected " << c.expected << std::endl;
      }
   }
   return ReportResult(failures, static_cast<int>(cases.size()), "METRIC values: names, numbers and bad values");
}

// RADIUS values: Angstroms (0.1 to 50) or percent (0.1% to 100%)
inline int TestRadius() {
   struct Case { std::string input; bool ok; double radius; bool percent; };
   const std::vector<Case> cases = {
      { "20", true, 20.0, false }, { "0.1", true, 0.1, false }, { "50", true, 50.0, false },
      { "12.5 A", true, 12.5, false }, { "12.5 Angstroms", true, 12.5, false },
      { "2.5%", true, 2.5, true }, { "2.5 %", true, 2.5, true }, { "100%", true, 100.0, true },
      { "30 percent", true, 30.0, true },
      { "50.1", false, 0.0, false }, { "0.05", false, 0.0, false }, { "101%", false, 0.0, true },
      { "abc", false, 0.0, false }, { "", false, 0.0, false }, { "20 furlongs", false, 0.0, false } };
   int failures = 0;
   for (const Case& c : cases) {
      double radius = -1.0;
      bool percent = !c.percent;
      bool ok = !c.ok;
      CmdSaucSettings::ParseRadius(c.input, radius, percent, ok);
      bool right = (ok == c.ok);
      if (right && c.ok) right = (std::abs(radius - c.radius) < 1.0E-12 && percent == c.percent);
      if (!right) {
         ++failures;
         std::cout << ";   RADIUS '" << c.input << "' gave ok=" << ok << " radius " << radius
            << (percent ? " percent" : " Angstroms") << std::endl;
      }
   }
   return ReportResult(failures, static_cast<int>(cases.size()), "RADIUS values: Angstroms, percent and bad values");
}

// HITS, DOMAIN and the RANGE controls
inline int TestOtherControls() {
   int failures = 0;
   int nChecked = 0;
   struct IntCase { std::string input; int expected; };
   const std::vector<IntCase> hits = { { "20", 20 }, { "1", 1 }, { "999", 999 }, { "0", -1 }, { "1000", -1 }, { "many", -1 } };
   for (const IntCase& c : hits) {
      if (CmdSaucSettings::ParseHits(c.input) != c.expected) {
         ++failures;
         std::cout << ";   HITS '" << c.input << "' wrong" << std::endl;
      }
      ++nChecked;
   }
   const std::vector<IntCase> domains = { { "NEAREST", 1 }, { "sphere", 2 }, { "Range", 3 }, { "2", 2 }, { "QUUX", -1 } };
   for (const IntCase& c : domains) {
      if (CmdSaucSettings::ParseDomain(c.input) != c.expected) {
         ++failures;
         std::cout << ";   DOMAIN '" << c.input << "' wrong" << std::endl;
      }
      ++nChecked;
   }
   struct RangeCase { std::string input; double max; double expected; };
   const std::vector<RangeCase> ranges = {
      { "2", CmdSaucSettings::MAX_RANGE_LENGTH, 2.0 }, { "20", CmdSaucSettings::MAX_RANGE_LENGTH, 20.0 },
      { "21", CmdSaucSettings::MAX_RANGE_LENGTH, -1.0 }, { "5", CmdSaucSettings::MAX_RANGE_ANGLE, 5.0 },
      { "11", CmdSaucSettings::MAX_RANGE_ANGLE, -1.0 }, { "0.01", CmdSaucSettings::MAX_RANGE_ANGLE, -1.0 } };
   for (const RangeCase& c : ranges) {
      if (CmdSaucSettings::ParseRange(c.input, c.max) != c.expected) {
         ++failures;
         std::cout << ";   RANGE '" << c.input << "' wrong" << std::endl;
      }
      ++nChecked;
   }
   return ReportResult(failures, nChecked, "HITS, DOMAIN and RANGE values");
}

inline bool Contains(const std::string& text, const std::string& part) {
   return text.find(part) != std::string::npos;
}

// Every setting lands in the link, with the SAUC form field names
inline int TestLink() {
   CmdSaucSettings::SaucSettings s;
   s.algorithm = 3;
   s.similarity = 2;
   s.hits = 20;
   s.radius = 12.5;
   s.radiusIsPercent = false;
   s.rangeA = 2.0;
   s.rangeB = 3.0;
   s.rangeC = 4.0;
   s.rangeAlpha = 5.0;
   s.rangeBeta = 6.0;
   s.rangeGamma = 7.0;
   const LRL_Cell_Degrees cell(LRL_Cell(10.0, 12.0, 14.0, 80.0, 85.0, 95.0));
   const std::string link = CmdSaucSettings::SaucLink("i", cell, s);
   const std::vector<std::string> parts = {
      "https://sauc.lbl.gov/sauc_cgi.py?", "Centering=I&", "&Algorithm=3&",
      "&A=10&", "&B=12&", "&C=14&", "&Alpha=80&", "&Beta=85&", "&Gamma=95&",
      "&NumHits=20&", "&Similarity=2&", "&RangeSphere=12.5&", "&UsePercent=no&",
      "&RangeA=2&", "&RangeB=3&", "&RangeC=4&", "&RangeAlpha=5&", "&RangeBeta=6&", "&RangeGamma=7&" };
   int failures = 0;
   for (const std::string& p : parts) {
      if (!Contains(link, p)) {
         ++failures;
         std::cout << ";   link lacks " << p << std::endl;
      }
   }
   const CmdSaucSettings::SaucSettings defaults;
   const std::string defaultLink = CmdSaucSettings::SaucLink("P", cell, defaults);
   const std::vector<std::string> defaultParts = {
      "&Algorithm=7&", "&NumHits=50&", "&Similarity=1&", "&RangeSphere=2.5&", "&UsePercent=yes&", "&RangeA=1&" };
   for (const std::string& p : defaultParts) {
      if (!Contains(defaultLink, p)) {
         ++failures;
         std::cout << ";   default link lacks " << p << std::endl;
      }
   }
   const std::vector<std::pair<std::string, std::string>> letters = {
      { "P", "P" }, { "a", "A" }, { "B", "B" }, { "c", "C" }, { "F", "F" }, { "I", "I" }, { "R", "R" }, { "h", "H" },
      { "X", "P" }, { "", "P" } };
   for (const auto& pr : letters) {
      if (CmdSaucSettings::SaucCentering(pr.first) != pr.second) {
         ++failures;
         std::cout << ";   lattice '" << pr.first << "' sent as " << CmdSaucSettings::SaucCentering(pr.first) << std::endl;
      }
   }
   const int nChecked = static_cast<int>(parts.size() + defaultParts.size() + letters.size());
   return ReportResult(failures, nChecked, "link fields: every setting, the defaults, and the lattice letters");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "METRIC values", TestMetric },
      { "RADIUS values", TestRadius },
      { "HITS, DOMAIN and RANGE values", TestOtherControls },
      { "the link carries every setting", TestLink },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunCmdSaucTests(const CmdSaucControls& controls) {
   ShowProgramHeader("CmdSauc -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; CmdSauc self-tests" << std::endl;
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
      std::cout << "; TEST " << n << "  " << tests[static_cast<size_t>(n - 1)].title << std::endl;
      failures += tests[static_cast<size_t>(n - 1)].run();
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

} // namespace CmdSaucTests

#endif // CMDSAUC_TESTS_H
