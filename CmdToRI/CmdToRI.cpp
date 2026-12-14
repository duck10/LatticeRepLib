#include <algorithm>
#include <cmath>
#include <functional>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "CmdToRIControls.h"
#include "HelpToRI.h"
#include "LRL_Cell.h"
#include "LRL_ReadLatticeData.h"
#include "MatS6.h"
#include "ProgramSetup.h"
#include "RI.h"
#include "S6.h"

// ---------------------------------------------------------------------------
// Self-tests (control TEST)
// ---------------------------------------------------------------------------

namespace {
   const double testTolerance = 1.0E-6;
   const int randomCellCount = 1000;

   // printed before each test heading and before the summary
   void PrintTestSeparator() {
      std::cout << ";" << std::endl;
      std::cout << "; ==============================================================================" << std::endl;
   }

   struct Vec3 {
      double x;
      double y;
      double z;
   };

   double Dot(const Vec3& u, const Vec3& v) {
      return u.x * v.x + u.y * v.y + u.z * v.z;
   }

   // S6 = (b.c, a.c, a.b, a.d, b.d, c.d) for a,b,c = v1,v2,v3 and d = -(a+b+c)
   S6 S6FromVectors(const Vec3& v1, const Vec3& v2, const Vec3& v3) {
      const Vec3 v0{ -v1.x - v2.x - v3.x, -v1.y - v2.y - v3.y, -v1.z - v2.z - v3.z };
      return S6(Dot(v2, v3), Dot(v1, v3), Dot(v1, v2), Dot(v1, v0), Dot(v2, v0), Dot(v3, v0));
   }

   // reduced S6 from conorms p23 p13 p12 p01 p02 p03 (S6 = -conorms)
   S6 S6FromConorms(const double p23, const double p13, const double p12,
      const double p01, const double p02, const double p03) {
      return S6(-p23, -p13, -p12, -p01, -p02, -p03);
   }

   double Distance(const RI& r1, const RI& r2) {
      return (r1 - r2).norm();
   }

   bool ReportCheck(const std::string& label, const RI& computed, const RI& expected) {
      const double d = Distance(computed, expected);
      const bool pass = d < 1.0E-3;
      std::cout << ";   " << ((pass) ? "PASS  " : "FAIL  ") << label << std::endl;
      std::cout << ";      computed " << computed << std::endl;
      std::cout << ";      expected " << expected << std::endl;
      return pass;
   }

   // Kurlin arXiv:2201.10543, Example 5.4: orthorhombic lattices with
   // explicitly stated root invariants
   int TestKurlinExamples() {
      int failures = 0;

      {  // oP: RI = (a, b, c)
         const double a = 1.0, b = 2.0, c = 3.0;
         const RI computed(S6FromVectors({ a, 0, 0 }, { 0, b, 0 }, { 0, 0, c }));
         const RI expected(0.0, 0.0, 0.0, a, b, c);
         if (!ReportCheck("oP a,b,c = 1,2,3  (V5)", computed, expected)) ++failures;
      }
      {  // oS: RI = {(a*sqrt2, a*sqrt2, sqrt(b^2-a^2)) sorted, c}
         const double a = 1.0, b = 2.0, c = 3.0;
         const RI computed(S6FromVectors({ 2.0 * a, 0, 0 }, { -a, b, 0 }, { 0, 0, c }));
         std::vector<double> t{ a * std::sqrt(2.0), a * std::sqrt(2.0), std::sqrt(b * b - a * a) };
         std::sort(t.begin(), t.end());
         const RI expected(0.0, 0.0, t[0], t[1], t[2], c);
         if (!ReportCheck("oS a,b,c = 1,2,3  (V4)", computed, expected)) ++failures;
      }
      {  // oF, b < a*sqrt2: RI = RF = (sqrt(b^2-a^2) a a / sqrt(c^2-a^2) a a)
         const double a = 1.0, b = 1.2, c = 1.5;
         const RI computed(S6FromVectors({ a, b, 0 }, { a, -b, 0 }, { -a, 0, c }));
         const RI expected(std::sqrt(b * b - a * a), a, a, std::sqrt(c * c - a * a), a, a);
         if (!ReportCheck("oF a,b,c = 1,1.2,1.5  (V1, with ties)", computed, expected)) ++failures;
      }
      {  // oI, a^2+b^2 >= c^2: RI = RF, both rows equal
         const double a = 1.0, b = 1.2, c = 1.4;
         const RI computed(S6FromVectors({ a, b, -c }, { a, -b, c }, { -a, b, c }));
         const double r1 = std::sqrt(a * a + b * b - c * c);
         const double r2 = std::sqrt(a * a - b * b + c * c);
         const double r3 = std::sqrt(-a * a + b * b + c * c);
         const RI expected(r1, r2, r3, r1, r2, r3);
         if (!ReportCheck("oI a,b,c = 1,1.2,1.4  (V1)", computed, expected)) ++failures;
      }
      return failures;
   }

   // Kurlin Lemmas 4.2-4.5: a lattice of type V2-V5 has several obtuse
   // superbases; all must give the same RI
   int TestAlternativeSuperbases() {
      int failures = 0;
      if (!ReportCheck("V2  B1 (0,1,3,5,2,4) vs B2 (p13 <-> p03)",
         RI(S6FromConorms(0, 1, 3, 5, 2, 4)), RI(S6FromConorms(0, 4, 3, 5, 2, 1)))) ++failures;
      if (!ReportCheck("V3  B1 (0,1,3,0,2,4) vs B3 (p13 <-> p12)",
         RI(S6FromConorms(0, 1, 3, 0, 2, 4)), RI(S6FromConorms(0, 3, 1, 0, 2, 4)))) ++failures;
      if (!ReportCheck("V4  B1 (0,0,1,2,3,5) vs B4",
         RI(S6FromConorms(0, 0, 1, 2, 3, 5)), RI(S6FromConorms(0, 0, 2, 3, 1, 5)))) ++failures;
      if (!ReportCheck("V5  odd (0,0,0,1,4,9) vs even superbase",
         RI(S6FromConorms(0, 0, 0, 1, 4, 9)), RI(S6FromConorms(0, 0, 1, 0, 9, 4)))) ++failures;
      return failures;
   }

   bool IsPermutationOfRoots(const RI& ri, const S6& reduced, const std::vector<MatS6>& refl) {
      S6 roots;
      for (size_t i = 0; i < 6; ++i) {
         roots[i] = std::sqrt(std::max(0.0, -reduced[i]));
      }
      for (size_t k = 0; k < refl.size(); ++k) {
         const S6 p = refl[k] * roots;
         double sum = 0.0;
         for (size_t i = 0; i < 6; ++i) {
            sum += (p[i] - ri[i]) * (p[i] - ri[i]);
         }
         if (std::sqrt(sum) < testTolerance) return true;
      }
      return false;
   }

   bool IsFinite(const RI& ri) {
      for (size_t i = 0; i < 6; ++i) {
         if (!std::isfinite(ri[i])) return false;
      }
      return true;
   }

   // random general (V1) cells: the RI must be a valid root form of the cell
   // and must not change under any of the 24 relabelings
   int TestRandomCells() {
      const std::vector<MatS6> refl = MatS6::GetReflections();
      int nonFinite = 0;
      int notValid = 0;
      int notInvariant = 0;
      for (int n = 0; n < randomCellCount; ++n) {
         const S6 reduced = S6::randDeloneReduced();
         const RI r0(reduced);
         if (!IsFinite(r0)) {
            ++nonFinite;
            continue;
         }
         if (!IsPermutationOfRoots(r0, reduced, refl)) ++notValid;
         for (size_t k = 0; k < refl.size(); ++k) {
            if (Distance(RI(refl[k] * reduced), r0) > testTolerance) {
               ++notInvariant;
               break;
            }
         }
      }
      const int failures = nonFinite + notValid + notInvariant;
      std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ")
         << "non-finite " << nonFinite
         << ", not a root form of the cell " << notValid
         << ", changed by relabeling " << notInvariant << std::endl;
      return failures;
   }

   // information only: the same lattice approached from the two sides of a
   // V1/V2 boundary. The RI differs by a finite amount (a property of
   // Kurlin's definition, not an error).
   int ShowBoundaryExample() {
      const double epsList[3] = { 1.0E-2, 1.0E-4, 1.0E-6 };
      for (int k = 0; k < 3; ++k) {
         const double e = epsList[k];
         const RI r1(S6(-e, -1, -3, -5, -2, -4));
         const RI r2(S6(e, -1, -3, -5, -2, -4));
         std::cout << ";   eps " << e << std::endl;
         std::cout << ";      S6 (-eps,-1,-3,-5,-2,-4)  RI " << r1 << std::endl;
         std::cout << ";      S6 (+eps,-1,-3,-5,-2,-4)  RI " << r2 << std::endl;
         std::cout << ";      RI difference " << Distance(r1, r2) << std::endl;
      }
      return 0;
   }

   // information only: a straight path in S6 through a V1/V2 boundary,
   // S6(t) = (t, -1, -3, -5, -2, -4). The S6 path is continuous; the RI
   // shows a square-root cusp approaching t = 0 and a finite jump between
   // the t < 0 side and t = 0 (the t > 0 side joins t = 0 continuously).
   int ShowBoundaryPath() {
      std::cout << ";      t = 0 is the V2 lattice; t < 0 and t > 0 are V1 cells of nearby lattices" << std::endl;
      const std::vector<double> ts{ -0.05, -0.02, -0.01, -0.001, -0.0001, 0.0, 0.0001, 0.001, 0.01, 0.02, 0.05 };
      RI previous;
      double previousT = 0.0;
      for (size_t i = 0; i < ts.size(); ++i) {
         const double t = ts[i];
         const RI r(S6(t, -1, -3, -5, -2, -4));
         std::cout << ";   t " << std::setw(8) << t << "  RI " << r;
         if (i > 0) {
            std::cout << "  step: S6 " << std::setw(7) << std::abs(t - previousT)
               << "  RI " << std::setw(7) << Distance(r, previous);
         }
         std::cout << std::endl;
         previous = r;
         previousT = t;
      }
      std::cout << ";   the S6 steps are all small; the RI step into t = 0 from the left includes" << std::endl;
      std::cout << ";   the ~0.45 jump, while the steps on the right shrink toward 0" << std::endl;
      return 0;
   }

   // information only: real unit cells. An orthorhombic P cell 10 11 12 and
   // copies with the angles changed by only 0.01 degrees. The cells are
   // practically identical (S6 distance ~0.1 A^2), but their RIs can differ by
   // amounts comparable to the cell edges.
   // Bright, Cooper and Kurlin (arXiv:2109.11538, Definition 7.1) root metric:
   // the Euclidean distance minimized over the 24 relabelings
   double RootMetric(const RI& r1, const RI& r2, const std::vector<MatS6>& refl) {
      const S6 s2(r2[0], r2[1], r2[2], r2[3], r2[4], r2[5]);
      double best = Distance(r1, r2);
      for (size_t k = 0; k < refl.size(); ++k) {
         const S6 p = refl[k] * s2;
         const RI rp(p[0], p[1], p[2], p[3], p[4], p[5]);
         best = std::min(best, Distance(r1, rp));
      }
      return best;
   }

   int ShowPerturbedOrthorhombic() {
      const std::vector<MatS6> refl = MatS6::GetReflections();
      const std::vector<std::string> cells{
         "10 11 12 90 90 90",
         "10 11 12 90 90 90.01",
         "10 11 12 90 90 89.99",
         "10 11 12 90.01 90.01 90.01",
         "10 11 12 89.99 89.99 89.99" };
      for (size_t i = 0; i < cells.size(); ++i) {
         const LRL_Cell cell(cells[i]);
         std::cout << ";   P " << std::left << std::setw(28) << cells[i] << std::right
            << " RI " << RI(cell) << std::endl;
      }
      std::cout << ";   pair of cells" << std::setw(52) << "S6 dist (A^2)" << std::setw(18) << "RI dist (A)"
         << std::setw(18) << "root metric (A)" << std::endl;
      const size_t pairs[5][2] = { {0, 1}, {1, 2}, {0, 3}, {0, 4}, {3, 4} };
      for (size_t k = 0; k < 5; ++k) {
         const LRL_Cell c1(cells[pairs[k][0]]);
         const LRL_Cell c2(cells[pairs[k][1]]);
         const double dS6 = (S6(c1) - S6(c2)).norm();
         const double dRI = Distance(RI(c1), RI(c2));
         const double dRM = RootMetric(RI(c1), RI(c2), refl);
         std::cout << ";   " << std::left << std::setw(27) << cells[pairs[k][0]]
            << " vs " << std::setw(27) << cells[pairs[k][1]] << std::right
            << std::setw(10) << std::setprecision(4) << dS6
            << std::setw(18) << dRI << std::setw(18) << dRM << std::setprecision(6) << std::endl;
      }
      std::cout << ";   RI dist: Euclidean distance between the RI vectors (as used in Follow)" << std::endl;
      std::cout << ";   root metric: minimum over the 24 relabelings (Bright, Cooper and Kurlin," << std::endl;
      std::cout << ";      arXiv:2109.11538, Definition 7.1)" << std::endl;
      std::cout << ";   changes of 0.01 degrees move the S6 vector very little; the RI can move by" << std::endl;
      std::cout << ";   many A, and for the 89.99 cells even the root metric is about 14 A, because" << std::endl;
      std::cout << ";   their obtuse superbase is close to an even superbase of the oP lattice," << std::endl;
      std::cout << ";   not to the odd one used for its RI (Kurlin arXiv:2201.10543, Lemma 4.5)" << std::endl;
      return 0;
   }

   // One entry per test. To add a test, write a function that returns its
   // number of failures (0 for an information-only test) and add a line here.
   struct TestEntry {
      std::string title;
      std::function<int()> run;
   };

   std::vector<TestEntry> MakeTestTable() {
      return {
         { "Kurlin arXiv:2201.10543 Example 5.4 (orthorhombic lattices)", TestKurlinExamples },
         { "alternative obtuse superbases of one lattice (Kurlin arXiv:2201.10543 Lemmas 4.2-4.5)", TestAlternativeSuperbases },
         { std::to_string(randomCellCount) + " random Selling-reduced cells", TestRandomCells },
         { "(information) cells on the two sides of a V1/V2 boundary", ShowBoundaryExample },
         { "(information) path through a V1/V2 boundary, S6(t) = (t,-1,-3,-5,-2,-4)", ShowBoundaryPath },
         { "(information) orthorhombic P 10 11 12 with angles changed by 0.01 degrees", ShowPerturbedOrthorhombic },
      };
   }

   void ListTests(const std::vector<TestEntry>& tests) {
      std::cout << "; Available tests" << std::endl;
      for (size_t i = 0; i < tests.size(); ++i) {
         std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
      }
   }

   int RunTests(const CmdToRiControls& controls) {
      const std::vector<TestEntry> tests = MakeTestTable();
      const int nTests = static_cast<int>(tests.size());
      std::cout << "; CmdToRI self-tests" << std::endl;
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
} // namespace

int main() {
   std::cout << "; To RI (Root Invariant per V.Kurlin)" << std::endl;

   try {
      CmdToRiControls controls;
      const BasicProgramInput<CmdToRiControls> dc_setup("CmdToRi", controls);

      if (controls.shouldShowHelp()) {
         ShowToRIHelp();
         return 0;
      }

      if (controls.getShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         RunTests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      for (const auto& input : dc_setup.getInputList()) {
         std::cout << "RI " << RI(input.getCell()) << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
