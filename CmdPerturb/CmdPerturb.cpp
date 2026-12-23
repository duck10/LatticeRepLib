#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "CmdPerturbControls.h"
#include "CmdPerturbTests.h"
#include "HelpCmdPerturb.h"
#include "LRL_ToString.h"
#include "ProgramSetup.h"
#include "rhrand.h"

int main(int argc, char* argv[]) {
   std::cout << "; Perturb vectors" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      // optional command-line arguments: count, then delta
      int cmdCount = CmdPerturbControls::DEFAULT_COUNT;
      double cmdDelta = CmdPerturbControls::DEFAULT_DELTA;
      if (argc > 1) {
         cmdCount = std::atoi(argv[1]);
         if (argc > 2) {
            const double d = std::atof(argv[2]);
            if (d != 0.0) cmdDelta = d;
         }
      }

      CmdPerturbControls controls(cmdCount, cmdDelta);
      const BasicProgramInput<CmdPerturbControls> dc_setup("CmdPerturb", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdPerturbHelp();
         return 0;
      }

      if (controls.getShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdPerturbTests::RunCmdPerturbTests(controls);
         // the tests draw on and reseed the shared generator; start the
         // input from the same seed as a run without TEST
         SharedRHrand().srandom(controls.getRandomSeed());
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      for (const auto& input : dc_setup.getInputList()) {
         HandleOneInputCell(input, controls.getPerturbCount(), controls.getPerturbDelta());
      }

      if (!dc_setup.getInputList().empty()) {
         std::cout << LRL_ToString("; CmdPerturb: number of cells to produce = ",
            controls.getPerturbCount(),
            " orthogonal perturbation of ",
            controls.getPerturbDelta(), "/1000") << std::endl << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
