#include <iostream>
#include <stdexcept>
#include <string>

#include "CenteringMatrices.h"
#include "CmdPrimControls.h"
#include "CmdPrimTests.h"
#include "HelpCmdPrim.h"
#include "LRL_Cell.h"
#include "LRL_Vector3.h"
#include "LRL_WriteLatticeData.h"
#include "ProgramSetup.h"

int main(int argc, char* argv[]) {
   std::cout << "; To Primitive" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdPrimControls controls;
      const BasicProgramInput<CmdPrimControls> dc_setup(argc, argv, "CmdPrim", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdPrimHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdPrimTests::RunCmdPrimTests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      LRL_WriteLatticeData writercout;
      writercout.SetPrecision(4);

      for (const auto& input : dc_setup.getInputList()) {
         const std::string lattice(input.getLatticeType());
         const LRL_Cell cell = input.getCell();
         const Matrix_3x3 M = CenteringMatrices::ForLattice(lattice, cell);
         const LRL_Cell primitive = CenteringMatrices::ApplyToCell(M, cell);

         std::string line = writercout.WriteLatticeAndCell("P", primitive);
         while (!line.empty() && (line.back() == '\n' || line.back() == '\r' || line.back() == ' '))
            line.pop_back();
         std::cout << line << "  " << CenteringMatrices::ToString(M) << std::endl;
         if (CenteringMatrices::IsRhombohedralLetter(lattice)
            && !LRL_Cell::IsRhomobhedralAsHex(cell)
            && !CenteringMatrices::IsRhombohedralSetting(cell)) {
            std::cout << "; note: lattice " << lattice
               << " cell is in neither the hexagonal nor the rhombohedral setting;"
               << " it is taken as already primitive" << std::endl;
         }
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
