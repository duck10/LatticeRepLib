#include <iostream>
#include <stdexcept>

#include "CmdDeloneControls.h"
#include "CmdDeloneTests.h"
#include "HelpCmdDelone.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "ProgramSetup.h"
#include "S6.h"
#include "Selling.h"

int main(int argc, char* argv[]) {
   std::cout << "; Delone/Selling reduced" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdDeloneControls controls;
      const BasicProgramInput<CmdDeloneControls> dc_setup(argc, argv, "CmdDelone", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdDeloneHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdDeloneTests::RunCmdDeloneTests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      for (const auto& input : dc_setup.getInputList()) {
         const LRL_Cell pCell = LatticeConverter::MakePrimitiveCell(input.getLatticeType(), input.getCell());
         S6 s;
         [[maybe_unused]] const bool b = Selling::Reduce(S6(pCell), s);
         std::cout << "S  " << s << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}