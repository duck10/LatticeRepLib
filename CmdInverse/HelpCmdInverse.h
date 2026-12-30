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
      ";   Gives the conventional cell of the reciprocal lattice (lengths in",
      ";   1/length; no factor of 2 pi). With a*, b*, c* the edges of the",
      ";   reciprocal of the cell as entered, and its angles unchanged:",
      ";",
      ";      In            Out   Edges of the output cell",
      ";      ------------  ----  ---------------------------------",
      ";      P             P     a*, b*, c*",
      ";      I             F     2a*, 2b*, 2c*",
      ";      F             I     2a*, 2b*, 2c*",
      ";      C             C     2a*, 2b*, c*",
      ";      A             A     a*, 2b*, 2c*",
      ";      B             B     2a*, b*, 2c*",
      ";      R or H (hex)  same  2/a, 2/a, 3/c, angles 90 90 120",
      ";      R or H (rho)  same  a*, b*, c*",
      ";",
      ";   (hex) is the hexagonal setting, a = b and angles 90 90 120.",
      ";   (rho) is the rhombohedral setting, a = b = c and alpha = beta = gamma;",
      ";   that cell is primitive, and its reciprocal is again rhombohedral.",
      ";",
      ";   The edges are lengthened because the reciprocal lattice of a centered",
      ";   lattice has fewer points than the lattice of the reciprocal cell: for",
      ";   I 10 10 10 90 90 90 the reciprocal lattice is F 0.2 0.2 0.2 90 90 90.",
      ";   Every result is checked against the reciprocal of the primitive cell.",
      ";   For any other letter or setting the output is the reciprocal of the",
      ";   primitive cell, with letter P and a note.",
      ";",
      "; OUTPUT",
      ";   <lattice> a* b* c* alpha* beta* gamma*",
      ";   Example:  P 10 12 14 80 85 95  ->",
      ";   P 0.1009321 0.0850826 0.0729280 100.5230803 95.9848176 84.0151824",
      ";   I 10 10 10 90 90 90  ->",
      ";   F 0.2000000 0.2000000 0.2000000 90.0000000 90.0000000 90.0000000",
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
