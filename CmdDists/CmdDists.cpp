#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <sstream>
#include <vector>

#include "CmdDistsControls.h"
#include "CmdDistsDistances.h"
#include "CmdDistsTests.h"
#include "HelpCmdDists.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "LRL_DataToSVG.h"
#include "PrintTable.h"
#include "ProgramSetup.h"

inline void PrintModifiedTable(const PrintTable& tbl, const bool labelColumns, const char rowSeparator, const std::string& colSeparator) {
   PrintTable tblX(tbl);
   tblX.SetNumberColumns(labelColumns);
   tblX.SetRowSeparator(rowSeparator);
   tblX.SetColumnSeparator(colSeparator);
   std::cout << std::endl;
   std::cout << tblX << std::endl;
}

inline std::string DoubleToSting(const double d, const int precision = 3) {
   std::stringstream sst;
   sst << std::fixed << std::setprecision(precision) << d;
   return sst.str();
}

int main(int argc, char* argv[]) {
   std::cout << "; CmdDists, calculate distances" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdDistsControls controls;
      const BasicProgramInput<CmdDistsControls> dc_setup(argc, argv, "CmdDists", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdDistsHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdDistsTests::RunCmdDistsTests(controls);
         if (dc_setup.getInputList().size() < 2) {
            return 0;
         }
      }

      if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      if (dc_setup.getInputList().size() < 2) {
         throw std::runtime_error("; CmdDists requires at least 2 cells input");
      }

      std::vector<CmdDistsDistances::PreparedCell> cells;
      for (const auto& input : dc_setup.getInputList()) {
         cells.emplace_back(CmdDistsDistances::Prepare(input.getLatticeType(), input.getCell()));
      }

      PrintTable table(dc_setup.getInputList().size(), 8, 12);
      table.insert_left(0, 0, "; ordinals  ");
      table.insert_left(0, 1, "G6-Euclid");
      table.insert_left(0, 2, "NCDist");
      table.insert_left(0, 3, "CS6Dist ||");
      table.insert_left(0, 4, " ordinals");
      table.insert_left(0, 5, "G6-Euclid");
      table.insert_left(0, 6, "NCDist");
      table.insert_left(0, 7, "CS6Dist");

      for (size_t i = 0; i < dc_setup.getInputList().size() - 1; ++i) {
         const CmdDistsDistances::Distances rolling = CmdDistsDistances::Between(cells[i], cells[i + 1]);
         const CmdDistsDistances::Distances toFirst = CmdDistsDistances::Between(cells[0], cells[i + 1]);

         const std::string ordinal1 = LRL_DataToSVG("; ", i + 1) + "-" + LRL_DataToSVG(i + 2);
         const std::string ordinal2 = LRL_DataToSVG("1-", i + 2);

         table.insert_center(i + 1, 0, ordinal1);
         table.insert_center(i + 1, 4, ordinal2);
         table.insert_center(i + 1, 1, DoubleToSting(rolling.euclid));
         table.insert_center(i + 1, 2, DoubleToSting(rolling.ncdist) + " ");
         table.insert_center(i + 1, 3, DoubleToSting(rolling.cs6dist) + " ||");
         table.insert_center(i + 1, 5, DoubleToSting(toFirst.euclid));
         table.insert_center(i + 1, 6, DoubleToSting(toFirst.ncdist) + " ");
         table.insert_center(i + 1, 7, DoubleToSting(toFirst.cs6dist) + " ");
      }

      std::cout << "<pre style=\"font-size: 105%; line-height: 60%; display:inline;\" >;";
      PrintModifiedTable(table, false, '\0', " ");

      std::cout << ";.......... input.cells ................"
         "........................ ordinals ....." << std::endl;
      for (size_t i = 0; i < cells.size(); ++i) {
         std::cout
            << "  " + cells[i].lattice
            << std::fixed << std::setprecision(3)
            << LRL_Cell_Degrees(cells[i].cell) << "    " << i + 1 << std::endl;
      }
      std::cout << ";</pre>" << std::endl;

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
