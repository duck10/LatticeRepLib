#ifndef HELPCMDPRIM_H
#define HELPCMDPRIM_H

// HelpCmdPrim.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowCmdPrimHelp() {
   ShowProgramHeader("CmdPrim -- HELP");
   static const char* const lines[] = {
      "; CmdPrim -- the primitive cell of a centered cell",
      ";",
      "; WHAT IT DOES",
      ";   For each input cell, writes a primitive cell of the same lattice and",
      ";   the matrix M that makes it, from International Tables Vol. A,",
      ";   Table 5.1.3.1. Each row of M gives one primitive edge in terms of the",
      ";   conventional edges a, b, c of the input:",
      ";      a_p = M11 a + M12 b + M13 c",
      ";      b_p = M21 a + M22 b + M23 c",
      ";      c_p = M31 a + M32 b + M33 c",
      ";   The matrix is written row after row: [M11 M12 M13  M21 M22 M23  M31 M32 M33].",
      ";",
      ";      In            M                                   Primitive edges",
      ";      ------------  ----------------------------------  ---------------------------",
      ";      P             [1 0 0  0 1 0  0 0 1]               a, b, c",
      ";      A             [1 0 0  0 1/2 1/2  0 -1/2 1/2]      a, (b+c)/2, (-b+c)/2",
      ";      B             [1/2 0 1/2  0 1 0  -1/2 0 1/2]      (a+c)/2, b, (-a+c)/2",
      ";      C             [1/2 1/2 0  -1/2 1/2 0  0 0 1]      (a+b)/2, (-a+b)/2, c",
      ";      I             [-1/2 1/2 1/2  1/2 -1/2 1/2         (-a+b+c)/2, (a-b+c)/2,",
      ";                     1/2 1/2 -1/2]                      (a+b-c)/2",
      ";      F             [0 1/2 1/2  1/2 0 1/2  1/2 1/2 0]   (b+c)/2, (a+c)/2, (a+b)/2",
      ";      R or H (hex)  [2/3 1/3 1/3  -1/3 1/3 1/3          (2a+b+c)/3, (-a+b+c)/3,",
      ";                     -1/3 -2/3 1/3]                     (-a-2b+c)/3",
      ";      R or H (rho)  [1 0 0  0 1 0  0 0 1]               a, b, c",
      ";",
      ";   det M = (primitive volume) / (input volume) = 1 / (lattice points per",
      ";   cell): 1 for P, 1/2 for A B C I, 1/4 for F, 1/3 for R on hexagonal axes.",
      ";   R and H both mean a rhombohedral lattice (H as in the PDB). (hex) is",
      ";   the hexagonal setting, angles 90 90 120, which uses the obverse setting",
      ";   of the IUCr standard. (rho) is the rhombohedral setting, a = b = c and",
      ";   alpha = beta = gamma, which is already primitive. An R or H cell in",
      ";   neither setting is taken as already primitive, with a note.",
      ";   The primitive cell is not reduced; use CmdNiggli or CmdDelone for that.",
      ";",
      "; OUTPUT",
      ";   P a_p b_p c_p alpha_p beta_p gamma_p  [M]",
      ";   Example:  I 10 12 14 90 90 90  ->",
      ";   P 10.4881 10.4881 10.4881 123.0557 110.2095 96.2629  [-1/2 1/2 1/2  1/2 -1/2 1/2  1/2 1/2 -1/2]",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma  (angles in degrees),",
      ";   or G6 g1 ... g6, or S6 s1 ... s6, or RANDOM.",
      ";   Example:  C 10 12 14 90 100 90",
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

#endif // HELPCMDPRIM_H
