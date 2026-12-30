#ifndef HELPCMDTODC_H
#define HELPCMDTODC_H

// HelpCmdToDC.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowCmdToDCHelp() {
   ShowProgramHeader("CmdToDC -- HELP");
   static const char* const lines[] = {
      "; CmdToDC -- convert cells to DC, the 13 squared Dirichlet-cell distances",
      ";",
      "; WHAT IT DOES",
      ";   Each cell is Niggli reduced. The Dirichlet (Voronoi, Wigner-Seitz) cell",
      ";   of the lattice is found from the planes at the midpoints of 13 lattice",
      ";   vectors of the reduced cell (edges a, b, c):",
      ";      3 edges          a, b, c",
      ";      6 face diagonals a+-b, a+-c, b+-c",
      ";      4 body diagonals a+b+c, a+b-c, a-b+c, -a+b+c",
      ";   CmdToDC prints the squares of those 13 lengths, sorted (smallest first).",
      ";   CmdToD13 prints the lengths themselves. CmdToU prints the 7 of them",
      ";   from which the reduced cell can be recovered.",
      ";",
      "; OUTPUT",
      ";   DC  v1 ... v13   -- squared lengths, ascending",
      ";",
      "; REFERENCE",
      ";   H. J. Bernstein, L. C. Andrews and M. Xerri (2023). An invertible",
      ";   seven-dimensional Dirichlet cell characterization of lattices.",
      ";   Acta Cryst. A79, 369-380. https://doi.org/10.1107/S2053273323003121",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or S6 s1 ... s6, or G6 g1 ... g6, or RANDOM.",
      ";   Example:  P 10 11 12 90 100 90",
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

#endif // HELPCMDTODC_H
