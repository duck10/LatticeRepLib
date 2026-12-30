#include <iostream>
#include <stdexcept>

#include "CmdVolumeControls.h"
#include "CmdVolumeTests.h"
#include "HelpCmdVolume.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "ProgramSetup.h"

int main(int argc, char* argv[]) {
   std::cout << "; Volume" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdVolumeControls controls;
      const BasicProgramInput<CmdVolumeControls> dc_setup(argc, argv, "CmdVolume", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdVolumeHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdVolumeTests::RunCmdVolumeTests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      for (const auto& input : dc_setup.getInputList()) {
         const LRL_Cell cell(input.getCell());
         const double volume = cell.Volume();
         std::cout << "  " << input.getLatticeType() << " "
            << LRL_Cell_Degrees(cell) << "  Volume = " << volume << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}