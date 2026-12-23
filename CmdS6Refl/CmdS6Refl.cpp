// CmdS6Refl.cpp -- the distinct S6 reflections of each input cell
//

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "CmdS6ReflControls.h"
#include "CmdS6ReflTests.h"
#include "HelpCmdS6Refl.h"
#include "LatticeCell.h"
#include "ProgramSetup.h"
#include "S6.h"

void PrintReflections(const std::vector<S6>& reflections) {
   for (size_t i = 0; i < reflections.size(); ++i) {
      std::cout << "S6 " << reflections[i] << "  " << i << std::endl;
   }
}

int main(int argc, char* argv[])
{
   std::cout << "; CmdS6Refl -- S6 reflections" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdS6ReflControls controls(argc, argv);
      const BasicProgramInput<CmdS6ReflControls> dc_setup("CmdS6Refl", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdS6ReflHelp();
         return 0;
      }

      if (controls.getShowControls()) {
         std::cout << controls << std::endl;
      }

      const std::vector<LatticeCell>& inputList = dc_setup.getInputList();
      if (controls.shouldRunTests()) {
         CmdS6ReflTests::RunCmdS6ReflTests(controls);
         if (inputList.empty()) return 0;
      }
      else if (inputList.empty()) {
         throw std::runtime_error("; No input cells provided");
      }

      std::cout << "; S6 reflections" << std::endl;
      for (size_t i = 0; i < inputList.size(); ++i) {
         std::cout << "; input " << inputList[i].GetInput() << std::endl;
         PrintReflections(DistinctReflections(PrimitiveS6(inputList[i]), controls.getDelta()));
      }
      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
