#ifndef HELPSVD_H
#define HELPSVD_H

// HelpSVD.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowSVDHelp() {
   ShowProgramHeader("SVD -- HELP");
   static const char* const lines[] = {
      "; SVD -- singular value decomposition of a set of lattice vectors",
      ";",
      "; WHAT IT DOES",
      ";   Builds a data matrix with one row per lattice and computes its singular",
      ";   value decomposition A = U W V^T. Each singular value w is printed with",
      ";   its right singular vector (a column of V), largest w first.",
      ";   Without CENTER the first vector mostly shows the average direction of",
      ";   the data; with CENTER the mean row is subtracted first, so the vectors",
      ";   describe the spread about the mean (principal component analysis).",
      ";",
      ";   TYPE S6    (default) rows are the S6 vectors of the input cells, after",
      ";              conversion to the primitive cell and the reduction chosen",
      ";              by REDUCE",
      ";   TYPE DC7   rows are DC7 vectors of COUNT random Niggli-reduced cells;",
      ";              input cells are not used",
      ";   TYPE DC13  rows are the 13-component DC vectors of COUNT random",
      ";              Niggli-reduced cells; input cells are not used",
      ";",
      ";   With fewer rows than columns, only that many singular values can be",
      ";   nonzero; the vectors of the zero singular values are arbitrary.",
      ";",
      "; INPUT FORMAT (TYPE S6)",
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
      ";   TYPE S6 | DC7 | DC13   (default S6)",
      ";      What the rows of the data matrix are (see above).",
      ";",
      ";   REDUCE NONE | SELLING | NIGGLI   (default NONE)",
      ";      For TYPE S6, reduce each primitive cell before using its S6 vector.",
      ";      Without reduction one lattice can give quite different rows.",
      ";      CAUTION: a Selling-reduced cell is fixed only up to the 24 relabelings",
      ";      of its four vectors, so which scalar lands in which column is partly",
      ";      arbitrary, and the columns do not mean the same thing from one cell",
      ";      to the next. The Niggli conditions fix the order, so for comparing",
      ";      cells REDUCE NIGGLI (usually with CENTER) is the better choice.",
      ";",
      ";   CENTER [on/off]   (default off)",
      ";      Subtract the mean row before the decomposition; the mean is printed.",
      ";",
      ";   COUNT n   (default 1000)",
      ";      Number of random cells for TYPE DC7 and DC13.",
      ";",
      ";   SEED n   (default 19195)",
      ";      Seed for the random cells of TYPE DC7 and DC13.",
      ";",
      ";   TEST [n1 n2 ...]",
      ";      Run the self-tests. Input, if any, is processed afterwards.",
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

#endif // HELPSVD_H
