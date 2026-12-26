#include <iostream>
#include <stdexcept>

#include "CmdToRIControls.h"
#include "CmdToRITests.h"
#include "HelpToRI.h"
#include "ProgramSetup.h"
#include "RI.h"

int main(int argc, char* argv[]) {
   std::cout << "; To RI (Root Invariant per V.Kurlin)" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdToRiControls controls;
      const BasicProgramInput<CmdToRiControls> dc_setup(argc, argv, "CmdToRi", controls);

      if (controls.shouldShowHelp()) {
         ShowToRIHelp();
         return 0;
      }

      if (controls.getShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdToRITests::RunCmdToRITests(controls);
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
