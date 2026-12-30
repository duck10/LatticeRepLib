#ifndef HELPCMDTOU_H
#define HELPCMDTOU_H

// HelpCmdToU.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowCmdToUHelp() {
   ShowProgramHeader("CmdToU -- HELP");
   static const char* const lines[] = {
      "; CmdToU -- convert cells to the DC7u (\"U\") representation",
      ";",
      "; WHAT IT DOES",
      ";   Each cell is made primitive and Niggli reduced. From the reduced cell",
      ";   (edges a, b, c) seven squared lengths are taken: the three edges, the",
      ";   shorter of each pair of face diagonals, and the shortest body diagonal.",
      ";   These seven Dirichlet-cell distances are enough to recover the",
      ";   Niggli-reduced cell (the 'u' in DC7u: unsorted, invertible).",
      ";",
      "; OUTPUT",
      ";   U  a.a  b.b  c.c  min|b+-c|^2  min|a+-c|^2  min|a+-b|^2  min|a+-b+-c|^2",
      ";   A cell that gives a zero or negative component is reported as",
      ";   ; U invalid ...",
      ";",
      "; REFERENCE",
      ";   H. J. Bernstein, L. C. Andrews and M. Xerri (2023). An invertible",
      ";   seven-dimensional Dirichlet cell characterization of lattices.",
      ";   Acta Cryst. A79, 369-380. https://doi.org/10.1107/S2053273323003121",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or S6 s1 ... s6, or G6 g1 ... g6, or RANDOM.",
      ";   Example:  P 10 11 12 90 100 90",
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

#endif // HELPCMDTOU_H
