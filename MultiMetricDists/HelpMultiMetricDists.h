#ifndef HELPMULTIMETRICDISTS_H
#define HELPMULTIMETRICDISTS_H

// HelpMultiMetricDists.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowMultiMetricDistsHelp() {
   ShowProgramHeader("MultiMetricDists -- HELP");
   static const char* const lines[] = {
      "; MultiMetricDists -- distances between cells in several metrics",
      ";",
      "; WHAT IT DOES",
      ";   Writes each input cell in several representations, then the distances",
      ";   between the cells in the different metrics.",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or S6 s1 ... s6, or G6 g1 ... g6, or RANDOM.",
      ";   Finish input with:  end",
      ";",
      "; CONTROLS (in the input, before 'end', or on the command line)",
      ";",
      ";   MAXIMA [Y | N]",
      ";      Write the cells in Maxima form (Y, YES, TRUE, 1, ON or no value",
      ";      turn it on; anything else turns it off). Default off.",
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
      ";   The first command-line word is MAXIMA's value:  MultiMetricDists Y  is",
      ";   the same as MultiMetricDists MAXIMA Y. The input overrides it.",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPMULTIMETRICDISTS_H
