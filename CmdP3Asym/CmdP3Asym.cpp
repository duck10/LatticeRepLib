#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

#include "CmdP3AsymControls.h"
#include "CmdP3AsymTests.h"
#include "HelpCmdP3Asym.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "ProgramSetup.h"

int main(int argc, char* argv[]) {
   std::cout << "; CmdP3Asym -- inject controlled asymmetry" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   // Dec 2026: the command line is read as controls (STRIDE, EPSILON and
   // TARGET are positional, in the order the old arguments had), then the input
   CmdP3AsymControls controls;
   const BasicProgramInput<CmdP3AsymControls> setup(argc, argv, "CmdP3Asym", controls);

   if (controls.shouldShowHelp()) {
      ShowCmdP3AsymHelp();
      return 0;
   }

   if (controls.shouldShowControls()) {
      std::cout << controls << std::endl;
   }

   if (controls.shouldRunTests()) {
      CmdP3AsymTests::RunCmdP3AsymTests(controls);
      return 0;
   }

   const std::vector<LatticeCell>& inputCells = setup.getInputList();
   if (inputCells.empty()) {
      std::cout << "; CmdP3Asym error: No input cells provided." << std::endl;
      return 1;
   }

   const size_t stride = static_cast<size_t>(controls.getStride());
   for (size_t i = 0; i < inputCells.size(); ++i) {
      const bool applyShift = (i % stride == 0);
      const LRL_Cell cell = applyShift ?
         applyAsymmetry(inputCells[i].getCell(), controls.getEpsilon(), controls.getTargetIndex()) :
         LRL_Cell(inputCells[i].getCell());
      std::cout << "P " << LRL_Cell_Degrees(cell) << std::endl;
   }

   std::cout << "; CmdP3Asym complete: injected epsilon=" << controls.getEpsilon()
      << " at stride=" << controls.getStride()
      << ", target vector index=" << controls.getTargetIndex() << std::endl;

   return 0;
}
