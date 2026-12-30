#include <iostream>
#include <stdexcept>

#include "CmdToP3Controls.h"
#include "CmdToP3Tests.h"
#include "HelpCmdToP3.h"
#include "LRL_Cell.h"
#include "P3.h"
#include "ProgramSetup.h"

int main(int argc, char* argv[]) {
   std::cout << "; To P3" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdToP3Controls controls;
      const BasicProgramInput<CmdToP3Controls> dc_setup(argc, argv, "CmdToP3", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdToP3Help();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdToP3Tests::RunCmdToP3Tests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      const auto vcell = dc_setup.getInputList();

      for (const auto& input : dc_setup.getInputList()) {
         const double dist = P3::DistanceBetween(P3(vcell[0].getCell()), P3(input.getCell()));
         std::cout << "P3 " << P3(input.getCell()) << "  dist from first cell " << dist << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}