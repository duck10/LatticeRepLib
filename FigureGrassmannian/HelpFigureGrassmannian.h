#ifndef HELPFIGUREGRASSMANNIAN_H
#define HELPFIGUREGRASSMANNIAN_H

// HelpFigureGrassmannian.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowFigureGrassmannianHelp() {
   ShowProgramHeader("FigureGrassmannian -- HELP");
   static const char* const lines[] = {
      "; FigureGrassmannian -- draw orthorhombic cell shapes on an eighth of a sphere",
      ";",
      "; WHAT IT DRAWS",
      ";   For an orthorhombic cell, S6 = (0, 0, 0, -a^2, -b^2, -c^2), so the cell is",
      ";   described by (a^2, b^2, c^2). Dividing by its length removes the size of",
      ";   the cell and leaves its shape: a point on the eighth of a sphere where",
      ";   all three coordinates are positive. Each input cell is drawn as a dot there.",
      ";   The axes are labeled s4 = a.d, s5 = b.d, s6 = c.d.",
      ";",
      ";   Solid arcs: the edges of the eighth-sphere, where one of a, b, c is 0.",
      ";   Dashed arcs: cells with two equal edges (a = b, b = c, or a = c); they",
      ";   cross at the cubic point a = b = c.",
      ";",
      ";   Only s4, s5, s6 are used. For a cell that is not orthorhombic (s1, s2 or",
      ";   s3 not 0) the dot ignores s1, s2, s3; a warning is printed.",
      ";",
      "; OUTPUT",
      ";   One SVG file, named FG_<date and time>.svg, with all the cells.",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma",
      ";   Example:  P 10 11 12 90 90 90",
      ";   Finish input with:  end",
      ";",
      "; CONTROL KEYWORDS (enter before 'end')",
      ";",
      ";   HELP  or  ?",
      ";      Show this message.",
      ";",
      ";   TEST [n1 n2 ...]",
      ";      Run the self-tests. Input cells, if any, are processed afterwards.",
      ";      TEST alone (or TEST 0) runs all tests; TEST 2 runs only test 2;",
      ";      TEST 1 3 runs tests 1 and 3. TEST may be repeated on several lines.",
      ";      TEST 999 lists the tests.",
      ";",
      ";   SHOW",
      ";      Print the control settings.",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPFIGUREGRASSMANNIAN_H
