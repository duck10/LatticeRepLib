#ifndef SVD_TESTS_H
#define SVD_TESTS_H

// SVDTests.h -- the self-tests run by the TEST control, and their runner.
// The tests are listed in one table (MakeTestTable); the runner prints the
// separators and headings and totals the failures.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "G6.h"
#include "LatticeCell.h"
#include "LRL_Cell.h"
#include "rhrand.h"
#include "S6.h"
#include "SVDControls.h"
#include "ProgramHeader.h"

namespace SVDTests {

   inline void PrintTestSeparator() {
      std::cout << ";" << std::endl;
      std::cout << "; ==============================================================================" << std::endl;
   }

   inline double Dot(const std::vector<double>& u, const std::vector<double>& v) {
      double d = 0.0;
      for (size_t i = 0; i < u.size(); ++i) d += u[i] * v[i];
      return d;
   }

   inline std::vector<double> Multiply(const Matrix& a, const std::vector<double>& v) {
      std::vector<double> out;
      for (size_t i = 0; i < a.size(); ++i) out.push_back(Dot(a[i], v));
      return out;
   }

   // the singular values on one line
   inline std::string FormatValues(const std::vector<double>& w) {
      std::ostringstream os;
      os << std::setprecision(6);
      for (size_t i = 0; i < w.size(); ++i) os << " " << w[i];
      return os.str();
   }

   // how many singular values are larger than relTol * the largest
   inline size_t NumericalRank(const std::vector<double>& w, const double relTol) {
      if (w.empty() || w[0] <= 0.0) return 0;
      size_t rank = 0;
      for (size_t i = 0; i < w.size(); ++i) {
         if (w[i] > relTol * w[0]) ++rank;
      }
      return rank;
   }

   // checks that hold for any matrix, printed with the measured errors:
   //   orthonormal   max | v_i . v_j - delta_ij |
   //   |A v| = w     max | |A v_i| - w_i |  (relative to |A|)
   //   sorted        w_1 >= w_2 >= ...
   //   sum w^2       | sum w_i^2 - sum of squares of A |  (relative)
   inline int CheckDecomposition(const Matrix& a, const SVDResult& r, const std::string& label) {
      const double tol = 1.0E-8;
      double frobenius2 = 0.0;
      for (size_t i = 0; i < a.size(); ++i) frobenius2 += Dot(a[i], a[i]);
      const double scale = std::max(1.0, std::sqrt(frobenius2));

      double orthoError = 0.0;
      double normError = 0.0;
      bool sorted = true;
      double sumW2 = 0.0;
      for (size_t i = 0; i < r.values.size(); ++i) {
         sumW2 += r.values[i] * r.values[i];
         if (i > 0 && r.values[i] > r.values[i - 1]) sorted = false;
         for (size_t j = 0; j < r.vectors.size(); ++j) {
            const double expected = (i == j) ? 1.0 : 0.0;
            orthoError = std::max(orthoError, std::abs(Dot(r.vectors[i], r.vectors[j]) - expected));
         }
         const std::vector<double> av = Multiply(a, r.vectors[i]);
         normError = std::max(normError, std::abs(std::sqrt(Dot(av, av)) - r.values[i]) / scale);
      }
      const double sumError = std::abs(sumW2 - frobenius2) / (scale * scale);
      const bool ok = orthoError <= tol && normError <= tol && sorted && sumError <= tol;
      std::cout << ";   " << ((ok) ? "PASS  " : "FAIL  ") << label << std::endl;
      std::cout << ";         singular values" << FormatValues(r.values) << std::endl;
      std::cout << std::setprecision(2) << std::scientific;
      std::cout << ";         errors: orthonormal " << orthoError << "   |A v| - w " << normError
         << "   sum w^2 " << sumError << ((sorted) ? "   sorted" : "   NOT SORTED") << std::endl;
      std::cout << std::defaultfloat << std::setprecision(6);
      return (ok) ? 0 : 1;
   }

   inline int TestRandomMatrices() {
      int failures = 0;
      const size_t rowCounts[3] = { 20, 6, 3 };
      for (size_t k = 0; k < 3; ++k) {
         Matrix a;
         for (size_t i = 0; i < rowCounts[k]; ++i) {
            std::vector<double> row;
            for (size_t j = 0; j < 6; ++j) row.push_back(200.0 * SharedRHrand().urand() - 100.0);
            a.push_back(row);
         }
         failures += CheckDecomposition(a, ComputeSVD(a),
            "random " + std::to_string(rowCounts[k]) + " x 6 matrix (entries -100 to 100)");
      }
      std::cout << ";   (a 3 x 6 matrix has rank 3, so its last three singular values are 0)" << std::endl;
      return failures;
   }

   // A = diag(1 .. 6): singular values 6 .. 1 with unit vectors along the axes
   inline int TestDiagonal() {
      Matrix a(6, std::vector<double>(6, 0.0));
      for (size_t i = 0; i < 6; ++i) a[i][i] = static_cast<double>(i + 1);
      const SVDResult r = ComputeSVD(a);
      int failures = CheckDecomposition(a, r, "diag(1, 2, 3, 4, 5, 6)");
      bool ok = true;
      for (size_t i = 0; i < 6; ++i) {
         if (std::abs(r.values[i] - static_cast<double>(6 - i)) > 1.0E-10) ok = false;
         if (std::abs(std::abs(r.vectors[i][5 - i]) - 1.0) > 1.0E-10) ok = false;
      }
      std::cout << ";   " << ((ok) ? "PASS  " : "FAIL  ") << "expected 6 5 4 3 2 1, each vector along one axis" << std::endl;
      if (!ok) ++failures;
      return failures;
   }

   // rows k * u (k = 1 .. 8) for a fixed unit vector u: one nonzero singular
   // value, sqrt(sum k^2) = sqrt(204), with vector +/- u
   inline int TestRankOne() {
      std::vector<double> u{ 1, -2, 3, -4, 5, -6 };
      const double un = std::sqrt(Dot(u, u));
      for (size_t i = 0; i < u.size(); ++i) u[i] /= un;
      Matrix a;
      double sumK2 = 0.0;
      for (int k = 1; k <= 8; ++k) {
         std::vector<double> row;
         for (size_t i = 0; i < u.size(); ++i) row.push_back(k * u[i]);
         a.push_back(row);
         sumK2 += static_cast<double>(k * k);
      }
      const SVDResult r = ComputeSVD(a);
      int failures = CheckDecomposition(a, r, "rows k * u, k = 1 .. 8, u = (1, -2, 3, -4, 5, -6) / |u|");
      const double parallel = std::abs(Dot(r.vectors[0], u));
      bool ok = std::abs(r.values[0] - std::sqrt(sumK2)) <= 1.0E-10 && std::abs(parallel - 1.0) <= 1.0E-10;
      for (size_t i = 1; i < r.values.size(); ++i) {
         if (std::abs(r.values[i]) > 1.0E-10) ok = false;
      }
      std::cout << ";   " << ((ok) ? "PASS  " : "FAIL  ")
         << "expected one value sqrt(204) = " << std::sqrt(sumK2) << ", the rest 0;  |v1 . u| = " << parallel << std::endl;
      if (!ok) ++failures;
      return failures;
   }

   // after centering every column has mean 0, and adding the same row to
   // every row of the data does not change the centered decomposition
   inline int TestCentering() {
      Matrix a;
      for (size_t i = 0; i < 12; ++i) {
         std::vector<double> row;
         for (size_t j = 0; j < 6; ++j) row.push_back(200.0 * SharedRHrand().urand() - 100.0);
         a.push_back(row);
      }
      const std::vector<double> offset{ -50, 20, 10, -80, -90, -100 };
      Matrix shifted(a);
      for (size_t i = 0; i < shifted.size(); ++i) {
         for (size_t j = 0; j < 6; ++j) shifted[i][j] += offset[j];
      }
      const Matrix ca = CenterRows(a);
      const Matrix cs = CenterRows(shifted);
      double maxMean = 0.0;
      const std::vector<double> m = ColumnMeans(ca);
      for (size_t j = 0; j < m.size(); ++j) maxMean = std::max(maxMean, std::abs(m[j]));
      const bool meansZero = maxMean <= 1.0E-10;
      const SVDResult r0 = ComputeSVD(shifted);
      const SVDResult r1 = ComputeSVD(ca);
      const SVDResult r2 = ComputeSVD(cs);
      double maxDiff = 0.0;
      for (size_t i = 0; i < r1.values.size(); ++i) maxDiff = std::max(maxDiff, std::abs(r1.values[i] - r2.values[i]));
      const bool same = maxDiff <= 1.0E-8 * std::max(1.0, r1.values[0]);
      std::cout << ";   12 random rows A, and A + offset with offset = (-50, 20, 10, -80, -90, -100) in every row" << std::endl;
      std::cout << ";         A + offset, not centered" << FormatValues(r0.values) << std::endl;
      std::cout << ";         A, centered             " << FormatValues(r1.values) << std::endl;
      std::cout << ";         A + offset, centered    " << FormatValues(r2.values) << std::endl;
      std::cout << ";   " << ((meansZero) ? "PASS  " : "FAIL  ") << "largest column mean after centering " << maxMean << std::endl;
      std::cout << ";   " << ((same) ? "PASS  " : "FAIL  ") << "the two centered sets agree, largest difference " << maxDiff << std::endl;
      return ((meansZero) ? 0 : 1) + ((same) ? 0 : 1);
   }

   // REDUCE SELLING gives no positive S6 component; REDUCE NIGGLI gives a cell
   // that Niggli reduction leaves unchanged
   inline int TestReduction() {
      std::vector<LatticeCell> cells;
      for (int i = 0; i < 100; ++i) {
         cells.push_back(LatticeCell(G6(S6::rand()), "P", "RANDOM"));
      }
      const Matrix selling = RowsFromInputCells(cells, "SELLING", false);
      int positive = 0;
      for (size_t i = 0; i < selling.size(); ++i) {
         for (size_t j = 0; j < 6; ++j) {
            if (selling[i][j] > 1.0E-8) {
               ++positive;
               break;
            }
         }
      }
      const Matrix niggli = RowsFromInputCells(cells, "NIGGLI", false);
      int notReduced = 0;
      for (size_t i = 0; i < niggli.size(); ++i) {
         const S6 s(niggli[i][0], niggli[i][1], niggli[i][2], niggli[i][3], niggli[i][4], niggli[i][5]);
         G6 again;
         Niggli::Reduce(G6(s), again);
         if ((again - G6(s)).norm() > 1.0E-6 * G6(s).norm()) ++notReduced;
      }
      const S6 first(selling[0][0], selling[0][1], selling[0][2], selling[0][3], selling[0][4], selling[0][5]);
      const S6 firstN(niggli[0][0], niggli[0][1], niggli[0][2], niggli[0][3], niggli[0][4], niggli[0][5]);
      std::cout << ";   first random cell, as S6:      " << S6(cells[0].toPrimitive()) << std::endl;
      std::cout << ";         REDUCE SELLING row       " << first << std::endl;
      std::cout << ";         REDUCE NIGGLI row (S6)   " << firstN << std::endl;
      std::cout << ";   " << ((positive == 0) ? "PASS  " : "FAIL  ")
         << "REDUCE SELLING: of 100 random cells, " << positive << " rows have a positive component" << std::endl;
      std::cout << ";   " << ((notReduced == 0) ? "PASS  " : "FAIL  ")
         << "REDUCE NIGGLI: of 100 random cells, " << notReduced << " rows change on a second reduction" << std::endl;
      return positive + notReduced;
   }

   // Cells of one lattice type lie in a linear subspace of S6 when they are
   // written in the same setting (REDUCE NONE), so the number of nonzero
   // singular values is the dimension of that subspace:
   //   aP 6,  oP 3 (a b c),  tP 2 (a c),  hP 2 (a c),  cP 1 (a)
   inline int TestLatticeTypeDimensions() {
      struct Case {
         std::string label;
         size_t expectedRank;
         int kind;      // 0 aP, 1 oP, 2 tP, 3 hP, 4 cP
      };
      const std::vector<Case> cases{
         { "aP  P a b c alpha beta gamma (random)", 6, 0 },
         { "oP  P a b c 90 90 90              ", 3, 1 },
         { "tP  P a a c 90 90 90              ", 2, 2 },
         { "hP  P a a c 90 90 120             ", 2, 3 },
         { "cP  P a a a 90 90 90              ", 1, 4 },
      };
      const int count = 50;
      int failures = 0;
      std::cout << ";   " << count << " cells of each type, edges 5 to 20, REDUCE NONE, not centered" << std::endl;
      for (size_t k = 0; k < cases.size(); ++k) {
         std::vector<LatticeCell> cells;
         for (int i = 0; i < count; ++i) {
            const double a = 5.0 + 15.0 * SharedRHrand().urand();
            const double b = 5.0 + 15.0 * SharedRHrand().urand();
            const double c = 5.0 + 15.0 * SharedRHrand().urand();
            LRL_Cell cell;
            if (cases[k].kind == 0) {
               const double al = 70.0 + 40.0 * SharedRHrand().urand();
               const double be = 70.0 + 40.0 * SharedRHrand().urand();
               const double ga = 70.0 + 40.0 * SharedRHrand().urand();
               cell = LRL_Cell(a, b, c, al, be, ga);
            }
            if (cases[k].kind == 1) cell = LRL_Cell(a, b, c, 90.0, 90.0, 90.0);
            if (cases[k].kind == 2) cell = LRL_Cell(a, a, c, 90.0, 90.0, 90.0);
            if (cases[k].kind == 3) cell = LRL_Cell(a, a, c, 90.0, 90.0, 120.0);
            if (cases[k].kind == 4) cell = LRL_Cell(a, a, a, 90.0, 90.0, 90.0);
            if (!cell.IsValid()) {
               --i;
               continue;
            }
            cells.push_back(LatticeCell(G6(cell), "P", "TEST"));
         }
         const SVDResult r = ComputeSVD(RowsFromInputCells(cells, "NONE", false));
         const size_t rank = NumericalRank(r.values, 1.0E-8);
         const bool ok = rank == cases[k].expectedRank;
         std::cout << ";   " << ((ok) ? "PASS  " : "FAIL  ") << cases[k].label << "  nonzero " << rank
            << ", expected " << cases[k].expectedRank << std::endl;
         std::cout << ";         singular values" << FormatValues(r.values) << std::endl;
         if (!ok) ++failures;
      }
      return failures;
   }

   struct TestEntry {
      std::string title;
      std::function<int()> run;
   };

   inline std::vector<TestEntry> MakeTestTable() {
      return {
         { "random matrices: orthonormal vectors, |A v| = w, sorted, sum w^2 = sum of squares", TestRandomMatrices },
         { "diagonal matrix", TestDiagonal },
         { "rank-one matrix", TestRankOne },
         { "CENTER: column means 0, independent of a constant offset", TestCentering },
         { "REDUCE SELLING and REDUCE NIGGLI give reduced rows", TestReduction },
         { "lattice types: the number of nonzero singular values is the dimension of the type", TestLatticeTypeDimensions },
      };
   }

   inline void ListTests(const std::vector<TestEntry>& tests) {
      std::cout << "; Available tests" << std::endl;
      for (size_t i = 0; i < tests.size(); ++i) {
         std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
      }
   }

   inline int RunSVDTests(const SVDControls& controls) {
      ShowProgramHeader("SVD -- TEST");
      const std::vector<TestEntry> tests = MakeTestTable();
      const int nTests = static_cast<int>(tests.size());
      std::cout << "; SVD self-tests" << std::endl;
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

} // namespace SVDTests

#endif // SVD_TESTS_H
