#ifndef HELPCMDPATH_H
#define HELPCMDPATH_H

// HelpCmdPath.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowCmdPathHelp() {
   ShowProgramHeader("CmdPath -- HELP");
   static const char* const lines[] = {
      "; CmdPath -- straight-line paths between cells in S6",
      ";",
      "; WHAT IT DOES",
      ";   For each pair of consecutive input cells, CmdPath writes LENGTH equally",
      ";   spaced S6 points, from the first cell towards the second (the first",
      ";   cell included). With a single input cell, the second point is its",
      ";   Niggli-reduced cell, or a random cell if it is already reduced.",
      ";",
      "; OUTPUT",
      ";   S  s1 s2 s3 s4 s5 s6  segment k  point j  count n",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or S6 s1 ... s6, or G6 g1 ... g6, or RANDOM.",
      ";   Finish input with:  end",
      ";",
      "; CONTROLS (in the input, before 'end', or on the command line)",
      ";",
      ";   LENGTH n   (or POINTS n, or COUNT n)",
      ";      Points in each path segment (default 20).",
      ";",
      ";   HELP  or  ?",
      ";      Show this message.",
      ";",
      ";   TEST [n1 n2 ...]",
      ";      Run the self-tests. TEST alone (or TEST 0) runs all tests; TEST 2",
      ";      runs only test 2. TEST 999 lists the tests.",
      ";",
      ";   SHOW",
      ";      Print the control settings.",
      ";",
      "; COMMAND LINE",
      ";   The first command-line word is the length:  CmdPath 20  is the same as",
      ";   CmdPath LENGTH 20. The same control given in the input overrides it.",
      ";",
      "; EXAMPLE",
      ";   CmdGen 1 44 C1 T2 C3 H4 C5 | CmdPath 20 | PlotC3",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPCMDPATH_H
