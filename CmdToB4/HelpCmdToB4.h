#ifndef HELPCMDTOB4_H
#define HELPCMDTOB4_H

// HelpCmdToB4.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowCmdToB4Help() {
   ShowProgramHeader("CmdToB4 -- HELP");
   static const char* const lines[] = {
      "; CmdToB4 -- convert cells to the B4 representation",
      ";",
      "; WHAT IT DOES",
      ";   B4 is the four edge vectors a, b, c and d = -(a+b+c) in Cartesian",
      ";   coordinates: a along x, b in the x-y plane.",
      ";   The cell is converted as entered: the lattice letter is ignored and",
      ";   the cell is not reduced.",
      ";",
      "; OUTPUT",
      ";   For each cell: the cell, then the four vectors and their lengths.",
      ";   Example:  P 10 12 14 80 85 95  ->",
      ";   P     10.000    12.000    14.000    80.000    85.000    95.000",
      ";   ; a: 10 0 0",
      ";   ; b: -1.04587 11.9543 0",
      ";   ; c: 1.22018 2.54711 13.7122",
      ";   ; d: -10.1743 -14.5014 -13.7122",
      ";   ; B4 lengths   10 12 14 22.4016",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma  (angles in degrees),",
      ";   or G6 g1 ... g6, or S6 s1 ... s6, or RANDOM.",
      ";   Example:  P 10 12 14 80 85 95",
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

#endif // HELPCMDTOB4_H
