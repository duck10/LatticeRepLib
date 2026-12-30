#ifndef HELPCMDTOP3_H
#define HELPCMDTOP3_H

// HelpCmdToP3.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowCmdToP3Help() {
   ShowProgramHeader("CmdToP3 -- HELP");
   static const char* const lines[] = {
      "; CmdToP3 -- convert cells to the P3 representation",
      ";",
      "; WHAT IT DOES",
      ";   P3 is three 2-D points, one per edge:",
      ";      (a cos(alpha), a sin(alpha)), (b cos(beta), b sin(beta)),",
      ";      (c cos(gamma), c sin(gamma))",
      ";   Each line also gives the P3 distance (the Euclidean distance between",
      ";   the six numbers) from the first input cell.",
      ";   The cell is converted as entered: the lattice letter is ignored and",
      ";   the cell is not reduced.",
      ";",
      "; OUTPUT",
      ";   P3 ((x1, y1), (x2, y2), (x3, y3))  dist from first cell D",
      ";   Example:  P 10 12 14 80 85 95  ->",
      ";   P3 ((1.73648, 9.84808), (1.04587, 11.9543), (-1.22018, 13.9467))  dist from first cell 0",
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

#endif // HELPCMDTOP3_H
