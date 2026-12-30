#include <iostream>
#include <stdexcept>

#include "CmdToG6Controls.h"
#include "CmdToG6Tests.h"
#include "G6.h"
#include "HelpCmdToG6.h"
#include "ProgramSetup.h"

int main(int argc, char* argv[]) {
   std::cout << "; To G6" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdToG6Controls controls;
      const BasicProgramInput<CmdToG6Controls> dc_setup(argc, argv, "CmdToG6", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdToG6Help();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdToG6Tests::RunCmdToG6Tests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      for (const auto& input : dc_setup.getInputList()) {
         std::cout << "G6 " << G6(input.getCell()) << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}