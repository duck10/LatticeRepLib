// SVD -- singular value decomposition of a set of lattice vectors
//

#include <iostream>
#include <stdexcept>

#include "HelpSVD.h"
#include "ProgramSetup.h"
#include "rhrand.h"
#include "S6.h"
#include "SVDControls.h"
#include "SVDTests.h"

int main(int argc, char* argv[]) {
   std::cout << "; SVD" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      SVDControls controls;
      const BasicProgramInput<SVDControls> dc_setup(argc, argv, "SVD", controls);

      if (controls.shouldShowHelp()) {
         ShowSVDHelp();
         return 0;
      }

      if (controls.getShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         SVDTests::RunSVDTests(controls);
         // the tests draw random numbers; restart the generators so that
         // TYPE DC7 and DC13 give the same cells as a run without TEST
         S6::SetSeed(controls.getRandomSeed());
         SharedRHrand().srandom(controls.getRandomSeed());
      }

      const SVDSettings settings(controls);
      Matrix rows;
      if (settings.type == "S6") {
         if (dc_setup.getInputList().empty()) {
            if (!controls.shouldRunTests()) {
               throw std::runtime_error("; No input vectors provided");
            }
            return 0;
         }
         rows = RowsFromInputCells(dc_setup.getInputList(), settings.reduce, true);
      }
      else {
         if (!dc_setup.getInputList().empty()) {
            std::cout << "; Note: TYPE " << settings.type << " uses random cells; the input cells are ignored" << std::endl;
         }
         rows = RowsFromRandomCells(settings.type, settings.count);
      }

      if (settings.center) {
         OutputMean(rows);
         rows = CenterRows(rows);
      }
      OutputSVD(ComputeSVD(rows));

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
