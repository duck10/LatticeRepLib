#include <iostream>
#include <stdexcept>

#include "CmdToUControls.h"
#include "CmdToUTests.h"
#include "DC7u.h"
#include "HelpCmdToU.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "ProgramSetup.h"

int main(int argc, char* argv[]) {
   std::cout << "; To u (DC7u)" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdToUControls controls;
      const BasicProgramInput<CmdToUControls> dc_setup(argc, argv, "CmdToU", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdToUHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdToUTests::RunCmdToUTests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      for (const auto& input : dc_setup.getInputList()) {
         const LRL_Cell pCell = LatticeConverter::MakePrimitiveCell(input.getLatticeType(), input.getCell());
         const DC7u du(pCell);
         if (du.GetValid()) {
            std::cout << "U " << du << std::endl;
         }
         else {
            std::cout << "; U invalid " << du << std::endl;
         }
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
