//CmdSauc.cpp

/* Program to process a list of lattices through SAUC, the Search of Alternate
   Unit Cells (https://sauc.lbl.gov). For each input cell it writes a link
   that runs the SAUC web search for that cell with the chosen settings.
   The link and the SAUC form fields are in CmdSaucSettings.h.
*/

#include <iostream>
#include <stdexcept>
#include <string>

#include "CmdSaucControls.h"
#include "CmdSaucSettings.h"
#include "CmdSaucTests.h"
#include "HelpCmdSauc.h"
#include "LRL_Cell_Degrees.h"
#include "ProgramSetup.h"
#include "WebIO.h"

int main(int argc, char* argv[]) {
   std::cout << "; Sauc" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;
   WebIO webio(argc, argv, "CmdSauc", 0);

   try {
      CmdSaucControls controls;
      const BasicProgramInput<CmdSaucControls> dc_setup(argc, argv, "CmdSauc", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdSaucHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdSaucTests::RunCmdSaucTests(controls);
         if (dc_setup.getInputList().empty()) {
            return 0;
         }
      }

      if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      const CmdSaucSettings::SaucSettings& settings = controls.getSettings();
      for (const auto& input : dc_setup.getInputList()) {
         const std::string lattice = CmdSaucSettings::SaucCentering(input.getLatticeType());
         const LRL_Cell_Degrees mycell = LRL_Cell_Degrees(input.getCell());
         std::cout << lattice << " " << mycell << std::endl;
         std::cout << CmdSaucSettings::SaucLink(lattice, mycell, settings) << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
