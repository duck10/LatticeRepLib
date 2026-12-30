#include <iostream>
#include <stdexcept>

#include "CmdToCellControls.h"
#include "CmdToCellTests.h"
#include "HelpCmdToCell.h"
#include "LRL_Cell_Degrees.h"
#include "ProgramSetup.h"

int main(int argc, char* argv[]) {
   std::cout << "; To Cell" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdToCellControls controls;
      const BasicProgramInput<CmdToCellControls> dc_setup(argc, argv, "CmdToCell", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdToCellHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdToCellTests::RunCmdToCellTests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      const std::string latticeTypes("aAbBcCiIfFpPhHrR");

      for (const auto& input : dc_setup.getInputList()) {
         const size_t n = latticeTypes.find(input.getLatticeType());

         std::string lattice;
         if (n == std::string::npos) lattice = "P";
         else lattice = std::string(input.getLatticeType());

         std::cout << lattice << " " << LRL_Cell_Degrees(input.getCell()) << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}