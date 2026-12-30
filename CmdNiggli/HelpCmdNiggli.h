#ifndef HELPCMDNIGGLI_H
#define HELPCMDNIGGLI_H

// HelpCmdNiggli.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowCmdNiggliHelp() {
   ShowProgramHeader("CmdNiggli -- HELP");
   static const char* const lines[] = {
      "; CmdNiggli -- Niggli-reduce cells",
      ";",
      "; WHAT IT DOES",
      ";   Each cell is made primitive and Niggli reduced (Selling reduction first,",
      ";   then the Niggli steps R1-R12 of Krivy & Gruber). The Niggli-reduced cell",
      ";   is the unique reduced cell of the lattice: equal edges and the boundary",
      ";   special conditions are handled, so any setting of the same lattice gives",
      ";   the same output.",
      ";",
      "; OUTPUT",
      ";   G6  g1 g2 g3 g4 g5 g6   -- one line per valid input cell",
      ";   (g1 = a.a, g2 = b.b, g3 = c.c, g4 = 2 b.c, g5 = 2 a.c, g6 = 2 a.b)",
      ";",
      "; REFERENCES",
      ";   I. Krivy and B. Gruber (1976). A unified algorithm for determining the",
      ";   reduced (Niggli) cell. Acta Cryst. A32, 297-298.",
      ";   L. C. Andrews and H. J. Bernstein (1988). Lattices and reduced cells as",
      ";   points in 6-space and selection of Bravais lattice type by projections.",
      ";   Acta Cryst. A44, 1009-1018.",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or S6 s1 ... s6, or G6 g1 ... g6, or RANDOM.",
      ";   Example:  F 10 10 10 90 90 90",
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

#endif // HELPCMDNIGGLI_H
