#ifndef HELPBUNIQUE_H
#define HELPBUNIQUE_H

// HelpBUnique.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowBUniqueHelp() {
   ShowProgramHeader("BUnique -- HELP");
   static const char* const lines[] = {
      "; BUnique -- put a monoclinic cell into the b-unique setting",
      ";",
      "; WHAT IT DOES",
      ";   For a cell with exactly two 90 degree angles, BUnique chooses a new basis",
      ";   in which beta is the non-90 angle, beta > 90, and a <= c. The new basis is a",
      ";   permutation of the old axes (with signs chosen so the determinant is +1).",
      ";   The output cell is the input cell transformed by the printed matrix.",
      ";   Cells without exactly two 90 degree angles are reported and skipped.",
      ";",
      "; OUTPUT  (one block per accepted cell)",
      ";   <lattice> a b c alpha beta gamma   [Maxima form of the matrix]",
      ";   the matrix, one row per line: row i gives new axis i in terms of a, b, c",
      ";   A, B and C centering letters are relabeled to follow the axes;",
      ";   P, I and F are unchanged.",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma",
      ";   Example:  P 10 11 12 100 90 90",
      ";   Finish input with:  end",
      ";",
      "; CONTROL KEYWORDS (enter before 'end')",
      ";",
      ";   HELP  or  ?",
      ";      Show this message.",
      ";",
      ";   ANGLETOLERANCE d   (default 1.0E-4)",
      ";      An angle within d degrees of 90 counts as a right angle.",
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

#endif // HELPBUNIQUE_H
