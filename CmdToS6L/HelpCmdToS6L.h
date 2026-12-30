#ifndef HELPCMDTOS6L_H
#define HELPCMDTOS6L_H

// HelpCmdToS6L.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowCmdToS6LHelp() {
   ShowProgramHeader("CmdToS6L -- HELP");
   static const char* const lines[] = {
      "; CmdToS6L -- linearized S6 (S6L) and root invariants (RI)",
      ";",
      "; WHAT IT DOES",
      ";   Each cell is made primitive and Selling reduced. CmdToS6L then writes the",
      ";   root invariants (RI: the reduced S6 made all positive) and/or the",
      ";   linearized S6 (SL).",
      ";",
      "; OUTPUT",
      ";   RI  r1 ... r6",
      ";   SL  l1 ... l6",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or S6 s1 ... s6, or G6 g1 ... g6, or RANDOM.",
      ";   Finish input with:  end",
      ";",
      "; CONTROLS (in the input, before 'end', or on the command line)",
      ";",
      ";   TYPE S6L | RI | RS   (or FORMAT; default: both)",
      ";      S6L gives linearized S6 only, RI root invariants only, RS both.",
      ";   ROOT     root invariants only",
      ";   LINEAR   linearized S6 only",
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
      ";   The first command-line word is the type:  CmdToS6L RI  is the same as",
      ";   CmdToS6L TYPE RI. The same control given in the input overrides it.",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPCMDTOS6L_H
