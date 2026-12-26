#include <iostream>
#include <stdexcept>

#include "CmdCmplxControls.h"
#include "CmdCmplxTests.h"
#include "HelpCmdCmplx.h"
#include "ProgramSetup.h"
#include "S6.h"

void ShowValidInputNote() {
   std::cout << "; Note: ordinary cell input is always a valid lattice (InputHandler discards" << std::endl;
   std::cout << ";       invalid vectors), so its lengths and angles are all real." << std::endl;
   std::cout << ";       To enter an S6 vector that is not a valid lattice, use VECTOR, e.g." << std::endl;
   std::cout << ";          VECTOR 100 100 100 30 20 10" << std::endl;
   std::cout << ";          VECTOR 10 -50 -50 -50 200 -50" << std::endl;
   std::cout << std::endl;
}

int main(int argc, char* argv[]) {
   std::cout << "; CmdCmplx -- complex cell parameters for any S6 vector" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdCmplxControls controls;
      const BasicProgramInput<CmdCmplxControls> dc_setup(argc, argv, "CmdCmplx", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdCmplxHelp();
         return 0;
      }

      if (controls.getShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdCmplxTests::RunCmdCmplxTests(controls);
      }
      else if (dc_setup.getInputList().empty() && controls.getVectors().empty()) {
         throw std::runtime_error("; No input provided (use VECTOR s1 ... s6 for vectors that are not valid lattices)");
      }

      for (const S6& s : controls.getVectors()) {
         OutputComplexCell(s);
      }

      if (!dc_setup.getInputList().empty()) {
         ShowValidInputNote();
      }
      for (const auto& input : dc_setup.getInputList()) {
         OutputComplexCell(S6(input.getCell()));
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
