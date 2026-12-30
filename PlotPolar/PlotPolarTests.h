#ifndef PLOTPOLAR_TESTS_H
#define PLOTPOLAR_TESTS_H

// PlotPolarTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.
//
// The tests check the numbers that go into the SVG (where each point is
// drawn and in what color), not the picture. The 3D stereo plot is not
// tested.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "ColorGuide.h"
#include "ColorTables.h"
#include "IndividualPlot.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "PlotPolar.h"
#include "PlotPolarControls.h"
#include "PlotPolarPoints.h"
#include "PlottedPolar.h"
#include "Polar.h"
#include "ProgramHeader.h"
#include "S6.h"

namespace PlotPolarTests {

const int nRandomCells = 200;
const int nRandomSets = 50;
const size_t nPointsPerSet = 20;
const double coordinateTolerance = 1.0E-3;   // SVG numbers are written to 6 significant digits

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

// the number after the first occurrence of key (skipping quotes, blanks, =)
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

inline bool SameColor(const Circle& c, const double frac, const ColorRange& colors) {
   unsigned long r = 0;
   unsigned long g = 0;
   unsigned long b = 0;
   colors.GetRGBFromRangeFraction(frac, r, g, b);
   return c.r == r && c.g == g && c.b == b;
}

inline LRL_Cell RandomCell() {
   return LRL_Cell(S6::randDeloneReduced());
}

// the data points of one plot, as written by IndividualPlot (sizes and
// colors as in MAIN_PlotPolar.cpp; no zoom inset)
inline std::vector<Circle> PlotPoints(const size_t coordinate, const std::vector<Polar>& vData,
   const PlotPolarControls& controls, const ColorRange& colors) {
   PlotPolar thePlot("PlotPolar test", 1250, 750, 500, 500);
   thePlot.CellScale(vData);
   const double scale = thePlot.CellScaleFactor();
   IndividualPlot plot(coordinate, 500, 500, 500, controls, scale);
   plot.setPlottedData(PlotPolarPoints::ConvertToPlottedPolar(vData, scale), colors);
   const std::string svg = plot.writeSVG();
   const size_t start = svg.find("data points -->");
   const size_t end = svg.find("zoom inset and zoom box -->", start);
   return ReadCircles(svg.substr(start, end - start));
}

// Polar coordinate k of a cell is (a_k cos alpha_k, a_k sin alpha_k), and
// the cell comes back from its polar coordinates
inline int TestPolarCoordinates() {
   int failures = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LRL_Cell cell = RandomCell();
      const Polar p(cell);
      bool ok = true;
      for (size_t k = 0; k < 3; ++k) {
         const double x = cell[k] * std::cos(cell[k + 3]);
         const double y = cell[k] * std::sin(cell[k + 3]);
         if (std::abs(p[k][0] - x) > 1.0E-7 || std::abs(p[k][1] - y) > 1.0E-7) ok = false;
      }
      const LRL_Cell_Degrees back = Polar::ConvertPolarToCell(p);
      const LRL_Cell_Degrees original(cell);
      for (size_t k = 0; k < 6; ++k) {
         if (std::abs(back[k] - original[k]) > 1.0E-6 * std::max(1.0, std::abs(original[k]))) ok = false;
      }
      if (!ok) ++failures;
   }
   return ReportResult(failures, nRandomCells,
      "random cells: polar k = (a_k cos alpha_k, a_k sin alpha_k), and the cell comes back");
}

// Plot k draws point i at polar coordinate k times the scale
// 0.9 * 500 / (largest |coordinate| of all points), in input order
inline int TestPointPositions(const PlotPolarControls& controls) {
   const ColorRange colors(0xFFFF00, 0x1589FF);
   int failures = 0;
   int nChecked = 0;
   for (int set = 0; set < nRandomSets; ++set) {
      std::vector<Polar> vData;
      for (size_t i = 0; i < nPointsPerSet; ++i) vData.push_back(Polar(RandomCell()));
      double largest = 0.0;
      for (const Polar& p : vData) {
         for (size_t k = 0; k < 3; ++k) largest = std::max(largest, std::max(std::abs(p[k][0]), std::abs(p[k][1])));
      }
      const double scale = 0.9 * 500.0 / largest;
      for (size_t coordinate = 1; coordinate <= 3; ++coordinate) {
         const std::vector<Circle> circles = PlotPoints(coordinate, vData, controls, colors);
         bool ok = (circles.size() == vData.size());
         for (size_t i = 0; ok && i < vData.size(); ++i) {
            if (std::abs(circles[i].cx - vData[i][coordinate - 1][0] * scale) > coordinateTolerance) ok = false;
            if (std::abs(circles[i].cy - vData[i][coordinate - 1][1] * scale) > coordinateTolerance) ok = false;
         }
         if (!ok) ++failures;
         ++nChecked;
      }
   }
   return ReportResult(failures, nChecked, "plots of random cells: every point drawn at its polar coordinate times the scale");
}

// The points run through the colors in input order: the first point the
// first color, the last point the last color (a single point gets the last)
inline int TestPointColors(const PlotPolarControls& controls) {
   const ColorRange colors(0xFFFF00, 0x1589FF);
   int failures = 0;
   int nChecked = 0;
   for (int set = 0; set < nRandomSets; ++set) {
      std::vector<Polar> vData;
      for (size_t i = 0; i < nPointsPerSet; ++i) vData.push_back(Polar(RandomCell()));
      const std::vector<Circle> circles = PlotPoints(1, vData, controls, colors);
      bool ok = (circles.size() == vData.size());
      for (size_t i = 0; ok && i < vData.size(); ++i) {
         if (!SameColor(circles[i], static_cast<double>(i) / static_cast<double>(vData.size() - 1), colors)) ok = false;
      }
      if (!ok) ++failures;
      ++nChecked;
   }
   const std::vector<Polar> one = { Polar(RandomCell()) };
   const std::vector<Circle> single = PlotPoints(1, one, controls, colors);
   if (single.size() != 1 || !SameColor(single[0], 1.0, colors)) ++failures;
   ++nChecked;
   return ReportResult(failures, nChecked, "point sets (and one single point): colors run from the first to the last in input order");
}

// The color guide has nColorGuideCircles circles, from the first color to
// the last, evenly spaced in color
inline int TestColorGuide() {
   const ColorRange colors(0xFFFF00, 0x1589FF);
   const std::vector<Circle> guide = ReadCircles(ColorGuide::PrepareColorGuide(colors, 1150, 750));
   int failures = 0;
   if (guide.size() != ColorGuide::nColorGuideCircles) ++failures;
   for (size_t i = 0; failures == 0 && i < guide.size(); ++i) {
      const double frac = static_cast<double>(i) / static_cast<double>(guide.size() - 1);
      if (!SameColor(guide[i], frac, colors)) ++failures;
   }
   return ReportResult(failures, 1, "color guide: 9 circles from the first color to the last");
}

struct TestEntry {
   std::string title;
   std::function<int(const PlotPolarControls&)> run;
};

inline int RunTestPolarCoordinates(const PlotPolarControls&) { return TestPolarCoordinates(); }
inline int RunTestColorGuide(const PlotPolarControls&) { return TestColorGuide(); }

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "polar coordinates of a cell", RunTestPolarCoordinates },
      { "point positions in the three plots", TestPointPositions },
      { "point colors follow the input order", TestPointColors },
      { "the color guide", RunTestColorGuide },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunPlotPolarTests(const PlotPolarControls& controls) {
   ShowProgramHeader("PlotPolar -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; PlotPolar self-tests" << std::endl;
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
      failures += tests[static_cast<size_t>(n - 1)].run(controls);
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

} // namespace PlotPolarTests

#endif // PLOTPOLAR_TESTS_H
