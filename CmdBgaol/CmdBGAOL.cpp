#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Bgaol.h"
#include "CmdBgaolControls.h"
#include "HelpBgaol.h"
#include "TestBgaol.h"
#include "LatticeCell.h"
#include "LRL_Cell.h"
#include "ProgramSetup.h"
#include "WebIO.h"

void proc_bgaol(Bgaol::Program& bgaol, const LatticeCell& cell, const BgaolControls& controls) {
   const double radiansToDegrees = 45.0 / std::atan(1.0);
   const LRL_Cell lrlCell = cell.getCell();

   double cv[6];
   cv[0] = lrlCell[0];
   cv[1] = lrlCell[1];
   cv[2] = lrlCell[2];
   cv[3] = lrlCell[3] * radiansToDegrees;
   cv[4] = lrlCell[4] * radiansToDegrees;
   cv[5] = lrlCell[5] * radiansToDegrees;

   double ce[6];
   controls.getErrors(ce);

   const std::string lattice = cell.getLatticeType();
   const char latsym = lattice.empty() ? 'P' : lattice[0];

   Bgaol::RunOptions options;
   options.compact = controls.showCompactOutput();
   options.search = controls.getSearchConstants();

   std::cout << ";BGAOL output:" << std::endl;
   bgaol.AnalyzeSuppliedCell(latsym, cv, ce, options);
}

int main(int argc, char* argv[])
{
   std::cout << "; CmdBgaol" << std::endl;

   try {
      WebIO webio(argc, argv, "CmdBgaol.", 0);

      BgaolControls controls;
      controls.setWebRun(webio.m_hasWebInstructions);

      const BasicProgramInput<BgaolControls> dc_setup("CmdBgaol", controls);

      if (controls.shouldShowHelp()) {
         ShowBgaolHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         RunBgaolTests(controls);
         return 0;
      }

      if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      // Changed search constants are always reported, so that output made
      // with them is never mistaken for output made with the Fortran values
      if (!controls.getSearchConstants().IsDefault()) {
         std::cout << controls.describeSearchConstants();
      }

      Bgaol::Program bgaol(std::cout);

      for (const auto& input : dc_setup.getInputList()) {
         if (controls.shouldShowDetails())
         {
            std::cout << ";CmdBgaol " << input;
         }
         proc_bgaol(bgaol, input, controls);
      }

      return 0;
   }

   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
