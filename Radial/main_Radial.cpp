// main_Radial.cpp -- distances from the first input cell to every input cell
//

#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "HelpRadial.h"
#include "LatticeCell.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "ProgramSetup.h"
#include "Radial.h"
#include "RadialControls.h"
#include "ProgramHeader.h"

// Build a Radial for one choice of axes. Radial has only "set" functions,
// so each choice of axes gets its own object.
Radial MakeRadial(const std::string& xAxis, const std::string& yAxis) {
   Radial radial;
   if (xAxis == "G6") radial.SetXAxisG6();
   if (yAxis == "CS6DIST") radial.SetYAxisCS6Dist();
   return radial;
}

struct XY {
   double x;
   double y;
};

XY Distances(const Radial& radial, const LatticeCell& cell) {
   const std::string& lattice = cell.getLatticeType();
   const LRL_Cell& c = cell.getCell();
   return XY{ radial.XAxisDist(lattice, c), radial.YAxisDist(lattice, c) };
}

void ProcessInput(const Radial& radial, const std::vector<LatticeCell>& inputList) {
   std::cout << "; Radial distances from first cell, radial dist (rd), ncdist (nc)" << std::endl;
   std::cout << "; Parameters: " << radial.GetRadialParameters() << std::endl;
   std::cout << "; first input cell  " << LRL_Cell_Degrees(radial.GetBaseCell()) << std::endl;

   for (size_t i = 0; i < inputList.size(); ++i) {
      const XY d = Distances(radial, inputList[i]);
      std::cout << "x/y " << d.x << " " << d.y << "  --  cell "
         << LRL_Cell_Degrees(inputList[i].getCell()) << std::endl;
   }
}

namespace {

   void PrintTestSeparator() {
      std::cout << ";" << std::endl;
      std::cout << "; ====================================================================" << std::endl;
   }

   const std::vector<std::string> allXAxes{ "POLAR", "G6" };
   const std::vector<std::string> allYAxes{ "NCDIST", "CS6DIST" };

   // Compare the distances from a reference cell to a second cell against expected
   // values, for every choice of axes. A negative expected value means "not checked".
   struct DistanceCase {
      std::string label;
      std::string latticeA;
      std::string cellA;
      std::string latticeB;
      std::string cellB;
      double expectedX[2];   // POLAR, G6
      double expectedY[2];   // NCDIST, CS6DIST
   };

   int RunDistanceCases(const std::vector<DistanceCase>& cases, const double tolerance) {
      int failures = 0;
      for (size_t i = 0; i < cases.size(); ++i) {
         const DistanceCase& t = cases[i];
         const LatticeCell b(LRL_Cell(t.cellB), t.latticeB, t.latticeB + " " + t.cellB);
         std::cout << ";   " << t.label << std::endl;
         std::cout << ";     from " << t.latticeA << " " << t.cellA << "  to " << t.latticeB << " " << t.cellB << std::endl;
         for (size_t ix = 0; ix < allXAxes.size(); ++ix) {
            for (size_t iy = 0; iy < allYAxes.size(); ++iy) {
               Radial radial = MakeRadial(allXAxes[ix], allYAxes[iy]);
               radial.SetBaseCell(t.latticeA, LRL_Cell(t.cellA));
               const XY d = Distances(radial, b);
               const bool okX = t.expectedX[ix] < 0.0 || std::abs(d.x - t.expectedX[ix]) < tolerance;
               const bool okY = t.expectedY[iy] < 0.0 || std::abs(d.y - t.expectedY[iy]) < tolerance;
               const bool ok = okX && okY;
               std::cout << ";     " << ((ok) ? "PASS  " : "FAIL  ")
                  << "XAXIS " << allXAxes[ix] << "  YAXIS " << allYAxes[iy]
                  << "   x/y " << d.x << " " << d.y << std::endl;
               if (!ok) ++failures;
            }
         }
      }
      return failures;
   }

   // The reference cell is at distance zero from itself, and from the same
   // lattice given in other settings (permuted axes, centered cell).
   int TestZeroDistance() {
      const std::vector<DistanceCase> cases{
         { "the reference cell itself",
           "P", "10 11 12 80 85 95", "P", "10 11 12 80 85 95", { 0.0, 0.0 }, { 0.0, 0.0 } },
         { "the same cell with the axes permuted",
           "P", "10 11 12 80 85 95", "P", "12 10 11 95 80 85", { 0.0, 0.0 }, { 0.0, 0.0 } },
         { "a centered cell and its primitive cell",
           "F", "10 10 10 90 90 90", "P", "7.0710678 7.0710678 7.0710678 60 60 60", { 0.0, 0.0 }, { 0.0, 0.0 } },
         { "body-centred tetragonal and its primitive cell (Niggli reduction used to cycle)",
           "I", "10 10 14 90 90 90", "P", "10 10 9.9498744 59.83321 59.83321 90", { 0.0, 0.0 }, { 0.0, 0.0 } },
      };
      return RunDistanceCases(cases, 1.0E-4);
   }

   // Values from the program as it was before conversion to InputHandler.
   int TestKnownValues() {
      const std::vector<DistanceCase> cases{
         { "triclinic to orthorhombic",
           "P", "10 11 12 80 85 95", "P", "10 11 12 90 90 90", { 2.24839, 53.9146 }, { 53.9146, 0.213758 } },
         { "triclinic to cubic F",
           "P", "10 11 12 80 85 95", "F", "10 10 10 90 90 90", { 11.8415, 188.088 }, { 129.846, 6.97348 } },
         { "triclinic to triclinic",
           "P", "10 11 12 80 85 95", "P", "7 8 9 85 95 100", { 6.46562, 125.451 }, { 109.293, 4.32766 } },
      };
      return RunDistanceCases(cases, 1.0E-3);
   }

   // The two distances are symmetric: swapping the reference and the other cell
   // gives the same values.
   int TestSymmetry() {
      const std::vector<std::vector<std::string> > pairs{
         { "P", "10 11 12 80 85 95", "P", "7 8 9 85 95 100" },
         { "P", "10 11 12 90 90 90", "I", "10 11 14 90 90 90" },
         { "P", "10 11 12 90 90 90", "I", "10 10 14 90 90 90" },
      };
      int failures = 0;
      for (size_t i = 0; i < pairs.size(); ++i) {
         const std::vector<std::string>& p = pairs[i];
         const LatticeCell a(LRL_Cell(p[1]), p[0], p[0] + " " + p[1]);
         const LatticeCell b(LRL_Cell(p[3]), p[2], p[2] + " " + p[3]);
         std::cout << ";   " << p[0] << " " << p[1] << "  and  " << p[2] << " " << p[3] << std::endl;
         for (size_t ix = 0; ix < allXAxes.size(); ++ix) {
            for (size_t iy = 0; iy < allYAxes.size(); ++iy) {
               Radial fromA = MakeRadial(allXAxes[ix], allYAxes[iy]);
               Radial fromB = MakeRadial(allXAxes[ix], allYAxes[iy]);
               fromA.SetBaseCell(p[0], a.getCell());
               fromB.SetBaseCell(p[2], b.getCell());
               const XY ab = Distances(fromA, b);
               const XY ba = Distances(fromB, a);
               const bool ok = std::abs(ab.x - ba.x) < 1.0E-4 && std::abs(ab.y - ba.y) < 1.0E-4;
               std::cout << ";     " << ((ok) ? "PASS  " : "FAIL  ")
                  << "XAXIS " << allXAxes[ix] << "  YAXIS " << allYAxes[iy]
                  << "   a->b " << ab.x << " " << ab.y << "   b->a " << ba.x << " " << ba.y << std::endl;
               if (!ok) ++failures;
            }
         }
      }
      return failures;
   }

   struct TestEntry {
      std::string title;
      std::function<int()> run;
   };

   std::vector<TestEntry> MakeTestTable() {
      return {
         { "zero distance to the same lattice in another setting", TestZeroDistance },
         { "known values (from the program before conversion)", TestKnownValues },
         { "distances are symmetric in the two cells", TestSymmetry },
      };
   }

   void ListTests(const std::vector<TestEntry>& tests) {
      std::cout << "; Available tests" << std::endl;
      for (size_t i = 0; i < tests.size(); ++i) {
         std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
      }
   }

   int RunTests(const RadialControls& controls) {
      ShowProgramHeader("Radial -- TEST");
      const std::vector<TestEntry> tests = MakeTestTable();
      const int nTests = static_cast<int>(tests.size());
      std::cout << "; Radial self-tests" << std::endl;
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

int main(int argc, char* argv[])
{
   std::cout << "; Radial -- distances from the first input cell" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      RadialControls controls(argc, argv);
      const BasicProgramInput<RadialControls> dc_setup(argc, argv, "Radial", controls);

      if (controls.shouldShowHelp()) {
         ShowRadialHelp();
         return 0;
      }

      if (controls.getShowControls()) {
         std::cout << controls << std::endl;
      }

      const std::vector<LatticeCell>& inputList = dc_setup.getInputList();
      if (controls.shouldRunTests()) {
         RunTests(controls);
         if (inputList.empty()) return 0;
      }
      else if (inputList.empty()) {
         throw std::runtime_error("; No input cells provided");
      }

      Radial radial = MakeRadial(controls.getXAxis(), controls.getYAxis());
      radial.SetBaseCell(inputList[0].getLatticeType(), inputList[0].getCell());
      ProcessInput(radial, inputList);
      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
