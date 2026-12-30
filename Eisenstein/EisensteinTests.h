#ifndef EISENSTEINTESTS_H
#define EISENSTEINTESTS_H

// EisensteinTests.h -- self-tests for Eisenstein, run by the TEST control.
// The tests are a table (MakeTestTable); RunEisensteinTests runs the ones
// selected by TEST and prints the separators and the summary.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "B4.h"
#include "EisensteinCompare.h"
#include "EisensteinControls.h"
#include "EisensteinMatrixSets.h"
#include "EisensteinReduce.h"
#include "EisensteinSettings.h"
#include "G6.h"
#include "LRL_Cell.h"
#include "LRL_Vector3.h"
#include "MatrixCellOperator.h"
#include "S6.h"
#include "ProgramHeader.h"

namespace EisensteinTests {

   inline const int nRandomCells = 50;

   inline int ReportResult(const int failures, const std::string& what) {
      std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << what
         << ", failures " << failures << std::endl;
      return (failures == 0) ? 0 : 1;
   }

   inline void PrintTestSeparator() {
      std::cout << "; ----------------------------------------------------------------" << std::endl;
   }

   inline EisensteinSettings SettingsWith(const EisensteinSettings& base,
      const DescentChoice descent, const int nmax) {
      EisensteinSettings s(base);
      s.descent = descent;
      s.nmax = nmax;
      return s;
   }

   inline double RelativeDifference(const G6& a, const G6& b) {
      double num = 0.0;
      double den = 0.0;
      for (size_t i = 0; i < 6; ++i) {
         num += (a[i] - b[i]) * (a[i] - b[i]);
         den += b[i] * b[i];
      }
      return std::sqrt(num / den);
   }

   // the set sizes, and every matrix has determinant +1
   inline int TestSetSizes(const EisensteinSettings&) {
      const std::vector<std::pair<MatrixSetChoice, size_t>> expected = {
         { MatrixSetChoice::Shears12, 12 }, { MatrixSetChoice::Edges24, 24 },
         { MatrixSetChoice::Classes145, 145 }, { MatrixSetChoice::Full3480, 3480 } };
      int failures = 0;
      for (const auto& e : expected) {
         const std::vector<Matrix_3x3>& ms = EisensteinMatrices::MatrixSet(e.first);
         int badDet = 0;
         for (const Matrix_3x3& m : ms) {
            if (std::abs(m.Det() - 1.0) > 1.0E-12) ++badDet;
         }
         const bool ok = (ms.size() == e.second && badDet == 0);
         std::cout << ";   " << EisensteinMatrices::MatrixSetName(e.first) << ": " << ms.size()
            << " matrices (expect " << e.second << "), determinant not 1: " << badDet
            << (ok ? "" : "   <-- FAIL") << std::endl;
         if (!ok) ++failures;
      }
      const size_t nPerms = EisensteinMatrices::SignedPermutations24().size();
      std::cout << ";   signed permutations with determinant +1: " << nPerms << " (expect 24)" << std::endl;
      if (nPerms != 24) ++failures;
      return ReportResult(failures, "matrix set sizes");
   }

   // the 145 classes each have 24 members, and every member of a class gives
   // the same trace as its class matrix
   inline int TestClasses(const EisensteinSettings&) {
      const std::vector<Matrix_3x3>& full = EisensteinMatrices::Full3480();
      std::map<Matrix_3x3, int> members;
      for (const Matrix_3x3& m : full) ++members[EisensteinMatrices::ClassKey(m)];
      int failures = 0;
      for (const auto& entry : members) {
         if (entry.second != 24) ++failures;
      }
      if (members.size() != 145) ++failures;
      std::cout << ";   classes " << members.size() << " (expect 145), classes without 24 members "
         << failures << std::endl;

      int traceFailures = 0;
      for (int c = 0; c < 5; ++c) {
         const G6 cell = G6(S6::randDeloneReduced());
         const EisensteinReduction::Metric g = EisensteinReduction::MetricFromG6(cell);
         for (const Matrix_3x3& m : full) {
            const double t = EisensteinReduction::TransformedTrace(m, g);
            const double tKey = EisensteinReduction::TransformedTrace(EisensteinMatrices::ClassKey(m), g);
            if (std::abs(t - tKey) > 1.0E-9 * tKey) ++traceFailures;
         }
      }
      std::cout << ";   members whose trace differs from their class matrix: " << traceFailures << std::endl;
      return ReportResult(failures + traceFailures, "145 classes of 24 with equal traces");
   }

   // the metric-tensor transform equals the old B4 transform, and the
   // direct trace equals the trace of the transformed cell
   inline int TestTransformMatchesB4(const EisensteinSettings&) {
      int failures = 0;
      for (int c = 0; c < 20; ++c) {
         const G6 cell = G6(S6::randDeloneReduced());
         for (const Matrix_3x3& m : EisensteinMatrices::Edges24()) {
            const G6 viaMetric = EisensteinReduction::TransformG6(m, cell);
            const G6 viaB4 = G6(m * LRL_Cell(cell));
            const double direct = EisensteinReduction::TransformedTrace(m, EisensteinReduction::MetricFromG6(cell));
            const EisensteinReduction::Move move = EisensteinReduction::MakeMove(m);
            double g[6] = { cell[0], cell[1], cell[2], cell[3], cell[4], cell[5] };
            const double moveTrace = EisensteinReduction::TraceAfterMove(move, g);
            EisensteinReduction::ApplyMove(move, g);
            const G6 viaMove(g[0], g[1], g[2], g[3], g[4], g[5]);
            if (RelativeDifference(viaMetric, viaB4) > 1.0E-9
               || RelativeDifference(viaMove, viaB4) > 1.0E-9
               || std::abs(direct - EisensteinReduction::TraceOfG6(viaMetric)) > 1.0E-9 * direct
               || std::abs(moveTrace - EisensteinReduction::TraceOfG6(viaMetric)) > 1.0E-9 * direct) {
               ++failures;
            }
         }
      }
      return ReportResult(failures, "20 cells x 24 matrices: metric and prepared-move transforms equal the B4 transform");
   }

   // a cell the 12 shears cannot reduce: a = b = c = 10 with every pair at
   // a.b = -40 (G6 100 100 100 -80 -80 -80). No a +- b is shorter, but
   // a + b + c is (length^2 60), so 12 stops at trace 300 and the others
   // reach the Niggli trace.
   inline int TestShearsAreNotEnough(const EisensteinSettings& base) {
      const G6 cell(100.0, 100.0, 100.0, -80.0, -80.0, -80.0);
      const double niggliTrace = EisensteinReduction::TraceOfG6(EisensteinCompare::NiggliReduce(cell, base));
      int failures = 0;
      for (const MatrixSetChoice choice : EisensteinMatrices::AllMatrixSetChoices()) {
         const EisensteinReduction::Result r = EisensteinMatrices::ReduceWith(cell, choice, base);
         const bool reaches = EisensteinReduction::MatchesTrace(r.trace, niggliTrace);
         const bool expectReach = (choice != MatrixSetChoice::Shears12);
         const bool ok = (reaches == expectReach)
            && (expectReach || std::abs(r.trace - 300.0) < 1.0E-9);
         std::cout << ";   " << EisensteinMatrices::MatrixSetName(choice) << ": trace " << r.trace
            << " (Niggli " << niggliTrace << ")" << (ok ? "" : "   <-- FAIL") << std::endl;
         if (!ok) ++failures;
      }
      return ReportResult(failures, "12 shears stop above the minimum; 24, 12 then 24, 145 and 3480 reach it");
   }

   // random skewed cells: 24, 145 and 3480 reach the Niggli trace with both
   // descents, and 145 gives the same trace as 3480
   inline int TestRandomCellsReachMinimum(const EisensteinSettings& base) {
      int failures = 0;
      int differ145 = 0;
      for (int c = 0; c < nRandomCells; ++c) {
         const G6 cell = EisensteinCompare::RandomSkewedCell(base.skew);
         const double niggliTrace = EisensteinReduction::TraceOfG6(EisensteinCompare::NiggliReduce(cell, base));
         for (const DescentChoice descent : { DescentChoice::Best, DescentChoice::First }) {
            const EisensteinSettings s = SettingsWith(base, descent, base.nmax);
            double trace145 = 0.0;
            double trace3480 = 0.0;
            for (const MatrixSetChoice choice : { MatrixSetChoice::Edges24, MatrixSetChoice::Shears12Then24,
               MatrixSetChoice::Classes145, MatrixSetChoice::Full3480 }) {
               const EisensteinReduction::Result r = EisensteinMatrices::ReduceWith(cell, choice, s);
               if (!EisensteinReduction::MatchesTrace(r.trace, niggliTrace) || r.hitLimit) ++failures;
               if (choice == MatrixSetChoice::Classes145) trace145 = r.trace;
               if (choice == MatrixSetChoice::Full3480) trace3480 = r.trace;
            }
            if (std::abs(trace145 - trace3480) > 1.0E-9 * trace3480) ++differ145;
         }
      }
      std::cout << ";   145 and 3480 traces differ: " << differ145 << std::endl;
      return ReportResult(failures + differ145, std::to_string(nRandomCells)
         + " random cells: 24, 12 then 24, 145 and 3480 reach the Niggli trace (BEST and FIRST)");
   }

   // at NMAX the last cell is returned with the flag set
   inline int TestMoveLimit(const EisensteinSettings& base) {
      int failures = 0;
      const G6 cell = EisensteinCompare::RandomSkewedCell(std::max(2, base.skew));
      const EisensteinReduction::Result full = EisensteinReduction::Reduce(
         cell, EisensteinMatrices::Moves(MatrixSetChoice::Edges24), base);
      if (full.steps < 2) {
         std::cout << ";   (this cell needed fewer than 2 moves; nothing to limit)" << std::endl;
         return ReportResult(0, "NMAX returns the last cell with a note");
      }
      const EisensteinReduction::Result limited = EisensteinReduction::Reduce(
         cell, EisensteinMatrices::Moves(MatrixSetChoice::Edges24), SettingsWith(base, base.descent, 1));
      const bool ok = limited.hitLimit && limited.steps == 1 && limited.Cell().IsValid()
         && limited.trace < EisensteinReduction::TraceOfG6(cell) && limited.trace > full.trace;
      std::cout << ";   NMAX 1: moves " << limited.steps << ", limit flag "
         << (limited.hitLimit ? "set" : "not set") << ", trace " << limited.trace
         << " (start " << EisensteinReduction::TraceOfG6(cell) << ", full reduction " << full.trace << ")"
         << (ok ? "" : "   <-- FAIL") << std::endl;
      if (!ok) ++failures;
      return ReportResult(failures, "NMAX returns the last cell with a note");
   }

   // an already Niggli-reduced cell: with NIGGLICHECK it is returned at once
   // (0 moves, 0 matrices tried); without, one pass of the set finds
   // nothing to improve. Either way the trace is unchanged.
   inline int TestNiggliCheck(const EisensteinSettings& base) {
      int failures = 0;
      for (int c = 0; c < nRandomCells; ++c) {
         const G6 reduced = EisensteinCompare::NiggliReduce(EisensteinCompare::RandomSkewedCell(base.skew), base);
         const double trace = EisensteinReduction::TraceOfG6(reduced);
         for (const bool check : { true, false }) {
            EisensteinSettings s(base);
            s.niggliCheck = check;
            const EisensteinReduction::Result r = EisensteinMatrices::ReduceWith(reduced, MatrixSetChoice::Edges24, s);
            const long long expectEvaluations = check ? 0 : 24;
            if (r.steps != 0 || r.evaluations != expectEvaluations
               || std::abs(r.trace - trace) > 1.0E-12 * trace) {
               ++failures;
            }
         }
      }
      return ReportResult(failures, std::to_string(nRandomCells)
         + " Niggli-reduced cells: NIGGLICHECK ON tries 0 matrices, OFF tries 24, no moves");
   }

   // STANDARD NIGGLI: 24 followed by Niggli gives the same cell as Niggli
   // reduction of the original cell
   inline int TestStandardNiggli(const EisensteinSettings& base) {
      int failures = 0;
      for (int c = 0; c < nRandomCells; ++c) {
         const G6 cell = EisensteinCompare::RandomSkewedCell(base.skew);
         const G6 niggli = EisensteinCompare::NiggliReduce(cell, base);
         for (const DescentChoice descent : { DescentChoice::Best, DescentChoice::First }) {
            EisensteinSettings s(base);
            s.descent = descent;
            s.standard = StandardChoice::Niggli;
            const G6 standard = EisensteinMatrices::ReduceToStandard(cell, MatrixSetChoice::Edges24, s).Cell();
            if (RelativeDifference(standard, niggli) > 1.0E-9) ++failures;
         }
      }
      return ReportResult(failures, std::to_string(nRandomCells)
         + " random cells: 24 + Niggli gives the Niggli cell of the input (BEST and FIRST)");
   }

   struct TestEntry {
      std::string title;
      int (*run)(const EisensteinSettings&);
   };

   inline std::vector<TestEntry> MakeTestTable() {
      return {
         { "matrix set sizes and determinants", TestSetSizes },
         { "the 145 classes", TestClasses },
         { "metric transform equals B4 transform", TestTransformMatchesB4 },
         { "12 shears are not enough", TestShearsAreNotEnough },
         { "random cells reach the minimum trace", TestRandomCellsReachMinimum },
         { "NMAX limit", TestMoveLimit },
         { "NIGGLICHECK", TestNiggliCheck },
         { "STANDARD NIGGLI", TestStandardNiggli },
      };
   }

   inline void ListTests(const std::vector<TestEntry>& tests) {
      std::cout << "; Eisenstein tests" << std::endl;
      for (size_t i = 0; i < tests.size(); ++i) {
         std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
      }
   }

   inline int RunEisensteinTests(const EisenControls& controls) {
      ShowProgramHeader("Eisenstein -- TEST");
      const std::vector<TestEntry> tests = MakeTestTable();
      const int nTests = static_cast<int>(tests.size());
      std::cout << "; Eisenstein self-tests" << std::endl;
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
         failures += tests[static_cast<size_t>(n - 1)].run(controls.getSettings());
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

} // namespace EisensteinTests

#endif // EISENSTEINTESTS_H
