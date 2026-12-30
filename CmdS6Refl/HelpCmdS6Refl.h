#ifndef HELPCMDS6REFL_H
#define HELPCMDS6REFL_H

// HelpCmdS6Refl.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowCmdS6ReflHelp() {
   ShowProgramHeader("CmdS6Refl -- HELP");
   static const char* const lines[] = {
      "; CmdS6Refl -- the distinct S6 \"reflections\" of each input cell",
      ";",
      "; WHAT IT DOES",
      ";   Each input cell is converted to its primitive cell and then to S6.",
      ";   The 24 S6 reflection matrices (MatS6::GetReflections) are applied;",
      ";   they permute the six scalars and describe the same lattice. Vectors",
      ";   closer than DELTA (Euclidean distance in S6) are kept only once.",
      ";   Output, for each input cell:",
      ";      ; input <the input line>",
      ";      S6 s1 s2 s3 s4 s5 s6  <n>      n counts from 0 for each input",
      ";   A general cell gives 24 vectors; a cell with equal scalars gives fewer",
      ";   (for example, cubic P gives 4).",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or S6 s1 ... s6, or G6 g1 ... g6, or RANDOM.",
      ";   Example:  S6 -10 -20 -30 -40 -50 -60",
      ";   Centered cells (A B C I F R H) are converted to primitive first.",
      ";   Finish input with:  end",
      ";",
      "; COMMAND LINE (optional)",
      ";   CmdS6Refl <delta>   sets the starting DELTA; DELTA in the input",
      ";   overrides it.",
      ";",
      "; CONTROL KEYWORDS (enter before 'end')",
      ";",
      ";   HELP  or  ?",
      ";      Show this message.",
      ";",
      ";   DELTA d   (default 1.0E-6)",
      ";      Reflected vectors closer than d are treated as the same.",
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
      "; COMMAND LINE",
      ";   The first command-line word is DELTA:  CmdS6Refl 0.01  is the same as",
      ";   CmdS6Refl DELTA 0.01. DELTA in the input overrides it.",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPCMDS6REFL_H
