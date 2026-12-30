#ifndef HELPRANDPL_H
#define HELPRANDPL_H

// HelpRandPL.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowRandPLHelp() {
   ShowProgramHeader("RandPL -- HELP");
   static const char* const lines[] = {
      "; RandPL -- random cells from random polar coordinates",
      ";",
      "; WHAT IT DOES",
      ";   Generates COUNT random points in the polar (unit-sphere projection)",
      ";   representation and writes the cells of those that are valid. It reads",
      ";   no input cells: its controls come from the command line.",
      ";",
      "; OUTPUT",
      ";   P  a b c alpha beta gamma",
      ";",
      "; CONTROLS (on the command line)",
      ";",
      ";   COUNT n   (default 50)",
      ";      Random points to try.",
      ";",
      ";   HELP  or  ?",
      ";      Show this message.",
      ";",
      ";   TEST [n1 n2 ...]",
      ";      Run the self-tests. TEST alone runs all tests; TEST 999 lists them.",
      ";",
      ";   SHOW",
      ";      Print the control settings.",
      ";",
      "; COMMAND LINE",
      ";   The first command-line word is the count:  RandPL 20  is the same as",
      ";   RandPL COUNT 20.   Examples:  RandPL HELP    RandPL TEST    RandPL 20 | CmdNiggli",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPRANDPL_H
