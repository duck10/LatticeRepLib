#ifndef HELPCMDTOG6_H
#define HELPCMDTOG6_H

// HelpCmdToG6.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowCmdToG6Help() {
   ShowProgramHeader("CmdToG6 -- HELP");
   static const char* const lines[] = {
      "; CmdToG6 -- convert cells to the G6 representation",
      ";",
      "; WHAT IT DOES",
      ";   G6 = (g1..g6) = (a.a, b.b, c.c, 2 b.c, 2 a.c, 2 a.b)",
      ";      = (a^2, b^2, c^2, 2bc cos(alpha), 2ac cos(beta), 2ab cos(gamma))",
      ";   The cell is converted as entered: the lattice letter is ignored and",
      ";   the cell is not reduced. (CmdToV7 and CmdDelone make it primitive.)",
      ";",
      "; OUTPUT",
      ";   G6  g1 g2 g3 g4 g5 g6",
      ";   Example:  P 10 12 14 80 85 95  ->",
      ";   G6   100.000   144.000   196.000    58.346    24.404   -20.917",
      ";   I 10 10 10 90 90 90 gives G6 100 100 100 0 0 0, the G6 of the",
      ";   I-centered cell itself, not of its primitive cell.",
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

#endif // HELPCMDTOG6_H
