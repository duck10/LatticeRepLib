#ifndef HELPCMDDISTS_H
#define HELPCMDDISTS_H

// HelpCmdDists.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowCmdDistsHelp() {
   ShowProgramHeader("CmdDists -- HELP");
   static const char* const lines[] = {
      "; CmdDists -- distances between cells",
      ";",
      "; WHAT IT DOES",
      ";   For a list of two or more cells, gives three distances between each",
      ";   cell and the next one (left half of the table), and between the first",
      ";   cell and each of the others (right half):",
      ";",
      ";      G6-Euclid  Euclidean distance between the G6 vectors of the cells",
      ";                 as entered (not reduced, not made primitive). It depends",
      ";                 on how each cell is described: two descriptions of one",
      ";                 lattice can be far apart.",
      ";      NCDist     distance between the Niggli-reduced primitive cells, in",
      ";                 G6 space (Andrews and Bernstein, 2014). NCDist searches",
      ";                 for a short path and can miss one, so it is computed",
      ";                 both ways and the smaller value is given.",
      ";      CS6Dist    distance between the Selling-reduced primitive cells, in",
      ";                 S6 space",
      ";",
      ";   NCDist and CS6Dist are distances between lattices: they are 0 for two",
      ";   descriptions of the same lattice, for example a centered cell and its",
      ";   primitive cell. All three are in G6 units (length squared).",
      ";",
      "; OUTPUT",
      ";   A table, one row for each cell after the first:",
      ";      ordinals G6-Euclid NCDist CS6Dist || ordinals G6-Euclid NCDist CS6Dist",
      ";   where ordinals 2-3 means cells 2 and 3 of the input, and 1-3 means",
      ";   cells 1 and 3. The input cells and their ordinals follow the table.",
      ";   (The output is wrapped in an HTML <pre> element for the web page.)",
      ";   Example:  P 10 12 14 80 85 95  and  P 10 12 14 80 85 96  ->",
      ";      1-2  4.169  4.169  3.611 ||  1-2  4.169  4.169  3.611",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma  (angles in degrees),",
      ";   or G6 g1 ... g6, or S6 s1 ... s6, or RANDOM. At least two cells.",
      ";   Example:  P 10 12 14 80 85 95",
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

#endif // HELPCMDDISTS_H
