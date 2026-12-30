#ifndef HELPCMDDELONE_H
#define HELPCMDDELONE_H

// HelpCmdDelone.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowCmdDeloneHelp() {
   ShowProgramHeader("CmdDelone -- HELP");
   static const char* const lines[] = {
      "; CmdDelone -- Selling (Delone) reduction",
      ";",
      "; WHAT IT DOES",
      ";   The cell is first made primitive (using its lattice letter), then",
      ";   Selling-reduced: written as S6 = (b.c, a.c, a.b, a.d, b.d, c.d),",
      ";   d = -(a+b+c), and transformed until all six scalars are <= 0.",
      ";   The result is not put in a standard order: other orderings of the",
      ";   same six scalars describe the same reduced cell.",
      ";",
      "; OUTPUT",
      ";   S  s1 s2 s3 s4 s5 s6",
      ";   Example:  P 10 12 14 80 85 95  ->",
      ";   S  -29.17289 -154.62530 -104.36842 -77.33951 -10.45869 -12.20180",
      ";   I 10 10 10 90 90 90 gives all six scalars -25.",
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

#endif // HELPCMDDELONE_H
