#ifndef HELPCMDPERTURB_H
#define HELPCMDPERTURB_H

// HelpCmdPerturb.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowCmdPerturbHelp() {
   ShowProgramHeader("CmdPerturb -- HELP");
   static const char* const lines[] = {
      "; CmdPerturb -- make randomly perturbed copies of each input cell",
      ";",
      "; WHAT IT DOES",
      ";   For each input cell, CmdPerturb makes COUNT copies. Each copy is the",
      ";   cell's S6 vector plus a random vector orthogonal to it, of length",
      ";   DELTA/1000 times |S6|; the result is rescaled to the original |S6|.",
      ";   So each copy differs from the input by an angle of about DELTA/1000",
      ";   radians in S6, and has the same S6 norm.",
      ";   A trial perturbation that is not a valid cell is discarded and another",
      ";   is tried, up to 100 times; if none is valid the cell is reported.",
      ";   Centered cells (A B C F I R H) are perturbed as given, in their",
      ";   conventional setting.",
      ";",
      "; OUTPUT",
      ";   The input line, then one line per copy, in the same form as the input:",
      ";   a cell with its lattice letter, or an S6 or G6 vector.",
      ";   A label of the form IT#... at the end of an input line is copied to",
      ";   each of its output lines.",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or S6 s1 ... s6, or G6 g1 ... g6, or RANDOM.",
      ";   Example:  P 10 11 12 90 100 90",
      ";   Finish input with:  end",
      ";",
      "; COMMAND LINE (optional)",
      ";   CmdPerturb [count [delta]]   sets COUNT and DELTA; controls in the",
      ";   input override them.",
      ";",
      "; CONTROL KEYWORDS (enter before 'end')",
      ";",
      ";   HELP  or  ?",
      ";      Show this message.",
      ";",
      ";   COUNT n   (default 20)",
      ";      Number of perturbed copies of each input cell.",
      ";",
      ";   DELTA d   (default 1)",
      ";      Size of the perturbation, in parts per thousand of |S6|.",
      ";",
      ";   SEED n   (default 19195)",
      ";      Seed for the random perturbations; the same seed gives the same output.",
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
      ";   The first command-line words are COUNT and then DELTA, so",
      ";      CmdPerturb 20 10    is the same as    CmdPerturb COUNT 20 DELTA 10",
      ";   Any control may also be given by keyword (SEED=7). The same controls",
      ";   given in the input override the command line.",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPCMDPERTURB_H
