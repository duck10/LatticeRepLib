#include <iostream>
#include <stdexcept>

#include "CmdNiggliControls.h"
#include "CmdNiggliTests.h"
#include "G6.h"
#include "HelpCmdNiggli.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "Niggli.h"
#include "ProgramSetup.h"

int main(int argc, char* argv[]) {
   std::cout << "; Niggli reduced" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdNiggliControls controls;
      const BasicProgramInput<CmdNiggliControls> dc_setup(argc, argv, "CmdNiggli", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdNiggliHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdNiggliTests::RunCmdNiggliTests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      for (const auto& input : dc_setup.getInputList()) {
         const LRL_Cell pCell = LatticeConverter::MakePrimitiveCell(input.getLatticeType(), input.getCell());
         if (!pCell.IsValid()) {
            continue;
         }
         G6 g;
         [[maybe_unused]] const bool b = Niggli::Reduce(G6(pCell), g);
         std::cout << "G6 " << g << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
