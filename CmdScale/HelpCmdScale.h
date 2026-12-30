#ifndef HELPCMDSCALE_H
#define HELPCMDSCALE_H

// HelpCmdScale.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowCmdScaleHelp() {
   ShowProgramHeader("CmdScale -- HELP");
   static const char* const lines[] = {
      "; CmdScale -- scale cells to the size of the first one",
      ";",
      "; WHAT IT DOES",
      ";   The first input cell is the reference. Every cell (the reference",
      ";   included) is rescaled to its size:",
      ";     TYPE S6       the S6 vector is scaled to the reference's |S6|",
      ";     TYPE VOLUME   the cell edges are scaled so the volume equals the",
      ";                   reference's (also TYPE V)",
      ";",
      "; OUTPUT",
      ";   One line per input cell, S6 or the input lattice and cell parameters;",
      ";   the first is marked REFERENCE.",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or S6 s1 ... s6, or G6 g1 ... g6, or RANDOM.",
      ";   Finish input with:  end",
      ";",
      "; CONTROLS (in the input, before 'end', or on the command line)",
      ";",
      ";   TYPE S6 | V | VOLUME   (default S6)",
      ";      How to scale. Any other value gives VOLUME, with a warning.",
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
      ";   The first command-line word is the type:  CmdScale V  is the same as",
      ";   CmdScale TYPE V. The same control given in the input overrides it.",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPCMDSCALE_H
