#ifndef FOLLOW_TESTS_H
#define FOLLOW_TESTS_H

// FollowTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.
//
// They check the paths each MODE makes, the distance types, and the glitch
// detector -- not the SVG picture.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "Distance.h"
#include "DistanceFactory.h"
#include "DistanceTypes.h"
#include "FollowControls.h"
#include "G6.h"
#include "GlitchTypes.h"
#include "LatticeCell.h"
#include "LRL_Vector3.h"
#include "Niggli.h"
#include "Path.h"
#include "ProgramHeader.h"
#include "S6.h"

namespace FollowTests {

const int nRandomCells = 100;
const int nPathPoints = 25;
const double relativeTolerance = 1.0E-9;
// CS6Dist takes a square root of a difference of squares, so a zero distance
// comes out as about sqrt(machine epsilon) times the size of the cell
const double distanceTolerance = 1.0E-7;

inline void PrintTestSeparator() {
   std::cout << ";" << std::endl;
   std::cout << "; ==============================================================================" << std::endl;
}

inline int ReportResult(const int failures, const int nChecked, const std::string& what) {
   std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nChecked
      << " " << what << ", failures " << failures << std::endl;
   return failures;
}

inline bool Near(const S6& a, const S6& b) {
   return (a - b).norm() <= relativeTolerance * std::max(1.0, std::max(a.norm(), b.norm()));
}

// a random Niggli-reduced primitive cell
inline G6 RandomReducedG6() {
   G6 reduced;
   Niggli::Reduce(G6(S6::randDeloneReduced()), reduced);
   return reduced;
}

// the same lattice described with edges (a+b, b, c): metric U G U^T
inline G6 ShearedDescription(const G6& g) {
   const Matrix_3x3 U(1.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0);
   const Matrix_3x3 G(
      g[0], g[5] / 2.0, g[4] / 2.0,
      g[5] / 2.0, g[1], g[3] / 2.0,
      g[4] / 2.0, g[3] / 2.0, g[2]);
   const Matrix_3x3 Gp = U * G * U.Transpose();
   G6 out;
   out[0] = Gp[0];
   out[1] = Gp[4];
   out[2] = Gp[8];
   out[3] = 2.0 * Gp[5];
   out[4] = 2.0 * Gp[2];
   out[5] = 2.0 * Gp[1];
   return out;
}

inline S6 NiggliS6(const LatticeCell& c) {
   G6 reduced;
   Niggli::Reduce(c.toPrimitive(), reduced);
   return S6(reduced);
}

// the points of a path are equally spaced along a straight line
inline bool EquallySpaced(const Path& path, const bool useFirst) {
   const S6 step = useFirst ? S6(path[1].first.getCell()) - S6(path[0].first.getCell())
      : S6(path[1].second.getCell()) - S6(path[0].second.getCell());
   for (size_t i = 1; i + 1 < path.size(); ++i) {
      const S6 next = useFirst ? S6(path[i + 1].first.getCell()) - S6(path[i].first.getCell())
         : S6(path[i + 1].second.getCell()) - S6(path[i].second.getCell());
      if (!Near(next, step)) return false;
   }
   return true;
}

// Each MODE's path has POINTS steps, starts and ends where the help says,
// and moves in equal steps along a straight line
inline int TestPaths() {
   int failures = 0;
   int nChecked = 0;
   int invalidChord3Points = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const LatticeCell c1(ShearedDescription(RandomReducedG6()), "P");
      const LatticeCell c2(ShearedDescription(RandomReducedG6()), "P");
      const LatticeCell c3(RandomReducedG6(), "P");
      const S6 s1(c1.getCell());
      const S6 s2(c2.getCell());
      const S6 s3(c3.getCell());

      // POINT: the cell as entered to its Niggli-reduced primitive cell
      const Path point = Path::generatePointPath(c1, nPathPoints);
      const bool pointOk = point.size() == static_cast<size_t>(nPathPoints)
         && Near(S6(point.front().first.getCell()), s1)
         && Near(S6(point.back().first.getCell()), NiggliS6(c1))
         && Near(S6(point.front().second.getCell()), NiggliS6(c1))
         && EquallySpaced(point, true);
      // LINE: cell 1 to cell 2, distance to cell 2
      const Path line = Path::generateLinePath(c1, c2, nPathPoints);
      const bool lineOk = line.size() == static_cast<size_t>(nPathPoints)
         && Near(S6(line.front().first.getCell()), s1)
         && Near(S6(line.back().first.getCell()), s2)
         && Near(S6(line.front().second.getCell()), s2)
         && EquallySpaced(line, true);
      // CHORD: each cell to its own Niggli-reduced primitive cell
      const Path chord = Path::generateChordPath(c1, c2, nPathPoints);
      const bool chordOk = chord.size() == static_cast<size_t>(nPathPoints)
         && Near(S6(chord.front().first.getCell()), s1)
         && Near(S6(chord.front().second.getCell()), s2)
         && Near(S6(chord.back().first.getCell()), NiggliS6(c1))
         && Near(S6(chord.back().second.getCell()), NiggliS6(c2))
         && EquallySpaced(chord, true) && EquallySpaced(chord, false);
      // CHORD3: the midpoint of cells 1 and 2 moves to cell 3, separation
      // fixed. A moving point can leave the region of valid cells; such
      // points are marked invalid (and skipped by Follow), so each valid
      // point is compared with where it should be.
      const Path chord3 = Path::generateChord3Path(c1, c2, c3, nPathPoints);
      bool chord3Ok = chord3.size() == static_cast<size_t>(nPathPoints);
      for (size_t i = 0; chord3Ok && i < chord3.size(); ++i) {
         const double t = static_cast<double>(i) / static_cast<double>(nPathPoints - 1);
         const S6 mid = (s1 + s2) * 0.5 * (1.0 - t) + s3 * t;
         const S6 expected1 = mid - (s2 - s1) * 0.5;
         const S6 expected2 = mid + (s2 - s1) * 0.5;
         const S6 p1(chord3[i].first.getCell());
         const S6 p2(chord3[i].second.getCell());
         if (Path::PathPointIsValid(p1)) {
            if (!Near(p1, expected1)) chord3Ok = false;
         }
         else {
            ++invalidChord3Points;
         }
         if (Path::PathPointIsValid(p2)) {
            if (!Near(p2, expected2)) chord3Ok = false;
         }
         else {
            ++invalidChord3Points;
         }
      }
      // TRIANGLE: cells 1 and 2 each move to cell 3
      const Path triangle = Path::generateTrianglePath(c1, c2, c3, nPathPoints);
      const bool triangleOk = triangle.size() == static_cast<size_t>(nPathPoints)
         && Near(S6(triangle.front().first.getCell()), s1)
         && Near(S6(triangle.front().second.getCell()), s2)
         && Near(S6(triangle.back().first.getCell()), s3)
         && Near(S6(triangle.back().second.getCell()), s3)
         && EquallySpaced(triangle, true) && EquallySpaced(triangle, false);
      // SPLINE: through the cells in order, ending at the last cell
      const std::vector<LatticeCell> splineCells = { c1, c2, c3 };
      const Path spline = Path::generateSplinePath(nPathPoints, splineCells);
      const bool splineOk = spline.size() == static_cast<size_t>(nPathPoints)
         && (S6(spline.front().first.getCell()) - s1).norm() <= 1.0E-4 * s1.norm()
         && (S6(spline.back().first.getCell()) - s3).norm() <= 1.0E-4 * s3.norm()
         && Near(S6(spline.front().second.getCell()), s3);

      const bool results[] = { pointOk, lineOk, chordOk, chord3Ok, triangleOk, splineOk };
      static const char* const names[] = { "POINT", "LINE", "CHORD", "CHORD3", "TRIANGLE", "SPLINE" };
      for (size_t k = 0; k < 6; ++k) {
         if (!results[k]) {
            ++failures;
            if (failures <= 5) std::cout << ";   " << names[k] << " path wrong for random set " << n << std::endl;
         }
         ++nChecked;
      }
   }
   std::cout << ";   (CHORD3: " << invalidChord3Points << " of " << 2 * nRandomCells * nPathPoints
      << " moving points left the valid cells and were marked invalid, as expected)" << std::endl;
   return ReportResult(failures, nChecked,
      "paths (POINT LINE CHORD CHORD3 TRIANGLE SPLINE): right length, ends, equal steps");
}

inline std::vector<std::unique_ptr<Distance>> AllDistances() {
   DistanceTypes types;
   types.setEnabledTypes({ "CS", "NC", "V7", "RI", "U", "P3", "PH" });
   return DistanceFactory::createEnabledDistances(types);
}

// Every distance type is 0 from a cell to itself
inline int TestZeroToItself() {
   const std::vector<std::unique_ptr<Distance>> distances = AllDistances();
   int failures = 0;
   int nChecked = 0;
   for (int n = 0; n < nRandomCells; ++n) {
      const G6 g = RandomReducedG6();
      for (const std::unique_ptr<Distance>& d : distances) {
         if (std::abs(d->dist(S6(g), S6(g))) > distanceTolerance * g.norm()) {
            ++failures;
            std::cout << ";   " << d->getName() << " is not 0 from a cell to itself" << std::endl;
         }
         ++nChecked;
      }
   }
   return ReportResult(failures, nChecked, "cells x distance types: 0 from a cell to itself");
}

// Two descriptions of one lattice (a reduced cell, and the same lattice with
// edges a+b, b, c -- the two ends of a POINT path): every distance type that
// reduces its cells gives 0. P3 does not reduce, so it is reported, not tested.
inline int TestTwoDescriptions() {
   const std::vector<std::unique_ptr<Distance>> distances = AllDistances();
   int failures = 0;
   int nChecked = 0;
   double largestP3 = 0.0;
   for (int n = 0; n < nRandomCells; ++n) {
      const G6 g = RandomReducedG6();
      const G6 sheared = ShearedDescription(g);
      for (const std::unique_ptr<Distance>& d : distances) {
         const double value = d->dist(S6(sheared), S6(g));
         if (d->getName() == "P3") {
            largestP3 = std::max(largestP3, value / g.norm());
            continue;
         }
         if (std::abs(value) > distanceTolerance * g.norm()) {
            ++failures;
            if (failures <= 5) std::cout << ";   " << d->getName() << " is not 0 for two descriptions of one lattice" << std::endl;
         }
         ++nChecked;
      }
   }
   std::cout << ";   (P3, which does not reduce, gave up to " << largestP3
      << " times the size of the cell, as expected)" << std::endl;
   return ReportResult(failures, nChecked,
      "cells x distance types CS NC PH V7 RI DC7u: 0 for two descriptions of one lattice");
}

// The glitch detector finds a step put into a smooth curve, at the right
// place, and nothing on the smooth curve
inline int TestGlitchDetector() {
   int failures = 0;
   const size_t n = 100;
   std::vector<double> smooth;
   for (size_t i = 0; i < n; ++i) smooth.push_back(10.0 + 0.5 * static_cast<double>(i));
   const std::vector<Glitch> none = Glitch::DetectGlitches(smooth, 4.0, 5);
   if (!none.empty()) {
      ++failures;
      std::cout << ";   " << none.size() << " glitch(es) found on a straight line" << std::endl;
   }
   std::vector<double> stepped = smooth;
   const size_t stepAt = 50;
   for (size_t i = stepAt + 1; i < n; ++i) stepped[i] += 15.0;
   const std::vector<Glitch> found = Glitch::DetectGlitches(stepped, 4.0, 5);
   bool foundStep = false;
   for (const Glitch& g : found) {
      if (g.index == stepAt) foundStep = true;
   }
   if (!foundStep) {
      ++failures;
      std::cout << ";   the step after point " << stepAt << " was not found (" << found.size() << " glitch(es) found)" << std::endl;
   }
   return ReportResult(failures, 2, "curves: no glitch on a straight line, the glitch found at a step");
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

inline std::vector<TestEntry> MakeTestTable() {
   return {
      { "the path of each MODE", TestPaths },
      { "every distance type is 0 from a cell to itself", TestZeroToItself },
      { "distance types are 0 for two descriptions of one lattice", TestTwoDescriptions },
      { "the glitch detector", TestGlitchDetector },
   };
}

inline void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

inline int RunFollowTests(const FollowControls& controls) {
   ShowProgramHeader("Follow -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; Follow self-tests" << std::endl;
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

} // namespace FollowTests

#endif // FOLLOW_TESTS_H
