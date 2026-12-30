#ifndef HELPCMDGEN_H
#define HELPCMDGEN_H

// HelpCmdGen.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowCmdGenHelp() {
   ShowProgramHeader("CmdGen -- HELP");
   static const char* const lines[] = {
      "; CmdGen -- generate example unit cells of chosen lattice types",
      ";",
      "; WHAT IT DOES",
      ";   For each type requested, CmdGen generates COUNT random cells of that",
      ";   type and writes them as G6 vectors, labelled with the International",
      ";   Tables (IT#) or Delone type and the Bravais type. Input cells, if any,",
      ";   are echoed first.",
      ";",
      "; CONTROLS (in the input, before 'end', or on the command line)",
      ";",
      ";   COUNT n",
      ";      Cells of each type to generate (default 5).",
      ";",
      ";   TYPE name name ...",
      ";      The types to generate (case sensitive). Each name may be:",
      ";        1 to 44        an International Tables lattice character",
      ";        aP cF cI cP hP hR mC mP mS oC oF oI oP oS tI tP",
      ";                       a Bravais type (all lattice characters of it)",
      ";        A1 A2 A3 C1 C3 C5 H4 M1A M1B M2A M2B M3 M4 O1A O1B O2 O3 O4 O5",
      ";        R1 R3 T1 T2 T5 a Delone type",
      ";        a c h m o t    a crystal system",
      ";        niggli delone  all Niggli (IT) types, or all Delone types",
      ";        all            all types (also the default, and for unknown names)",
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
      ";   The first command-line words are COUNT and then the TYPE names, so",
      ";      CmdGen 2 O3 cI      is the same as      CmdGen COUNT 2 TYPE O3 cI",
      ";   Keywords may also be used (COUNT=2, TYPE O3). The same controls given",
      ";   in the input override the command line.",
      ";",
      "; EXAMPLE",
      ";   CmdGen 1 44 C1 T2 C3 H4 C5 | CmdPath 20 | PlotC3",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPCMDGEN_H
