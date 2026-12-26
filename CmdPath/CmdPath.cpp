#include <iostream>
#include <stdexcept>
#include <vector>

#include "CmdPathControls.h"
#include "CmdPathTests.h"
#include "G6.h"
#include "HelpCmdPath.h"
#include "LatticeConverter.h"
#include "Niggli.h"
#include "ProgramSetup.h"

int main(int argc, char* argv[]) {
   std::cout << "; Path generator" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      // Dec 2026: the command line is read as controls (LENGTH is
      // positional, so "CmdPath 20" is LENGTH 20), then the input
      CmdPathControls controls;
      const BasicProgramInput<CmdPathControls> dc_setup(argc, argv, "CmdPath", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdPathHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdPathTests::RunCmdPathTests(controls);
         return 0;
      }

      if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      std::vector<S6> s6Cells;
      for (const auto& input : dc_setup.getInputList()) {
         s6Cells.push_back(input.getCell());
      }

      // Handle single input case
      if (s6Cells.size() == 1) {
         const std::string lattice = dc_setup.getInputList()[0].getLatticeType();
         const G6 g6red = LatticeConverter().NiggliReduceCell(lattice, s6Cells[0]);

         if (G6(s6Cells[0] - g6red).norm() > 1.0) {
            s6Cells.emplace_back(g6red);
            std::cout << "; Path Generator found only one point. Using Niggli reduced input for 2nd point" << std::endl;
         }
         else {
            std::cout << "; Path Generator found only one point. Using random cell for 2nd point" << std::endl;
            s6Cells.emplace_back(S6::rand());
         }
      }

      std::vector<S6> path;
      const int pathLength = controls.getPathLength();

      for (size_t i = 0; i < s6Cells.size() - 1; ++i) {
         const S6 delta = (s6Cells[i + 1] - s6Cells[i]) / double(pathLength - 1);
         const std::vector<S6> pathStep = CreatePathBetweenTwoPoints(pathLength, delta, s6Cells[i], s6Cells[i + 1]);
         path.insert(path.end(), pathStep.begin(), pathStep.end());
      }

      std::cout << "; no. of points output is " << path.size() << std::endl;
      for (size_t i = 0; i < path.size(); ++i) {
         const size_t segmentOrdinal = i % pathLength;
         if (segmentOrdinal == 0) std::cout << "; path segment " << i / pathLength + 1 << std::endl;
         std::cout << "S  " << path[i]
            << "  segment " << i / pathLength + 1
            << "  point " << segmentOrdinal + 1
            << " count " << i + 1 << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cerr << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}