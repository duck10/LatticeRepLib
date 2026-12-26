#include <iostream>
#include <stdexcept>

#include "CmdToDCControls.h"
#include "CmdToDCTests.h"
#include "DC.h"
#include "HelpCmdToDC.h"
#include "ProgramSetup.h"

int main(int argc, char* argv[]) {
   std::cout << "; To DC (squares)" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdToDCControls controls;
      const BasicProgramInput<CmdToDCControls> dc_setup(argc, argv, "CmdToDC", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdToDCHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdToDCTests::RunCmdToDCTests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      for (const auto& input : dc_setup.getInputList()) {
         std::cout << "DC " << DC(input.getCell()) << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
