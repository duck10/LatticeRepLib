#include <iostream>
#include <stdexcept>

#include "CmdToS6Controls.h"
#include "CmdToS6Tests.h"
#include "HelpCmdToS6.h"
#include "ProgramSetup.h"
#include "S6.h"

int main(int argc, char* argv[]) {
   std::cout << "; To S6" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdToS6Controls controls;
      const BasicProgramInput<CmdToS6Controls> dc_setup(argc, argv, "CmdToS6", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdToS6Help();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdToS6Tests::RunCmdToS6Tests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      for (const auto& input : dc_setup.getInputList()) {
         std::cout << "S6 " << S6(input.getCell()) << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}