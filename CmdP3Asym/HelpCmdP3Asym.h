#ifndef HELPCMDP3ASYM_H
#define HELPCMDP3ASYM_H

// HelpCmdP3Asym.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowCmdP3AsymHelp() {
   ShowProgramHeader("CmdP3Asym -- HELP");
   static const char* const lines[] = {
      "; CmdP3Asym -- inject a controlled asymmetry into cells",
      ";",
      "; WHAT IT DOES",
      ";   For the first input cell and every STRIDE-th one after it, EPSILON is",
      ";   added to the y component of one base vector (TARGET: 0 = a, 1 = b,",
      ";   2 = c) and the cell is rebuilt from the vectors. Other cells pass",
      ";   through unchanged. EPSILON 0 returns every cell unchanged.",
      ";",
      "; OUTPUT",
      ";   P  a b c alpha beta gamma   -- one line per input cell",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or S6 s1 ... s6, or G6 g1 ... g6, or RANDOM.",
      ";   Finish input with:  end",
      ";",
      "; CONTROLS (in the input, before 'end', or on the command line)",
      ";",
      ";   STRIDE n    (default 10)  change the first cell and every n-th after it",
      ";   EPSILON e   (default 0.05)  amount added to the y component",
      ";   TARGET i    (default 1)  base vector to change: 0 (a), 1 (b), 2 (c)",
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
      ";   The first command-line words are STRIDE, EPSILON and TARGET, so",
      ";      CmdP3Asym 5 0.1 2    is the same as    CmdP3Asym STRIDE 5 EPSILON 0.1 TARGET 2",
      ";   The same controls given in the input override the command line.",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPCMDP3ASYM_H
