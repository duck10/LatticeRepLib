#include <iostream>
#include <stdexcept>

#include "C3.h"
#include "CmdToC3Controls.h"
#include "CmdToC3Tests.h"
#include "HelpCmdToC3.h"
#include "ProgramSetup.h"
#include "S6.h"

int main(int argc, char* argv[]) {
   std::cout << "; To C3" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdToC3Controls controls;
      const BasicProgramInput<CmdToC3Controls> dc_setup(argc, argv, "CmdToC3", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdToC3Help();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdToC3Tests::RunCmdToC3Tests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      for (const auto& input : dc_setup.getInputList()) {
         std::cout << "C3 " << C3(input.getCell()) << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
