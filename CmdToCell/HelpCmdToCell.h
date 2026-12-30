#ifndef HELPCMDTOCELL_H
#define HELPCMDTOCELL_H

// HelpCmdToCell.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowCmdToCellHelp() {
   ShowProgramHeader("CmdToCell -- HELP");
   static const char* const lines[] = {
      "; CmdToCell -- convert input to cell parameters",
      ";",
      "; WHAT IT DOES",
      ";   Writes each input as a b c alpha beta gamma (angles in degrees).",
      ";   A cell entered with a lattice letter keeps its letter (P A B C I F H R);",
      ";   G6, S6 and other vector input is written with P. Nothing is reduced or",
      ";   made primitive.",
      ";",
      "; OUTPUT",
      ";   <lattice> a b c alpha beta gamma",
      ";   Example:  G6 100 144 196 58.346 24.404 -20.917  ->",
      ";   P    10.000    12.000    14.000    80.000    85.000    95.000",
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

#endif // HELPCMDTOCELL_H
