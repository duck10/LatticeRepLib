#ifndef CMD_CMPLX_TESTS_H
#define CMD_CMPLX_TESTS_H

// CmdCmplxTests.h -- the self-tests run by the TEST control, and their
// runner. The tests are listed in one table (MakeTestTable); the runner
// prints the separators and headings and totals the failures.

#include <cmath>
#include <complex>
#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "CmdCmplxControls.h"
#include "LRL_Cell.h"
#include "S6.h"
#include "ProgramHeader.h"

namespace CmdCmplxTests {

   const double testTolerance = 1.0E-8;

   inline void PrintTestSeparator() {
      std::cout << ";" << std::endl;
      std::cout << "; ==============================================================================" << std::endl;
   }

   inline bool Close(const std::complex<double>& z1, const std::complex<double>& z2) {
      return std::abs(z1 - z2) <= testTolerance * std::max(1.0, std::abs(z1));
   }

   // the vectors of the original CmdCmplx: zero vectors, edges of the valid
   // region, all-positive S6 (imaginary lengths) and valid lattices
   inline std::vector<S6> ReferenceVectors() {
      return {
         S6(0.0001, 0.0001, 0, 200, 0, 100),
         S6(0, 0, 0, 200, 0, 100),
         S6(0, 0, 0, 100, 100, 100),
         S6(0, 0, 0, 0, 100, 100),
         S6(0, 0, 0, 0, 0, 100),
         S6(0, 0, 0, 0, 0, 0),
         S6(100, 100, 100, -1, 0, 0),
         S6(100, 100, 100, 1, 0, 0),
         S6(100, 100, 100, 0, 0, 0),
         S6(-100, -100, -100, 0, 0, 0),
         S6(-100, -100, -100, 0.01, 0, 0),
         S6(-100, -100, -100, 1, 0, 0),
         S6(-100, -100, -100, -30, -20, -10),
         S6(100, 100, 100, 30, 20, 10),
      };
   }

   // squared lengths of opposite signs
   inline std::vector<S6> MixedSignVectors() {
      return {
         S6(10, -50, -50, -50, 200, -50),   // a^2 > 0, b^2 < 0, c^2 > 0
         S6(-50, -50, 30, -40, 10, 120),    // a^2 > 0, b^2 > 0, c^2 < 0
         S6(20, -80, -10, -10, 10, -10),    // a^2 > 0, b^2 < 0, c^2 > 0
      };
   }

   inline int ShowReferenceVectors() {
      const std::vector<S6> vs = ReferenceVectors();
      for (size_t i = 0; i < vs.size(); ++i) {
         OutputComplexCell(vs[i]);
      }
      return 0;
   }

   // negating S6 negates every squared length: each edge is multiplied by i
   // and every angle is unchanged
   inline int TestNegation() {
      const int nCells = 200;
      int failures = 0;
      const std::complex<double> i(0.0, 1.0);
      for (int n = 0; n < nCells; ++n) {
         const S6 s = S6::randDeloneReduced();
         const ComplexCell c1 = MakeComplexCell(s);
         const ComplexCell c2 = MakeComplexCell(-s);
         bool ok = true;
         for (size_t k = 0; k < 3; ++k) {
            if (!Close(c2.length[k], i * c1.length[k])) ok = false;
            if (!Close(c2.angle[k], c1.angle[k])) ok = false;
         }
         if (!ok) ++failures;
      }
      std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nCells
         << " random valid S6 and their negatives, failures " << failures << std::endl;
      return failures;
   }

   // for a valid lattice the complex cell is real and equals LRL_Cell's cell
   inline int TestValidLattices() {
      const int nCells = 200;
      int failures = 0;
      for (int n = 0; n < nCells; ++n) {
         const S6 s = S6::randDeloneReduced();
         const ComplexCell cc = MakeComplexCell(s);
         const LRL_Cell cell(s);
         bool ok = true;
         for (size_t k = 0; k < 3; ++k) {
            if (!Close(cc.length[k], std::complex<double>(cell[k], 0.0))) ok = false;
            if (!Close(cc.angle[k], std::complex<double>(cell[k + 3] * 180.0 / pi, 0.0))) ok = false;
         }
         if (!ok) ++failures;
      }
      std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nCells
         << " random valid S6: real, and equal to LRL_Cell, failures " << failures << std::endl;
      return failures;
   }

   // rebuilding S6 from the complex cell must return the input vector:
   // b.c = b c cos(alpha), a.c = a c cos(beta), a.b = a b cos(gamma),
   // and a.d = -(a^2 + a.b + a.c), etc.
   inline int TestRoundTrip() {
      std::vector<S6> vs = ReferenceVectors();
      const std::vector<S6> mixed = MixedSignVectors();
      vs.insert(vs.end(), mixed.begin(), mixed.end());
      int failures = 0;
      int tested = 0;
      for (size_t n = 0; n < vs.size(); ++n) {
         const S6& s = vs[n];
         const ComplexCell c = MakeComplexCell(s);
         if (c.length[0] == 0.0 || c.length[1] == 0.0 || c.length[2] == 0.0) continue; // zero-length convention
         ++tested;
         const std::complex<double> a = c.length[0], b = c.length[1], cc = c.length[2];
         const std::complex<double> bc = b * cc * std::cos(c.angle[0] * pi / 180.0);
         const std::complex<double> ac = a * cc * std::cos(c.angle[1] * pi / 180.0);
         const std::complex<double> ab = a * b * std::cos(c.angle[2] * pi / 180.0);
         const std::complex<double> ad = -(a * a + ab + ac);
         const std::complex<double> bd = -(b * b + ab + bc);
         const std::complex<double> cd = -(cc * cc + ac + bc);
         const std::complex<double> rebuilt[6] = { bc, ac, ab, ad, bd, cd };
         bool ok = true;
         for (size_t k = 0; k < 6; ++k) {
            if (std::abs(rebuilt[k] - s[k]) > 1.0E-6 * std::max(1.0, std::abs(s[k]))) ok = false;
         }
         if (!ok) {
            std::cout << ";      FAIL  " << s << std::endl;
            ++failures;
         }
      }
      std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << tested
         << " vectors rebuilt from their complex cells, failures " << failures << std::endl;
      return failures;
   }

   // squared lengths of opposite signs give at least one angle that is
   // neither real nor purely imaginary
   inline int TestMixedSigns() {
      const std::vector<S6> vs = MixedSignVectors();
      int failures = 0;
      for (size_t n = 0; n < vs.size(); ++n) {
         OutputComplexCell(vs[n]);
         const ComplexCell c = MakeComplexCell(vs[n]);
         bool complexAngle = false;
         for (size_t k = 0; k < 3; ++k) {
            if (std::abs(c.angle[k].imag()) > testTolerance && std::abs(c.angle[k].real()) > testTolerance) {
               complexAngle = true;
            }
         }
         const bool hasZeroEdge = (c.length[0] == 0.0 || c.length[1] == 0.0 || c.length[2] == 0.0);
         if (!complexAngle && !hasZeroEdge) {
            std::cout << ";   FAIL  no complex angle" << std::endl;
            ++failures;
         }
      }
      std::cout << ";   " << ((failures == 0) ? "PASS" : "FAIL") << "  mixed signs give complex angles" << std::endl;
      return failures;
   }

   // an angle that involves a zero-length edge is reported as 90 degrees
   inline int TestZeroLengthConvention() {
      const std::vector<S6> vs{
         S6(0, 0, 0, 0, 0, 100),
         S6(0, 0, 0, 0, 100, 100),
         S6(0, 0, 0, 0, 0, 0),
      };
      int failures = 0;
      for (size_t n = 0; n < vs.size(); ++n) {
         const ComplexCell c = MakeComplexCell(vs[n]);
         const bool zero[3] = { c.length[0] == 0.0, c.length[1] == 0.0, c.length[2] == 0.0 };
         const bool involves[3] = { zero[1] || zero[2], zero[0] || zero[2], zero[0] || zero[1] };
         bool ok = true;
         for (size_t k = 0; k < 3; ++k) {
            if (involves[k] && !Close(c.angle[k], std::complex<double>(90.0, 0.0))) ok = false;
         }
         std::cout << ";   " << ((ok) ? "PASS  " : "FAIL  ") << vs[n] << std::endl;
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
         { "(information) the reference vectors of the original CmdCmplx", ShowReferenceVectors },
         { "negating S6 multiplies each edge by i and leaves the angles unchanged", TestNegation },
         { "valid lattices give real values equal to LRL_Cell", TestValidLattices },
         { "S6 rebuilt from the complex cell equals the input", TestRoundTrip },
         { "squared lengths of mixed sign give complex angles", TestMixedSigns },
         { "angles involving a zero-length edge are reported as 90 degrees", TestZeroLengthConvention },
      };
   }

   inline void ListTests(const std::vector<TestEntry>& tests) {
      std::cout << "; Available tests" << std::endl;
      for (size_t i = 0; i < tests.size(); ++i) {
         std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
      }
   }

   inline int RunCmdCmplxTests(const CmdCmplxControls& controls) {
      ShowProgramHeader("CmdCmplx -- TEST");
      const std::vector<TestEntry> tests = MakeTestTable();
      const int nTests = static_cast<int>(tests.size());
      std::cout << "; CmdCmplx self-tests" << std::endl;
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

} // namespace CmdCmplxTests

#endif // CMD_CMPLX_TESTS_H
