#ifndef HELPCMDINVERSE_H
#define HELPCMDINVERSE_H

// HelpCmdInverse.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowCmdInverseHelp() {
   ShowProgramHeader("CmdInverse -- HELP");
   static const char* const lines[] = {
      "; CmdInverse -- the reciprocal cell",
      ";",
      "; WHAT IT DOES",
      ";   Computes the reciprocal cell a*, b*, c*, alpha*, beta*, gamma* of the",
      ";   cell as entered (lengths in 1/length; no factor of 2 pi). The letters",
      ";   I and F are exchanged; other letters are kept.",
      ";   Caution: for a centered cell this is the reciprocal of the conventional",
      ";   cell, which is not a cell of the reciprocal lattice with that letter.",
      ";   For example I 10 10 10 90 90 90 gives F 0.1 0.1 0.1 90 90 90, but the",
      ";   reciprocal lattice of that I lattice is F 0.2 0.2 0.2 90 90 90. For a",
      ";   correct result enter a primitive (P) cell.",
      ";",
      "; OUTPUT",
      ";   <lattice> a* b* c* alpha* beta* gamma*",
      ";   Example:  P 10 12 14 80 85 95  ->",
      ";   P 0.1009321 0.0850826 0.0729280 100.5230803 95.9848176 84.0151824",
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

#endif // HELPCMDINVERSE_H
