#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "CmdInverseControls.h"
#include "CmdInverseTests.h"
#include "HelpCmdInverse.h"
#include "LRL_Cell.h"
#include "LRL_StringTools.h"
#include "LRL_WriteLatticeData.h"
#include "ProgramSetup.h"

static std::string UpdateInverseLatticeTypeToInverseType(const std::string& lattice) {
   if (LRL_StringTools::strToupper(lattice) == "F") return "I";
   else if (LRL_StringTools::strToupper(lattice) == "I") return "F";
   else return lattice;
}

int main(int argc, char* argv[]) {
   std::cout << "; ToInverse (to reciprocal cell)" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdInverseControls controls;
      const BasicProgramInput<CmdInverseControls> dc_setup(argc, argv, "CmdInverse", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdInverseHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdInverseTests::RunCmdInverseTests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      LRL_WriteLatticeData writercout;
      writercout.SetPrecision(7);

      for (const auto& input : dc_setup.getInputList()) {
         const std::string lattice(UpdateInverseLatticeTypeToInverseType(input.getLatticeType()));
         const LRL_Cell inverse(input.getCell().Inverse());
         std::cout << writercout.WriteLatticeAndCell(lattice, inverse);
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}