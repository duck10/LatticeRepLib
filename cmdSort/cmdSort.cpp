#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "C3.h"
#include "cmdSortControls.h"
#include "cmdSortTests.h"
#include "HelpcmdSort.h"
#include "ProgramSetup.h"
#include "S6.h"

int main(int argc, char* argv[]) {
   std::cout << "; Various sortings" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      cmdSortControls controls;
      const BasicProgramInput<cmdSortControls> dc_setup(argc, argv, "cmdSort", controls);

      if (controls.shouldShowHelp()) {
         ShowcmdSortHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         cmdSortTests::RuncmdSortTests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      const std::vector<LatticeCell>& inputList = dc_setup.getInputList();
      if (inputList.empty()) return 0;

      const std::string& sorter = controls.getSortType();
      if (sorter.empty()) {
         throw std::runtime_error("; No sort selected: enter SORT SEQ, SORT C3 or SORT RI");
      }
      std::cout << "; sort selected = " << sorter << std::endl;

      if (sorter == "SEQ") {
         std::vector<S6> v;
         for (const auto& input : inputList) {
            v.push_back(S6(input.getCell()));
         }
         const std::vector<S6> vv = FindNearestReflection(v);
         for (const auto& s : vv) {
            std::cout << "S6 " << s << std::endl;
         }
      }
      else if (sorter == "C3") {
         // sort, convert to fundamental unit, for C3; return S6
         for (const auto& input : inputList) {
            std::cout << "S6 " << S6(C3::ConvertToFundamentalUnit(input.getCell())) << std::endl;
         }
      }
      else {
         std::cout << "; SORT " << sorter << " is not implemented yet" << std::endl;
      }
      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
