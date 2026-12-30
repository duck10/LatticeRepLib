#ifndef HELPCMDTOV7_H
#define HELPCMDTOV7_H

// HelpCmdToV7.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowCmdToV7Help() {
   ShowProgramHeader("CmdToV7 -- HELP");
   static const char* const lines[] = {
      "; CmdToV7 -- convert cells to the V7 representation",
      ";",
      "; WHAT IT DOES",
      ";   The cell is first made primitive (using its lattice letter) and",
      ";   Niggli-reduced. V7 is then",
      ";      a, b, c          the edges of the Niggli-reduced cell,",
      ";      1/a*, 1/b*, 1/c* the reciprocals of the edges of the Niggli-reduced",
      ";                       reciprocal cell,",
      ";      V^(1/3)          the cube root of the primitive cell volume.",
      ";   So V7 depends only on the lattice, not on the cell or setting entered.",
      ";",
      "; OUTPUT",
      ";   V7  a b c 1/a* 1/b* 1/c* V^(1/3)",
      ";   Example:  P 10 12 14 80 85 95  ->",
      ";   V7    10.000    12.000    14.000    13.712    11.753     9.908    11.791",
      ";   I 10 10 10 90 90 90 gives 8.660 8.660 8.660 7.071 7.071 7.071 7.937",
      ";   (the primitive cell of the I lattice, volume 500).",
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

#endif // HELPCMDTOV7_H
