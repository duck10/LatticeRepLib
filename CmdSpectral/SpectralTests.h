#ifndef SPECTRAL_TESTS_H
#define SPECTRAL_TESTS_H

// SpectralTests.h (2026-12-16) -- self-tests for CmdSpectral (control TEST).
//
// Every test runs with the settings built from the controls (POINTS, VECTORS,
// BLUR, BASEWIDTH, TAPER, WIDTHCUT, ALGORITHM, SPECTRUM, SCALE, TESTCOUNT), so the
// tests can be repeated under any combination of controls. A test that is
// about one setting changes only that field, in its own copy of the
// settings.
//
// Pass/fail limits are stated relative to a reference pair computed in the
// same run with the same settings, so they hold for every ALGORITHM, including
// L2, whose values have units.
//
// TEST 1 is driven by a table of cell pairs (FlexibleTestRunner style): to
// add a case, add a row. The other tests are rows of the test table at the
// bottom: to add one, write a function returning its number of failures
// (0 for an information-only test) and add a line.

#include "CmdSpectralControls.h"
#include "G6.h"
#include "InputHandler.h"
#include "LatticeCell.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "NCDist.h"
#include "S6.h"
#include "SpectralDistance.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "ProgramHeader.h"

namespace SpectralTesting {

   inline constexpr double zeroTolerance = 1.0E-6;  // "same lattice": D below this times the reference D

   // what every test receives: copyable, built from the const controls
   struct TestContext {
      SpectralSettings settings;
      int testCount = 1000;
   };

   inline void PrintSeparator() {
      std::cout << ";" << std::endl;
      std::cout << "; ==============================================================================" << std::endl;
   }

   inline std::string PassFail(const bool pass) {
      return (pass) ? "PASS  " : "FAIL  ";
   }

   inline LatticeCell Parse(const std::string& line) {
      return InputHandler::processSingleLatticeInput(line);
   }

   inline double D(const LatticeCell& a, const LatticeCell& b, const SpectralSettings& s) {
      return CompareCells(a, b, s).Selected(s.algorithm);
   }

   // the same cell with a lengthened by 10 percent: a clearly different lattice
   inline LatticeCell Stretched(const LatticeCell& c) {
      G6 g(LatticeConverter::MakePrimitiveCell(c.getLatticeType(), c.getCell()));
      g[0] *= 1.21;
      g[4] *= 1.1;
      g[5] *= 1.1;
      return LatticeCell(g, "P");
   }

   // NaN if either cell cannot be Niggli-reduced
   inline double NCDistBetween(const LatticeCell& a, const LatticeCell& b) {
      G6 g1;
      G6 g2;
      if (!NiggliReducedForNCDist(a, g1) || !NiggliReducedForNCDist(b, g2)) {
         return std::nan("");
      }
      return NCDist(g1.data(), g2.data());
   }

   // ---------------------------------------------------------------------------
   // TEST 1: table of cell pairs
   // ---------------------------------------------------------------------------

   enum class Expect {
      Zero,    // D(a,b) <= zeroTolerance * D(refA,refB)
      Below,   // D(a,b) <= factor * D(refA,refB)
      Above    // D(a,b) >= factor * D(refA,refB)
   };

   enum class Override {
      None,       // the settings from the controls
      ScaleOn,    // SCALE VOLUME
      ScaleOff    // SCALE NONE
   };

   struct PairCase {
      std::string label;
      std::string cellA;
      std::string cellB;
      Expect expect;
      double factor;
      std::string refA;   // empty: reference is cellA against cellA lengthened by 10%
      std::string refB;
      Override override_;
   };

   inline std::vector<PairCase> MakePairCases() {
      const std::string tet = "P 10 10 12 90 90 90";
      return {
         { "F cubic vs its primitive rhombohedral cell",
           "F 10 10 10 90 90 90",
           "P 7.071067811865475 7.071067811865475 7.071067811865475 60 60 60",
           Expect::Zero, 0.0, "", "", Override::None },
         { "I orthorhombic vs its primitive cell",
           "I 10 11 12 90 90 90",
           "P 9.5524865872714 9.5524865872714 9.5524865872714 116.87559405326958 109.69336925620408 102.17855238545825",
           Expect::Zero, 0.0, "", "", Override::None },
         { "R hexagonal axes vs rhombohedral axes",
           "R 10 10 20 90 90 120",
           "P 8.819171036881968 8.819171036881968 8.819171036881968 69.07516757236168 69.07516757236168 69.07516757236168",
           Expect::Zero, 0.0, "", "", Override::None },
         { "triclinic cell vs the same cell with axes permuted",
           "P 10 11 12 85 95 100",
           "P 12 10 11 100 85 95",
           Expect::Zero, 0.0, "", "", Override::None },
         { "line splitting, t = 1E-4 vs t = 1E-2 (D in proportion to t)",
           tet, "P 10 10.0001 12 90 90 90",
           Expect::Below, 0.05, tet, "P 10 10.01 12 90 90 90", Override::None },
         { "index-2 superlattice (a doubled) vs a 0.1% distortion",
           "P 10 11 12 90 90 90", "P 20 11 12 90 90 90",
           Expect::Above, 2.0, "P 10 11 12 90 90 90", "P 10 11.011 12 90 90 90", Override::None },
         { "index-2 superlattice, SCALE VOLUME, vs a 0.1% distortion",
           "P 10 11 12 90 90 90", "P 20 11 12 90 90 90",
           Expect::Above, 2.0, "P 10 11 12 90 90 90", "P 10 11.011 12 90 90 90", Override::ScaleOn },
         { "cell doubled in size, SCALE VOLUME (shape only)",
           "P 10 11 12 85 95 100", "P 20 22 24 85 95 100",
           Expect::Zero, 0.0, "", "", Override::ScaleOn },
         { "cell doubled in size, SCALE NONE, vs a 0.1% distortion",
           "P 10 11 12 85 95 100", "P 20 22 24 85 95 100",
           Expect::Above, 2.0, "P 10 11 12 85 95 100", "P 10 11.011 12 85 95 100", Override::ScaleOff },
      };
   }

   inline SpectralSettings ApplyOverride(const SpectralSettings& base, const Override o) {
      SpectralSettings s = base;
      if (o == Override::ScaleOn) s.scaleToUnitVolume = true;
      if (o == Override::ScaleOff) s.scaleToUnitVolume = false;
      return s;
   }

   inline std::string ExpectText(const Expect e, const double factor) {
      std::ostringstream os;
      if (e == Expect::Zero) os << "D <= " << zeroTolerance << " x reference";
      if (e == Expect::Below) os << "D <= " << factor << " x reference";
      if (e == Expect::Above) os << "D >= " << factor << " x reference";
      return os.str();
   }

   inline int TestPairTable(const TestContext& ctx) {
      int failures = 0;
      const std::vector<PairCase> cases = MakePairCases();
      for (const PairCase& c : cases) {
         const SpectralSettings s = ApplyOverride(ctx.settings, c.override_);
         const LatticeCell a = Parse(c.cellA);
         const LatticeCell b = Parse(c.cellB);
         const double d = D(a, b, s);
         const double dRef = (c.refA.empty()) ? D(a, Stretched(a), s) : D(Parse(c.refA), Parse(c.refB), s);
         bool pass = false;
         if (c.expect == Expect::Zero) pass = d <= zeroTolerance * dRef;
         if (c.expect == Expect::Below) pass = d <= c.factor * dRef;
         if (c.expect == Expect::Above) pass = d >= c.factor * dRef;
         if (!pass) ++failures;
         std::cout << ";   " << PassFail(pass) << c.label << std::endl;
         std::cout << ";      " << c.cellA << "  vs  " << c.cellB << std::endl;
         std::cout << ";      D " << std::setprecision(4) << d << "   reference D " << dRef
            << "   ratio " << ((dRef > 0.0) ? d / dRef : 0.0)
            << "   expected " << ExpectText(c.expect, c.factor) << std::setprecision(6) << std::endl;
      }
      return failures;
   }

   // ---------------------------------------------------------------------------
   // TEST 2: random cells under random unimodular transformations
   // ---------------------------------------------------------------------------

   struct IntMatrix3 {
      int m[3][3];
   };

   inline IntMatrix3 Identity3() {
      IntMatrix3 r{ { {1, 0, 0}, {0, 1, 0}, {0, 0, 1} } };
      return r;
   }

   inline IntMatrix3 Multiply(const IntMatrix3& a, const IntMatrix3& b) {
      IntMatrix3 r{};
      for (int i = 0; i < 3; ++i) {
         for (int j = 0; j < 3; ++j) {
            int sum = 0;
            for (int k = 0; k < 3; ++k) sum += a.m[i][k] * b.m[k][j];
            r.m[i][j] = sum;
         }
      }
      return r;
   }

   // product of random elementary shears (row i += sign * row j): det = 1
   inline IntMatrix3 RandomUnimodular(const int nShears, std::mt19937& rng) {
      std::uniform_int_distribution<int> pick3(0, 2);
      std::uniform_int_distribution<int> pick2(0, 1);
      IntMatrix3 u = Identity3();
      for (int n = 0; n < nShears; ++n) {
         const int i = pick3(rng);
         const int j = (i + 1 + pick2(rng)) % 3;
         IntMatrix3 e = Identity3();
         e.m[i][j] = (pick2(rng) == 0) ? -1 : 1;
         u = Multiply(e, u);
      }
      return u;
   }

   // G' = U G U^T for the 3x3 metric written as G6
   inline G6 TransformG6(const G6& g, const IntMatrix3& u) {
      const double gm[3][3] = {
         { g[0], 0.5 * g[5], 0.5 * g[4] },
         { 0.5 * g[5], g[1], 0.5 * g[3] },
         { 0.5 * g[4], 0.5 * g[3], g[2] } };
      double r[3][3];
      for (int i = 0; i < 3; ++i) {
         for (int j = 0; j < 3; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k) {
               for (int l = 0; l < 3; ++l) {
                  sum += static_cast<double>(u.m[i][k]) * gm[k][l] * static_cast<double>(u.m[j][l]);
               }
            }
            r[i][j] = sum;
         }
      }
      G6 out;
      out[0] = r[0][0];
      out[1] = r[1][1];
      out[2] = r[2][2];
      out[3] = 2.0 * r[1][2];
      out[4] = 2.0 * r[0][2];
      out[5] = 2.0 * r[0][1];
      return out;
   }

   inline int TestUnimodular(const TestContext& ctx) {
      const int n = std::max(1, ctx.testCount / 10);
      std::mt19937 rng(19195);
      int failures = 0;
      double worst = 0.0;
      for (int k = 0; k < n; ++k) {
         const G6 g(S6::randDeloneReduced());
         const LatticeCell a(g, "P");
         const LatticeCell b(TransformG6(g, RandomUnimodular(3 + k % 5, rng)), "P");
         const double d = D(a, b, ctx.settings);
         const double dRef = D(a, Stretched(a), ctx.settings);
         const double ratio = (dRef > 0.0) ? d / dRef : 1.0;
         worst = std::max(worst, ratio);
         if (!(ratio <= zeroTolerance)) ++failures;
      }
      std::cout << ";   " << PassFail(failures == 0) << n << " random cells, each against a random"
         << " unimodular transform of itself" << std::endl;
      std::cout << ";      failures " << failures << ",  largest D / reference D "
         << std::setprecision(3) << worst << std::setprecision(6)
         << "  (limit " << zeroTolerance << ")" << std::endl;
      return failures;
   }

   // ---------------------------------------------------------------------------
   // TEST 3: symmetry D(a,b) = D(b,a); triangle inequality (information)
   // ---------------------------------------------------------------------------

   inline int TestSymmetry(const TestContext& ctx) {
      const int n = std::max(1, ctx.testCount / 10);
      int asymmetric = 0;
      int triangleViolations = 0;
      double worstTriangle = 0.0;
      for (int k = 0; k < n; ++k) {
         const LatticeCell a(G6(S6::rand()), "P");
         const LatticeCell b(G6(S6::rand()), "P");
         const LatticeCell c(G6(S6::rand()), "P");
         const double dab = D(a, b, ctx.settings);
         const double dba = D(b, a, ctx.settings);
         if (std::fabs(dab - dba) > 1.0E-9 * std::max(1.0, dab)) ++asymmetric;
         const double dbc = D(b, c, ctx.settings);
         const double dac = D(a, c, ctx.settings);
         const double excess = dac - (dab + dbc);
         if (excess > 1.0E-12) {
            ++triangleViolations;
            worstTriangle = std::max(worstTriangle, excess / dac);
         }
      }
      std::cout << ";   " << PassFail(asymmetric == 0) << n << " random pairs: D(a,b) = D(b,a);  asymmetric "
         << asymmetric << std::endl;
      std::cout << ";      (information) triangle inequality D(a,c) <= D(a,b) + D(b,c): "
         << triangleViolations << " violations in " << n << " triples";
      if (triangleViolations > 0) {
         std::cout << ", worst excess " << std::setprecision(3) << 100.0 * worstTriangle
            << std::setprecision(6) << "% of D(a,c)";
      }
      std::cout << std::endl;
      std::cout << ";      CUMULATIVE and L2 obey it exactly only when all three pairs share one q_max;" << std::endl;
      std::cout << ";      here q_max is set per pair, and RELATIVE and COSINE are not metrics" << std::endl;
      return asymmetric;
   }

   // ---------------------------------------------------------------------------
   // TEST 4: line splitting, tetragonal 10 10 12 against orthorhombic 10 10+t 12
   // ---------------------------------------------------------------------------

   inline int TestLineSplitting(const TestContext& ctx) {
      const LatticeCell tet = Parse("P 10 10 12 90 90 90");
      const std::vector<double> ts{ 1.0E-6, 1.0E-5, 1.0E-4, 1.0E-3, 1.0E-2 };
      std::vector<double> ds;
      std::cout << ";          t            D          D/t" << std::endl;
      for (const double t : ts) {
         G6 g(tet.getCell());
         g[1] = (10.0 + t) * (10.0 + t);
         const double d = D(tet, LatticeCell(g, "P"), ctx.settings);
         ds.push_back(d);
         std::cout << ";   " << std::setw(8) << t << std::setw(13) << std::setprecision(4) << d
            << std::setw(13) << d / t << std::setprecision(6) << std::endl;
      }
      bool increasing = true;
      for (size_t i = 1; i < ds.size(); ++i) {
         if (!(ds[i] > ds[i - 1])) increasing = false;
      }
      const bool shrinks = ds.front() < 1.0E-3 * ds.back();
      const bool pass = increasing && shrinks;
      std::cout << ";   " << PassFail(pass) << "D increases with t, and D(1E-6) < 1E-3 x D(1E-2)" << std::endl;
      return (pass) ? 0 : 1;
   }

   // ---------------------------------------------------------------------------
   // TEST 5: continuity through a Selling/Voronoi boundary
   // ---------------------------------------------------------------------------

   inline int TestBoundaryPath(const TestContext& ctx) {
      std::cout << ";   S6(t) = (t, -1, -3, -5, -2, -4) scaled by 10; t = 0 is on the boundary" << std::endl;
      const std::vector<double> ts{ -0.05, -0.02, -0.01, -0.001, -0.0001, 0.0, 0.0001, 0.001, 0.01, 0.02, 0.05 };
      std::vector<LatticeCell> cells;
      for (const double t : ts) {
         cells.emplace_back(G6(S6(10.0 * t, -10, -30, -50, -20, -40)), "P");
      }
      double worstRatio = 0.0;
      double farRatio = 0.0;
      std::cout << ";          t     S6 step   spectral step    ratio     NCDist step" << std::endl;
      for (size_t i = 1; i < ts.size(); ++i) {
         const double s6Step = 10.0 * std::fabs(ts[i] - ts[i - 1]);
         const double dStep = D(cells[i - 1], cells[i], ctx.settings);
         const double ratio = dStep / s6Step;
         worstRatio = std::max(worstRatio, ratio);
         if (i == 1 || i + 1 == ts.size()) farRatio = std::max(farRatio, ratio);
         std::cout << ";   " << std::setw(8) << ts[i] << std::setw(11) << s6Step
            << std::setw(14) << std::setprecision(4) << dStep
            << std::setw(12) << ratio
            << std::setw(14) << NCDistBetween(cells[i - 1], cells[i]) << std::setprecision(6) << std::endl;
      }
      const bool pass = worstRatio <= 10.0 * farRatio;
      std::cout << ";   " << PassFail(pass) << "no jump: largest (spectral step / S6 step) "
         << std::setprecision(4) << worstRatio << " <= 10 x its value far from the boundary ("
         << farRatio << ")" << std::setprecision(6) << std::endl;
      return (pass) ? 0 : 1;
   }

   // ---------------------------------------------------------------------------
   // TEST 6 (information): spectral D against NCDist for random pairs
   // ---------------------------------------------------------------------------

   struct RandomPair {
      double d;
      double nc;
      LatticeCell a;
      LatticeCell b;
   };

   inline bool LessByD(const RandomPair& x, const RandomPair& y) {
      return x.d < y.d;
   }

   inline bool LessByNC(const RandomPair& x, const RandomPair& y) {
      return x.nc < y.nc;
   }

   // Spearman rank correlation, ties ignored
   inline double RankCorrelation(std::vector<RandomPair> pairs) {
      const size_t n = pairs.size();
      if (n < 3) return 0.0;
      std::vector<double> rankD(n), rankNC(n);
      std::vector<std::pair<double, size_t>> byD, byNC;
      for (size_t i = 0; i < n; ++i) {
         byD.emplace_back(pairs[i].d, i);
         byNC.emplace_back(pairs[i].nc, i);
      }
      std::sort(byD.begin(), byD.end());
      std::sort(byNC.begin(), byNC.end());
      for (size_t r = 0; r < n; ++r) {
         rankD[byD[r].second] = static_cast<double>(r);
         rankNC[byNC[r].second] = static_cast<double>(r);
      }
      double sum = 0.0;
      for (size_t i = 0; i < n; ++i) {
         const double diff = rankD[i] - rankNC[i];
         sum += diff * diff;
      }
      const double dn = static_cast<double>(n);
      return 1.0 - 6.0 * sum / (dn * (dn * dn - 1.0));
   }

   inline int ShowRandomPairs(const TestContext& ctx) {
      const int n = ctx.testCount;
      std::vector<RandomPair> pairs;
      for (int k = 0; k < n; ++k) {
         const LatticeCell a(G6(S6::randDeloneReduced()), "P");
         const LatticeCell b(G6(S6::randDeloneReduced()), "P");
         pairs.push_back(RandomPair{ D(a, b, ctx.settings), NCDistBetween(a, b), a, b });
      }
      std::vector<RandomPair> byNC = pairs;
      std::sort(byNC.begin(), byNC.end(), LessByNC);
      const double medianNC = byNC[byNC.size() / 2].nc;

      std::vector<RandomPair> byD = pairs;
      std::sort(byD.begin(), byD.end(), LessByD);
      const size_t nLow = std::max(static_cast<size_t>(1), byD.size() / 20);
      size_t falseMatches = 0;
      for (size_t i = 0; i < nLow; ++i) {
         if (byD[i].nc > medianNC) ++falseMatches;
      }

      std::cout << ";   " << n << " random pairs of Selling-reduced cells" << std::endl;
      std::cout << ";   rank correlation (Spearman) of spectral D with NCDist "
         << std::setprecision(3) << RankCorrelation(pairs) << std::setprecision(6) << std::endl;
      std::cout << ";   possible false matches: of the " << nLow << " pairs with the smallest D (5%), "
         << falseMatches << " have NCDist above the median (" << std::setprecision(4) << medianNC << ")" << std::endl;
      std::cout << ";   the 5 pairs with the smallest spectral D:" << std::endl;
      for (size_t i = 0; i < std::min(static_cast<size_t>(5), byD.size()); ++i) {
         std::cout << ";      D " << std::setw(10) << byD[i].d << "  NCDist " << std::setw(10) << byD[i].nc << std::endl;
         std::cout << ";         P " << LRL_Cell_Degrees(byD[i].a.getCell()) << std::endl;
         std::cout << ";         P " << LRL_Cell_Degrees(byD[i].b.getCell()) << std::endl;
      }
      std::cout << std::setprecision(6);
      return 0;
   }

   // ---------------------------------------------------------------------------
   // TEST 7 (information): blur sweep on the line-splitting and superlattice pairs
   // ---------------------------------------------------------------------------

   inline int ShowBlurSweep(const TestContext& ctx) {
      const LatticeCell tet = Parse("P 10 10 12 90 90 90");
      const LatticeCell split = Parse("P 10 10.01 12 90 90 90");
      const LatticeCell base = Parse("P 10 11 12 90 90 90");
      const LatticeCell super = Parse("P 20 11 12 90 90 90");
      const std::vector<double> blurs{ 0.0002, 0.0005, 0.001, 0.002, 0.005, 0.01, 0.02, 0.05 };
      std::cout << ";   BLUR is varied; all other settings from the controls" << std::endl;
      std::cout << ";      BLUR    D(split t=1E-2)   D(superlattice)   ratio super/split" << std::endl;
      for (const double e : blurs) {
         SpectralSettings s = ctx.settings;
         s.relativeError = e;
         const double dSplit = D(tet, split, s);
         const double dSuper = D(base, super, s);
         std::cout << ";   " << std::setw(8) << e << std::setw(16) << std::setprecision(4) << dSplit
            << std::setw(18) << dSuper << std::setw(18) << ((dSplit > 0.0) ? dSuper / dSplit : 0.0)
            << std::setprecision(6) << std::endl;
      }
      std::cout << ";   a useful blur keeps the superlattice far (large ratio) while the 0.1% split stays small" << std::endl;
      return 0;
   }

   // ---------------------------------------------------------------------------
   // TEST 8 (information): every algorithm, spectrum and scale on the same pairs
   // ---------------------------------------------------------------------------

   inline int ShowAlternatives(const TestContext& ctx) {
      struct NamedPair {
         std::string label;
         std::string a;
         std::string b;
      };
      const std::vector<NamedPair> pairs{
         { "0.1% distortion   ", "P 10 11 12 90 90 90", "P 10 11.011 12 90 90 90" },
         { "1% distortion     ", "P 10 11 12 90 90 90", "P 10 11.11 12 90 90 90" },
         { "angle 1 degree    ", "P 10 11 12 90 90 90", "P 10 11 12 91 90 90" },
         { "superlattice 2a   ", "P 10 11 12 90 90 90", "P 20 11 12 90 90 90" },
         { "size doubled      ", "P 10 11 12 85 95 100", "P 20 22 24 85 95 100" },
      };
      const SpectralAlgorithm algorithms[4] = { SpectralAlgorithm::Cumulative, SpectralAlgorithm::L2,
         SpectralAlgorithm::Relative, SpectralAlgorithm::Cosine };
      const SpectralSpace spaces[2] = { SpectralSpace::Reciprocal, SpectralSpace::Direct };
      const bool scales[2] = { false, true };
      std::cout << ";   POINTS, VECTORS, BLUR, BASEWIDTH, TAPER, WIDTHCUT from the controls" << std::endl;
      for (const SpectralSpace sp : spaces) {
         for (const bool sc : scales) {
            std::cout << ";   SPECTRUM " << SpectralSpaceName(sp) << ", SCALE " << ((sc) ? "VOLUME" : "NONE") << std::endl;
            std::cout << ";      pair               CUMULATIVE          L2      RELATIVE        COSINE" << std::endl;
            for (const NamedPair& p : pairs) {
               SpectralSettings s = ctx.settings;
               s.space = sp;
               s.scaleToUnitVolume = sc;
               const SpectralComparison c = CompareCells(Parse(p.a), Parse(p.b), s);
               std::cout << ";      " << p.label << std::setprecision(4)
                  << std::setw(10) << c.Selected(algorithms[0])
                  << std::setw(12) << c.Selected(algorithms[1])
                  << std::setw(14) << c.Selected(algorithms[2])
                  << std::setw(14) << c.Selected(algorithms[3]) << std::setprecision(6) << std::endl;
            }
         }
      }
      return 0;
   }

   // ---------------------------------------------------------------------------
   // TEST 9 (information): timing and spectrum size
   // ---------------------------------------------------------------------------

   inline int ShowTiming(const TestContext& ctx) {
      const int n = std::max(1, ctx.testCount / 10);
      std::vector<LatticeCell> cells;
      for (int k = 0; k < n + 1; ++k) {
         cells.emplace_back(G6(S6::randDeloneReduced()), "P");
      }
      size_t lines = 0;
      const auto t0 = std::chrono::high_resolution_clock::now();
      for (int k = 0; k < n; ++k) {
         const SpectralComparison c = CompareCells(cells[k], cells[k + 1], ctx.settings);
         lines += c.lines1 + c.lines2;
      }
      const auto t1 = std::chrono::high_resolution_clock::now();
      const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
      std::cout << ";   " << n << " comparisons, " << std::setprecision(4) << ms / n
         << " ms per pair, mean kept lines per spectrum " << static_cast<double>(lines) / (2.0 * n)
         << " (+h/-h pairs, so about VECTORS/2)" << std::setprecision(6) << std::endl;
      return 0;
   }

   // ---------------------------------------------------------------------------
   // TEST 10 (information): the number of points on the line
   // ---------------------------------------------------------------------------

   inline int ShowPointsSweep(const TestContext& ctx) {
      const LatticeCell tet = Parse("P 10 10 12 90 90 90");
      const LatticeCell split = Parse("P 10 10.01 12 90 90 90");
      const LatticeCell base = Parse("P 10 11 12 90 90 90");
      const LatticeCell super = Parse("P 20 11 12 90 90 90");
      const std::vector<int> counts{ 20, 50, 100, 200, 500, 1000, 2000, 5000, 20000 };
      std::cout << ";   POINTS is varied; all other settings from the controls" << std::endl;
      std::cout << ";   too few points: Gaussians narrower than the spacing fall between points" << std::endl;
      std::cout << ";     POINTS    D(split t=1E-2)   D(superlattice)" << std::endl;
      for (const int n : counts) {
         SpectralSettings s = ctx.settings;
         s.samplePoints = n;
         std::cout << ";   " << std::setw(8) << n << std::setw(16) << std::setprecision(5) << D(tet, split, s)
            << std::setw(18) << D(base, super, s) << std::setprecision(6) << std::endl;
      }
      std::cout << ";   enough points: the values stop changing" << std::endl;
      return 0;
   }

   // ---------------------------------------------------------------------------
   // the test table and the runner
   // ---------------------------------------------------------------------------

   struct TestEntry {
      std::string title;
      std::function<int(const TestContext&)> run;
   };

   inline std::vector<TestEntry> MakeTestTable() {
      return {
         { "table of cell pairs: centering, permutation, splitting, superlattice, scale", TestPairTable },
         { "random cells against random unimodular transforms of themselves (TESTCOUNT/10)", TestUnimodular },
         { "symmetry D(a,b) = D(b,a) (TESTCOUNT/10), triangle inequality (information)", TestSymmetry },
         { "line splitting: tetragonal 10 10 12 against orthorhombic 10 10+t 12", TestLineSplitting },
         { "continuity along an S6 path through a Selling boundary", TestBoundaryPath },
         { "(information) spectral D against NCDist for TESTCOUNT random pairs", ShowRandomPairs },
         { "(information) BLUR sweep on the line-splitting and superlattice pairs", ShowBlurSweep },
         { "(information) every ALGORITHM, SPECTRUM and SCALE on the same pairs", ShowAlternatives },
         { "(information) time per comparison (TESTCOUNT/10 pairs)", ShowTiming },
         { "(information) POINTS sweep: how many points the line needs", ShowPointsSweep },
      };
   }

   inline void ListTests(const std::vector<TestEntry>& tests) {
      std::cout << "; Available tests" << std::endl;
      for (size_t i = 0; i < tests.size(); ++i) {
         std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
      }
   }

   inline std::string SettingsLine(const SpectralSettings& s) {
      std::ostringstream os;
      os << "ALGORITHM " << SpectralAlgorithmName(s.algorithm)
         << "  SPECTRUM " << SpectralSpaceName(s.space)
         << "  POINTS " << s.samplePoints
         << "  VECTORS " << s.vectorCount
         << "  BLUR " << s.relativeError
         << "  BASEWIDTH " << s.baseWidth
         << "  TAPER " << s.taperStart
         << "  WIDTHCUT " << s.widthCut
         << "  SCALE " << ((s.scaleToUnitVolume) ? "VOLUME" : "NONE");
      return os.str();
   }

} // namespace SpectralTesting

inline int RunSpectralTests(const CmdSpectralControls& controls) {
   ShowProgramHeader("CmdSpectral -- TEST");
   using namespace SpectralTesting;
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   TestContext ctx;
   ctx.settings = controls.getSettings();
   ctx.testCount = controls.getTestCount();

   std::cout << "; CmdSpectral self-tests" << std::endl;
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
   std::cout << "; settings: " << SettingsLine(ctx.settings) << "  TESTCOUNT " << ctx.testCount << std::endl;

   int failures = 0;
   int testsRun = 0;
   for (int n = 1; n <= nTests; ++n) {
      if (!controls.shouldRunTest(n)) continue;
      PrintSeparator();
      std::cout << "; TEST " << n << "  " << tests[n - 1].title << std::endl;
      failures += tests[n - 1].run(ctx);
      ++testsRun;
   }
   PrintSeparator();
   if (testsRun == 0) {
      std::cout << "; No tests run" << std::endl;
   }
   else {
      std::cout << "; TESTS " << ((failures == 0) ? "PASSED" : "FAILED")
         << "  (tests run: " << testsRun << ", failures: " << failures << ")" << std::endl;
   }
   return failures;
}

#endif // SPECTRAL_TESTS_H
