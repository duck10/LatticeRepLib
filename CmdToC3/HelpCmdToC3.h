#ifndef HELPCMDTOC3_H
#define HELPCMDTOC3_H

// HelpCmdToC3.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowCmdToC3Help() {
   ShowProgramHeader("CmdToC3 -- HELP");
   static const char* const lines[] = {
      "; CmdToC3 -- convert cells to the C3 representation",
      ";",
      "; WHAT IT DOES",
      ";   C3 writes the six Selling scalars S6 = (s1..s6) = (b.c, a.c, a.b, a.d, b.d, c.d)",
      ";   as three complex numbers, each pairing a scalar with its opposite:",
      ";      c1 = s1 + i s4    c2 = s2 + i s5    c3 = s3 + i s6",
      ";   The input cell is converted as given; it is not reduced first.",
      ";",
      "; OUTPUT",
      ";   C3  (s1,s4) (s2,s5) (s3,s6)   -- each pair is (real part, imaginary part)",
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

#endif // HELPCMDTOC3_H
