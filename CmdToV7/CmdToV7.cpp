#include <iostream>
#include <stdexcept>

#include "CmdToV7Controls.h"
#include "CmdToV7Tests.h"
#include "HelpCmdToV7.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "ProgramSetup.h"
#include "V7.h"

int main(int argc, char* argv[]) {
   std::cout << "; To V7" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdToV7Controls controls;
      const BasicProgramInput<CmdToV7Controls> dc_setup(argc, argv, "CmdToV7", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdToV7Help();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdToV7Tests::RunCmdToV7Tests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      for (const auto& input : dc_setup.getInputList()) {
         const LRL_Cell pCell = LatticeConverter::MakePrimitiveCell(input.getLatticeType(), input.getCell());
         std::cout << "V7 " << V7(pCell) << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}