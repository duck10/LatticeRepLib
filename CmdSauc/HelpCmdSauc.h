#ifndef HELPCMDSAUC_H
#define HELPCMDSAUC_H

// HelpCmdSauc.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowCmdSaucHelp() {
   ShowProgramHeader("CmdSauc -- HELP");
   static const char* const lines[] = {
      "; CmdSauc -- links to SAUC searches for the input cells",
      ";",
      "; WHAT IT DOES",
      ";   For each input cell, writes a link that runs a SAUC search (Search of",
      ";   Alternate Unit Cells, https://sauc.lbl.gov) for cells of similar",
      ";   lattices in the PDB. CmdSauc does not search itself: open the link to",
      ";   see the results.",
      ";",
      "; OUTPUT",
      ";   For each cell: the lattice letter and cell, then the link.",
      ";   The lattice letter sent to SAUC is P A B C F I R or H (R and H both mean",
      ";   a rhombohedral lattice, on hexagonal axes when the cell is 90 90 120);",
      ";   any other letter is sent as P.",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma  (angles in degrees),",
      ";   or G6 g1 ... g6, or S6 s1 ... s6, or RANDOM.",
      ";   Example:  C 80.949 80.572 57.098 90 90.35 90",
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
      ";   METRIC name-or-number      (default DC7UNSRT; also SPACE, SAUCMETRIC)",
      ";      The distance SAUC searches with:",
      ";         1  L1",
      ";         2  L2",
      ";         3  NCDIST  (also G6)",
      ";         4  V7",
      ";         5  D7      (no longer on the SAUC web form)",
      ";         6  S6      (also CS6DIST)",
      ";         7  DC7UNSRT (also DC7U)",
      ";",
      ";   NEAREST, SPHERE, RANGE  or  DOMAIN name      (default NEAREST)",
      ";      The kind of search: the nearest cells, all cells within a sphere",
      ";      (see RADIUS), or all cells within ranges of the cell parameters.",
      ";",
      ";   HITS n                     (1 to 999, default 50)",
      ";      The most cells a NEAREST or SPHERE search returns.",
      ";",
      ";   RADIUS r                   (default 2.5%; also RANGESPHERE, SPHERERADIUS)",
      ";      The sphere radius for a SPHERE search: a number is Angstroms",
      ";      (0.1 to 50), a number followed by % is percent (0.1% to 100%).",
      ";      Examples:  RADIUS 5     RADIUS 2.5%",
      ";",
      ";   RANGEA, RANGEB, RANGEC x                (0.1 to 20 Angstroms, default 1)",
      ";   RANGEALPHA, RANGEBETA, RANGEGAMMA x     (0.1 to 10 degrees, default 1)",
      ";      The ranges for a RANGE search.",
      ";",
      ";   BLOCKSTART, BLOCKSIZE      accepted and ignored (CmdSauc writes no files)",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPCMDSAUC_H
