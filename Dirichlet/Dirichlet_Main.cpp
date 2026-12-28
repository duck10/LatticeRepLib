
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "Dirichlet.h"
#include "DirichletControls.h"
#include "DirichletTests.h"
#include "HelpDirichlet.h"
#include "LatticeCell.h"
#include "ProgramSetup.h"
#include "WebIO.h"

int main(int argc, char* argv[]) {
   std::cout << "; Dirichlet (Voronoi) cells" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      WebIO webio(argc, argv, "Dirichlet", 0);

      DirichletControls controls;
      controls.setHasWebInput(webio.m_hasWebInstructions);
      const WebFileBlockProgramInput<DirichletControls> dc_setup(argc, argv, "Dirichlet", 0, controls);

      if (controls.shouldShowHelp()) {
         ShowDirichletHelp();
         return 0;
      }

      if (controls.getShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         DirichletTests::RunDirichletTests(controls);
      }

      const size_t blockstart = dc_setup.getBlockStart();
      const size_t blocksize = dc_setup.getBlockSize();
      const std::vector<LatticeCell>& inputList = dc_setup.getInputList();

      for (size_t whichCell = blockstart;
         whichCell < inputList.size() && whichCell < blockstart + blocksize; ++whichCell) {
         const DirichletCell dirichletCell(inputList[whichCell], controls.getSettings());
         if (controls.getSettings().printVertices) {
            for (const std::string& line : dirichletCell.VerticesAsText()) {
               std::cout << line << std::endl;
            }
         }
         const std::string svg = Dirichlet::HandleOneCell(dirichletCell);
         dc_setup.writeOutputFile(svg, whichCell);
      }
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }

   return 0;
}

// 24 vertices in a Tetrakaidecahedron. It's a 14-sided polyhedron

/*
Bard.google.com says: (which is wrong for cubic)
Truncated Octahedron (Simple Cubic and FCC Lattices): 24 vertices
Rhombic Dodecahedron (BCC Lattice): 14 vertices
Hexagonal Prism (HCP Lattice): 14 vertices
Tetrakaidecahedron (Kelvin Cell, Diamond Lattice): 24 vertices

wikipedia
FCC The truncated octahedron has 14 faces (8 regular hexagons and 6 squares), 36 edges, and 24 vertices. 

the rhombic dodecahedron is a convex polyhedron with 12 congruent rhombic faces. It has 24 edges, and 14 vertices of 2 types.

Hexagonal Prism 12 vertices

i got 14 for FCC
i got 8 for hexagonal prism
i got 14 for random
i got 6 for P cubic
*/
