#ifndef PLOTC3_TESTS_H
#define PLOTC3_TESTS_H

// PlotC3Tests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.
//
// The tests check the numbers that go into the SVG (where each point is
// drawn and in what color), not the picture.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "C3Plot.h"
#include "ColorTables.h"
#include "PlotC3Controls.h"
#include "PlotC3Legend.h"
#include "ProgramHeader.h"
#include "S6.h"

namespace PlotC3Tests {

const int nRandomSets = 50;
const size_t nPointsPerSet = 20;
const double coordinateTolerance = 1.0E-3;   // SVG numbers are written to 6 significant digits

// the plot sizes and colors MAIN_PlotC3.cpp uses
inline C3Plot TestPlot() {
   return C3Plot("PlotC3 test", 1200, 500, 500, 500);
}

inline ColorRange TestColors() {
   return ColorRange(0xFFFF00, 0x1589FF);
}

inline void PrintTestSeparator() {
   std::cout << ";" << std::endl;
   std::cout << "; ==============================================================================" << std::endl;
}

inline int ReportResult(const int failures, const int nChecked, const std::string& what) {
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nChecked
      << " " << what << ", failures " << failures << std::endl;
   return failures;
}

// one circle read back from the SVG text
struct Circle {
   double cx = 0.0;
   double cy = 0.0;
   unsigned long r = 0;
   unsigned long g = 0;
   unsigned long b = 0;
};

// the number after the first occurrence of key (skipping quotes and blanks)
inline double NumberAfter(const std::string& s, const std::string& key) {
   const size_t pos = s.find(key);
   if (pos == std::string::npos) return 1.0E300;
   size_t start = pos + key.size();
   while (start < s.size() && (s[start] == '"' || s[start] == ' ' || s[start] == '=')) ++start;
   return std::stod(s.substr(start));
}

// all circles in an SVG fragment, in order
inline std::vector<Circle> ReadCircles(const std::string& svg) {
   std::vector<Circle> circles;
   size_t pos = svg.find("<circle");
   while (pos != std::string::npos) {
      const size_t end = svg.find("/>", pos);
      const std::string one = svg.substr(pos, end - pos);
      Circle c;
      c.cx = NumberAfter(one, "cx=");
      c.cy = NumberAfter(one, "cy=");
      const size_t rgb = one.find("rgb(");
      const std::string colors = one.substr(rgb + 4);
      c.r = static_cast<unsigned long>(std::stoul(colors));
      const size_t comma1 = colors.find(',');
      c.g = static_cast<unsigned long>(std::stoul(colors.substr(comma1 + 1)));
      const size_t comma2 = colors.find(',', comma1 + 1);
      c.b = static_cast<unsigned long>(std::stoul(colors.substr(comma2 + 1)));
      circles.push_back(c);
      pos = svg.find("<circle", end);
   }
   return circles;
}

inline std::vector<S6> RandomReducedSet(const size_t n) {
   std::vector<S6> v;
   for (size_t i = 0; i < n; ++i) v.push_back(S6::randDeloneReduced());
   return v;
}

inline bool SameColor(const Circle& c, const double frac, const ColorRange& colors) {
   unsigned long r = 0;
   unsigned long g = 0;
   unsigned long b = 0;
   colors.GetRGBFromRangeFraction(frac, r, g, b);
   return c.r == r && c.g == g && c.b == b;
}

// Plot k (k = 1, 2, 3) draws point i at (s_k, s_(k+3)) times the scale
// 0.9 * 500 / (largest -s of all points), so the largest -s reaches 450
inline int TestPointPositions() {
   int failures = 0;
   int nChecked = 0;
   const ColorRange colors = TestColors();
   for (int set = 0; set < nRandomSets; ++set) {
      const std::vector<S6> v = RandomReducedSet(nPointsPerSet);
      double largest = 0.0;
      for (const S6& s : v) {
         for (size_t k = 0; k < 6; ++k) largest = std::max(largest, -s[k]);
      }
      const double scale = 0.9 * 500.0 / largest;
      for (size_t plot = 1; plot <= 3; ++plot) {
         C3Plot thePlot = TestPlot();
         const std::vector<Circle> circles = ReadCircles(thePlot.DrawCells(plot, v, colors));
         bool ok = (circles.size() == v.size());
         for (size_t i = 0; ok && i < v.size(); ++i) {
            if (std::abs(circles[i].cx - v[i][plot - 1] * scale) > coordinateTolerance) ok = false;
            if (std::abs(circles[i].cy - v[i][plot + 2] * scale) > coordinateTolerance) ok = false;
         }
         if (!ok) ++failures;
         ++nChecked;
      }
   }
   return ReportResult(failures, nChecked, "plots of random S6 sets: every point drawn at (s_k, s_(k+3)) times the scale");
}

// The points run through the colors in input order: the first point the
// first color, the last point the last color, and a single point the
// first color
inline int TestPointColors() {
   int failures = 0;
   int nChecked = 0;
   const ColorRange colors = TestColors();
   for (int set = 0; set < nRandomSets; ++set) {
      const std::vector<S6> v = RandomReducedSet(nPointsPerSet);
      C3Plot thePlot = TestPlot();
      const std::vector<Circle> circles = ReadCircles(thePlot.DrawCells(1, v, colors));
      bool ok = (circles.size() == v.size());
      for (size_t i = 0; ok && i < v.size(); ++i) {
         if (!SameColor(circles[i], static_cast<double>(i) / static_cast<double>(v.size() - 1), colors)) ok = false;
      }
      if (!ok) ++failures;
      ++nChecked;
   }
   const std::vector<S6> one = RandomReducedSet(1);
   C3Plot thePlot = TestPlot();
   const std::vector<Circle> single = ReadCircles(thePlot.DrawCells(1, one, colors));
   if (single.size() != 1 || !SameColor(single[0], 0.0, colors)) ++failures;
   ++nChecked;
   return ReportResult(failures, nChecked, "point sets (and one single point): colors run from the first to the last in input order");
}

// The color guide has nColorGuideCircles circles, from the first color to
// the last, evenly spaced in color
inline int TestColorGuide() {
   const ColorRange colors = TestColors();
   const std::vector<Circle> guide = ReadCircles(PlotC3Legend::PrepareColorGuide(colors, 850, 550));
   int failures = 0;
   if (guide.size() != PlotC3Legend::nColorGuideCircles) ++failures;
   for (size_t i = 0; failures == 0 && i < guide.size(); ++i) {
      const double frac = static_cast<double>(i) / static_cast<double>(guide.size() - 1);
      if (!SameColor(guide[i], frac, colors)) ++failures;
   }
   return ReportResult(failures, 1, "color guide: 9 circles from the first color to the last");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "point positions in the three plots", TestPointPositions },
      { "point colors follow the input order", TestPointColors },
      { "the color guide", TestColorGuide },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunPlotC3Tests(const CmdPlotC3Controls& controls) {
   ShowProgramHeader("PlotC3 -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; PlotC3 self-tests" << std::endl;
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

} // namespace PlotC3Tests

#endif // PLOTC3_TESTS_H
