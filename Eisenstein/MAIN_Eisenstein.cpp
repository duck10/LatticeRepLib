// Eisenstein -- reduce cells to the shortest edges (minimum trace) by
// applying matrices from a chosen set, with no other goal, to test and time
// sets of matrices against Niggli reduction. See HelpEisenstein.h.

#include <cstddef>
#include <exception>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "EisensteinCompare.h"
#include "EisensteinControls.h"
#include "EisensteinPlot.h"
#include "EisensteinReduce.h"
#include "EisensteinTests.h"
#include "G6.h"
#include "HelpEisenstein.h"
#include "LatticeCell.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "ProgramSetup.h"
#include "WebIO.h"

int main(int argc, char* argv[]) {
   const std::string programName("Eisenstein");
   std::cout << "; Eisenstein reduction: shortest edges by matrix moves" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      EisenControls controls;
      const BasicProgramInput<EisenControls> dc_setup(argc, argv, programName, controls);
      const EisensteinSettings& settings = controls.getSettings();

      if (controls.shouldShowHelp()) {
         ShowEisensteinHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         EisensteinTests::RunEisensteinTests(controls);
      }

      if (settings.batchCells > 0) {
         EisensteinCompare::RunBatch(settings);
      }

      const std::vector<LatticeCell>& inputList = dc_setup.getInputList();
      const size_t numInputs = inputList.size();
      if (numInputs == 0) {
         if (!controls.shouldRunTests() && settings.batchCells == 0) {
            std::cout << "; No input cells" << std::endl;
         }
         return 0;
      }

      WebIO webio(argc, argv, programName, numInputs);
      webio.CreateFilenamesAndLinks(numInputs, controls.getPrefix());

      for (size_t inputIndex = 0; inputIndex < numInputs; ++inputIndex) {
         const LRL_Cell cell = inputList[inputIndex].getCell();
         const G6 g6cell = cell;

         std::cout << std::endl << std::string(80, '=') << std::endl;
         std::cout << "; Input " << (inputIndex + 1) << " of " << numInputs << std::endl;
         std::cout << "; Input cell (P) " << LRL_Cell_Degrees(cell) << std::endl;
         std::cout << "; Input cell (G6) " << g6cell << std::endl;
         std::cout << "; Input trace " << std::setprecision(8)
            << EisensteinReduction::TraceOfG6(g6cell) << std::defaultfloat << std::endl;

         const EisensteinCompare::OneCellComparison comparison =
            EisensteinCompare::CompareOneCell(g6cell, settings);
         EisensteinCompare::PrintOneCellComparison(comparison, settings);

         std::cout << std::endl << "; Eisenstein graphics file "
            << webio.m_FullfileNameList[inputIndex] << std::endl;
         GenerateTracePlot(comparison.niggli, webio.m_FileNameList[inputIndex],
            settings.maxTraces, settings.title);
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
