#include <iostream>
#include <stdexcept>

#include "BUniqueControls.h"
#include "BUniqueTests.h"
#include "HelpBUnique.h"
#include "LRL_Cell_Degrees.h"
#include "LRL_MaximaTools.h"
#include "Matrix_3x3.h"
#include "ProgramSetup.h"

void OutputResult(const BUniqueResult& r) {
   if (!r.accepted) {
      std::cout << r.message << std::endl;
      return;
   }
   std::cout << r.lattice << " " << LRL_Cell_Degrees(r.cell) << "  "
      << LRL_MaximaTools::MaximaFromMat(r.matrix) << std::endl;
   std::cout << r.matrix << std::endl << std::endl;
}

int main(int argc, char* argv[]) {
   std::cout << "; To B Unique" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      BUniqueControls controls;
      const BasicProgramInput<BUniqueControls> dc_setup(argc, argv, "BUnique", controls);

      if (controls.shouldShowHelp()) {
         ShowBUniqueHelp();
         return 0;
      }

      if (controls.getShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         BUniqueTests::RunBUniqueTests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input cells provided");
      }

      for (const auto& input : dc_setup.getInputList()) {
         OutputResult(MakeBUnique(input.getLatticeType(), input.getCell(), controls.getAngleTolerance()));
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
