#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "CmdScaleControls.h"
#include "CmdScaleTests.h"
#include "DC7u.h"
#include "FileOperations.h"
#include "HelpCmdScale.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"
#include "ProgramSetup.h"
#include "RI.h"
#include "S6.h"
#include "V7.h"
#include "WebIO.h"

template<typename T>
static T Scale(const double scale, const T& t) {
   return scale * t / t.norm();
}

template<typename T>
static void Output(const double scaleFactor, const T& t, const std::string& label) {
   std::cout << T::GetName() + " " << Scale<T>(scaleFactor, t) << " " + label << std::endl;
}

static void ScaleByS6(const std::vector<LatticeCell>& inputList) {
   if (inputList.empty()) return;
   const double scaleFactor = S6(inputList[0].getCell()).norm();
   std::string label =  "REFERENCE";
   for (const auto& i : inputList) {
      const S6 s6(i.getCell());
      const S6 newS6 = s6 * scaleFactor / s6.norm();
      std::cout << S6::GetName() + " " << newS6 << label << std::endl;
      label = " scaled in S6";
   }
}

static void ScaleByVolume(const std::vector<LatticeCell>& inputList) {
   if (inputList.empty()) return;
   const double scaleFactor = LRL_Cell(inputList[0].getCell()).Volume();
   std::string label = "REFERENCE";
   for (const auto& i : inputList) {
      const LRL_Cell cell(i.getCell());
      const double cellV = cell.Volume();
      const double linearRatio = pow(scaleFactor / cellV, 1.0 / 3.0);
      std::cout << i.getLatticeType() + " " 
         << LRL_Cell_Degrees(cell * linearRatio) << label << std::endl;
      label = " scaled by volume";
   }
}

static void ProcessInputs(const std::vector<LatticeCell>& inputList, const CmdScaleControls& controls) {

   if (inputList.empty()) return;

   if (controls.getScaleType() == "S6")
   {
      ScaleByS6(inputList);
   }
   else if (controls.getScaleType() == "V" || controls.getScaleType() == "VOLUME")
   {
      ScaleByVolume(inputList);
   }
}

int main(int argc, char* argv[]) {
   std::cout << "; Scale Vectors" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      WebIO webio(argc, argv, "CmdScale", 0);

      CmdScaleControls controls;
      controls.setWebRun(webio.m_hasWebInstructions);

      // Dec 2026: the command line is read as controls (TYPE is positional,
      // so "CmdScale S6" is TYPE S6), then the input
      const BasicProgramInput<CmdScaleControls> dc_setup(argc, argv, "CmdScale", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdScaleHelp();
         return 0;
      }

      if (controls.shouldRunTests()) {
         CmdScaleTests::RunCmdScaleTests(controls);
         return 0;
      }

      if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      std::cout << "; Number of input vectors read: " << dc_setup.getInputList().size() << std::endl;

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      ProcessInputs(dc_setup.getInputList(),controls);

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}