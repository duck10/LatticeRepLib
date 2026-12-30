#ifndef HELPCMDVOLUME_H
#define HELPCMDVOLUME_H

// HelpCmdVolume.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowCmdVolumeHelp() {
   ShowProgramHeader("CmdVolume -- HELP");
   static const char* const lines[] = {
      "; CmdVolume -- print each cell and its volume",
      ";",
      "; WHAT IT DOES",
      ";   V = abc sqrt(1 - cos^2(alpha) - cos^2(beta) - cos^2(gamma)",
      ";                 + 2 cos(alpha) cos(beta) cos(gamma))",
      ";   The volume is that of the cell as entered: for a centered cell it is",
      ";   the volume of the centered cell, not of the primitive cell.",
      ";",
      "; OUTPUT",
      ";   <lattice> a b c alpha beta gamma  Volume = V",
      ";   Example:  P 10 12 14 80 85 95  ->",
      ";     P    10.000    12.000    14.000    80.000    85.000    95.000   Volume = 1639.2",
      ";   I 10 10 10 90 90 90 gives Volume = 1000 (the primitive cell is 500).",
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

#endif // HELPCMDVOLUME_H
