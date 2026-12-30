#ifndef DIRICHLETTESTS_H
#define DIRICHLETTESTS_H

// DirichletTests.h -- self-tests for Dirichlet, run by the TEST control.
// The tests are a table (MakeTestTable); RunDirichletTests runs the ones
// selected by TEST and prints the separators and the summary.

#include "Dirichlet.h"
#include "DirichletControls.h"
#include "DirichletSettings.h"
#include "G6.h"
#include "LatticeCell.h"
#include "LRL_Cell.h"
#include "Mat.h"
#include "S6.h"

#include <cmath>
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>
#include "ProgramHeader.h"

namespace DirichletTests {

   // number of random cells in each random-cell test
   inline const int nRandomCells = 50;

   struct Shape {
      size_t faces = 0;
      size_t vertices = 0;
      size_t edges = 0;
      double volume = 0.0;
   };

   // faces, distinct vertices, edges (each edge is in two faces) and volume
   // (a fan of tetrahedra from the origin over each face) of one Dirichlet cell
   inline Shape ShapeOf(const DirichletCell& dc) {
      const ANGLESFORFACES faces = dc.GetAnglesForFaces();
      Shape shape;
      shape.faces = faces.size();
      shape.vertices = dc.GetVertices().size();
      size_t ringSum = 0;
      double volume = 0.0;
      for (const ANGLELIST& ring : faces) {
         ringSum += ring.size();
         for (size_t i = 1; i + 1 < ring.size(); ++i) {
            const Vector_3& v0 = ring[0].second;
            const Vector_3& v1 = ring[i].second;
            const Vector_3& v2 = ring[i + 1].second;
            volume += std::abs(v0.Dot(v1.Cross(v2))) / 6.0;
         }
      }
      shape.edges = ringSum / 2;
      shape.volume = volume;
      return shape;
   }

   inline DirichletSettings SettingsWith(const DirichletSettings& base,
      const std::string& reduction, const int latticeLimit) {
      DirichletSettings settings(base);
      settings.reduction = reduction;
      settings.latticeLimit = latticeLimit;
      return settings;
   }

   inline LatticeCell RandomCell() {
      return LatticeCell(G6(S6::randDeloneReduced()), "P");
   }

   inline void PrintTestSeparator() {
      std::cout << "; ----------------------------------------------------------------" << std::endl;
   }

   inline int ReportResult(const int failures, const int nCells, const std::string& what) {
      std::cout << ";   " << ((failures == 0) ? "PASS  " : "FAIL  ") << nCells
         << " cells: " << what << ", failures " << failures << std::endl;
      return (failures == 0) ? 0 : 1;
   }

   // known lattices: face and vertex counts, with both reductions
   inline int TestKnownLattices(const DirichletSettings& base) {
      struct Known { std::string name; LatticeCell cell; size_t faces; size_t vertices; };
      const std::vector<Known> known = {
         { "cP (cube)",                    LatticeCell(G6(LRL_Cell(10, 10, 10, 90, 90, 90)), "P"), 6, 8 },
         { "cI (truncated octahedron)",    LatticeCell(G6(LRL_Cell(10, 10, 10, 90, 90, 90)), "I"), 14, 24 },
         { "cF (rhombic dodecahedron)",    LatticeCell(G6(LRL_Cell(10, 10, 10, 90, 90, 90)), "F"), 12, 14 },
         { "hP (hexagonal prism)",         LatticeCell(G6(LRL_Cell(10, 10, 14, 90, 90, 120)), "P"), 8, 12 },
         { "tP (square prism)",            LatticeCell(G6(LRL_Cell(10, 10, 14, 90, 90, 90)), "P"), 6, 8 },
      };
      int failures = 0;
      int nRuns = 0;
      for (const Known& k : known) {
         for (const std::string reduction : { "SELLING", "NIGGLI" }) {
            const Shape s = ShapeOf(DirichletCell(k.cell, SettingsWith(base, reduction, 1)));
            const bool ok = (s.faces == k.faces && s.vertices == k.vertices);
            std::cout << ";   " << k.name << " " << reduction << ": faces " << s.faces
               << " (expect " << k.faces << "), vertices " << s.vertices
               << " (expect " << k.vertices << ")" << (ok ? "" : "   <-- FAIL") << std::endl;
            if (!ok) ++failures;
            ++nRuns;
         }
      }
      return ReportResult(failures, nRuns, "known lattices have the expected faces and vertices");
   }

   // the volume of the Dirichlet cell equals the volume of the primitive cell,
   // and Euler's formula V - E + F = 2 holds
   inline int TestVolumeAndEuler(const DirichletSettings& base) {
      int failures = 0;
      for (int i = 0; i < nRandomCells; ++i) {
         const DirichletCell dc(RandomCell(), SettingsWith(base, "SELLING", 1));
         const Shape s = ShapeOf(dc);
         const double cellVolume = dc.GetReducedCell().Volume();
         const bool volumeOK = std::abs(s.volume - cellVolume) <= 1.0E-6 * cellVolume;
         const bool eulerOK = (static_cast<long long>(s.vertices) - static_cast<long long>(s.edges)
            + static_cast<long long>(s.faces)) == 2;
         if (!volumeOK || !eulerOK) {
            ++failures;
            std::cout << ";   " << dc.GetReducedCell() << "  volume " << s.volume << " (cell " << cellVolume
               << "), V-E+F = " << s.vertices << "-" << s.edges << "+" << s.faces << std::endl;
         }
      }
      return ReportResult(failures, nRandomCells,
         "random cells: Dirichlet-cell volume equals cell volume and V-E+F = 2");
   }

   // a Dirichlet cell of a 3D lattice has 14, 12, 8 or 6 faces
   inline int TestFaceCounts(const DirichletSettings& base) {
      int failures = 0;
      for (int i = 0; i < nRandomCells; ++i) {
         const Shape s = ShapeOf(DirichletCell(RandomCell(), SettingsWith(base, "SELLING", 1)));
         if (s.faces != 14 && s.faces != 12 && s.faces != 8 && s.faces != 6) {
            ++failures;
            std::cout << ";   faces " << s.faces << std::endl;
         }
      }
      return ReportResult(failures, nRandomCells, "random cells have 14, 12, 8 or 6 faces");
   }

   // with a Selling-reduced cell, searching lattice indices -2..2 finds no face
   // that -1..1 missed
   inline int TestLatticeLimit(const DirichletSettings& base) {
      int failures = 0;
      for (int i = 0; i < nRandomCells; ++i) {
         const LatticeCell lc = RandomCell();
         const Shape s1 = ShapeOf(DirichletCell(lc, SettingsWith(base, "SELLING", 1)));
         const Shape s2 = ShapeOf(DirichletCell(lc, SettingsWith(base, "SELLING", 2)));
         if (s1.faces != s2.faces || s1.vertices != s2.vertices) ++failures;
      }
      return ReportResult(failures, nRandomCells, "Selling reduced, lattice limit 1 equals limit 2");
   }

   // Niggli and Selling reduction give the same Dirichlet cell
   inline int TestNiggliEqualsSelling(const DirichletSettings& base) {
      int failures = 0;
      for (int i = 0; i < nRandomCells; ++i) {
         const LatticeCell lc = RandomCell();
         const Shape sn = ShapeOf(DirichletCell(lc, SettingsWith(base, "NIGGLI", 2)));
         const Shape ss = ShapeOf(DirichletCell(lc, SettingsWith(base, "SELLING", 2)));
         if (sn.faces != ss.faces || sn.vertices != ss.vertices
            || std::abs(sn.volume - ss.volume) > 1.0E-6 * ss.volume) {
            ++failures;
         }
      }
      return ReportResult(failures, nRandomCells, "Niggli and Selling reduction give the same Dirichlet cell");
   }

   // every vertex is a Voronoi vertex: no lattice point is closer to it than
   // the origin, and at least 3 other lattice points are as close
   inline int TestVerticesAreVoronoiVertices(const DirichletSettings& base) {
      int failures = 0;
      for (int i = 0; i < nRandomCells; ++i) {
         const DirichletCell dc(RandomCell(), SettingsWith(base, "SELLING", 1));
         const Matrix_3x3 m = dc.GetCartesianMatrix();
         const std::vector<Vector_3> vertices = dc.GetVertices();
         bool ok = !vertices.empty();
         for (const Vector_3& v : vertices) {
            const double d0 = v.Norm();
            int nEqual = 0;
            for (int a = -2; a <= 2; ++a) {
               for (int b = -2; b <= 2; ++b) {
                  for (int c = -2; c <= 2; ++c) {
                     if (a == 0 && b == 0 && c == 0) continue;
                     const double d = (v - m * Vector_3(a, b, c)).Norm();
                     if (d < d0 - 1.0E-6 * d0) ok = false;
                     else if (d < d0 + 1.0E-6 * d0) ++nEqual;
                  }
               }
            }
            if (nEqual < 3) ok = false;
         }
         if (!ok) {
            ++failures;
            std::cout << ";   " << dc.GetReducedCell() << std::endl;
         }
      }
      return ReportResult(failures, nRandomCells,
         "random cells: each vertex is as far from 3 or more lattice points as from the origin, none closer");
   }

   struct TestEntry {
      std::string title;
      int (*run)(const DirichletSettings&);
   };

   inline std::vector<TestEntry> MakeTestTable() {
      return {
         { "known lattices (cP cI cF hP tP)", TestKnownLattices },
         { "volume and Euler's formula", TestVolumeAndEuler },
         { "face counts 14/12/8/6", TestFaceCounts },
         { "lattice limit 1 is enough after Selling reduction", TestLatticeLimit },
         { "Niggli and Selling agree", TestNiggliEqualsSelling },
         { "vertices are Voronoi vertices", TestVerticesAreVoronoiVertices },
      };
   }

   inline void ListTests(const std::vector<TestEntry>& tests) {
      std::cout << "; Dirichlet tests" << std::endl;
      for (size_t i = 0; i < tests.size(); ++i) {
         std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
      }
   }

   inline int RunDirichletTests(const DirichletControls& controls) {
      ShowProgramHeader("Dirichlet -- TEST");
      const std::vector<TestEntry> tests = MakeTestTable();
      const int nTests = static_cast<int>(tests.size());
      std::cout << "; Dirichlet self-tests" << std::endl;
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

} // namespace DirichletTests

#endif // DIRICHLETTESTS_H
