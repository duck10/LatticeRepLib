#ifndef HELPCMDSORT_H
#define HELPCMDSORT_H

// HelpCmdSort.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowCmdSortHelp() {
   ShowProgramHeader("CmdSort -- HELP");
   static const char* const lines[] = {
      "; CmdSort -- choose among the reflection-equivalent S6 forms of cells",
      ";",
      "; WHAT IT DOES",
      ";   An S6 vector has 24 reflection-equivalent forms (permutations of the",
      ";   Selling scalars that describe the same lattice). CmdSort replaces each",
      ";   input cell by one of them, chosen by the SORT control:",
      ";",
      ";   SORT SEQ   sequential: the first cell is unchanged; each later cell is",
      ";              replaced by its reflection nearest (in S6) to the cell before",
      ";              it, so a sequence of cells (a path) stays continuous.",
      ";   SORT C3    each cell is put in the C3 fundamental unit:",
      ";              |c1| <= |c2| <= |c3|, |Re c1| <= |Im c1|, |Re c2| <= |Im c2|.",
      ";   SORT RI    not implemented yet.",
      ";   The cells are not reduced first.",
      ";",
      "; OUTPUT",
      ";   S6 s1 s2 s3 s4 s5 s6   -- one line per input cell, in input order",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or S6 s1 ... s6, or G6 g1 ... g6, or RANDOM.",
      ";   Example:  P 10 11 12 90 100 90",
      ";   Finish input with:  end",
      ";",
      "; CONTROL KEYWORDS (enter before 'end')",
      ";",
      ";   SORT SEQ | C3 | RI",
      ";      Choose the sort (required).",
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
      "; CONTROLS ON THE COMMAND LINE",
      ";   Any control may also be given on the command line, for example when",
      ";   CmdSort is in the middle of a pipe:",
      ";      CmdSort SORT=SEQ        CmdSort sort seq        CmdSort SORT = C3",
      ";   The first word may also be the SORT value itself:  CmdSort seq",
      ";   The command-line controls are read first, as if they were the first",
      ";   lines of the input, so the same control in the input overrides them.",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPCMDSORT_H
