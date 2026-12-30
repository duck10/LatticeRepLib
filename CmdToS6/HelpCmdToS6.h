#ifndef HELPCMDTOS6_H
#define HELPCMDTOS6_H

// HelpCmdToS6.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowCmdToS6Help() {
   ShowProgramHeader("CmdToS6 -- HELP");
   static const char* const lines[] = {
      "; CmdToS6 -- convert cells to the S6 (Selling) representation",
      ";",
      "; WHAT IT DOES",
      ";   S6 = (s1..s6) = (b.c, a.c, a.b, a.d, b.d, c.d), with d = -(a+b+c).",
      ";   In terms of G6: s1 = g4/2, s2 = g5/2, s3 = g6/2,",
      ";      s4 = -(2 g1 + g5 + g6)/2, s5 = -(2 g2 + g4 + g6)/2, s6 = -(2 g3 + g4 + g5)/2.",
      ";   The cell is converted as entered: the lattice letter is ignored and",
      ";   the cell is not reduced. (CmdDelone gives the Selling-reduced S6.)",
      ";",
      "; OUTPUT",
      ";   S6  s1 s2 s3 s4 s5 s6",
      ";   Example:  P 10 12 14 80 85 95  ->",
      ";   S6  29.17289  12.20180 -10.45869 -101.74311 -162.71420 -237.37470",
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

#endif // HELPCMDTOS6_H
