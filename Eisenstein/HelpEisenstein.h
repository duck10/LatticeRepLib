#ifndef HELPEISENSTEIN_H
#define HELPEISENSTEIN_H

// HelpEisenstein.h -- the text printed by the HELP (or ?) control.

#include <iostream>

inline void ShowEisensteinHelp() {
   static const char* const lines[] = {
      "; Eisenstein -- reduce cells to the shortest edges by applying matrices,",
      ";   for testing and timing sets of matrices against Niggli reduction",
      ";",
      "; WHAT IT DOES",
      ";   The only goal is the minimum trace a^2 + b^2 + c^2. Each move applies",
      ";   a matrix from the chosen set and keeps the result if it lowers the",
      ";   trace; the descent stops when no matrix does. The cell is not put in",
      ";   a standard form. The Niggli-reduced cell has the shortest edges, so",
      ";   its trace is the target: a descent that stops above it has failed.",
      ";",
      ";   Matrix sets (row i = new basis vector i):",
      ";     12    one edge plus or minus one other edge (a -> a+b, ...)",
      ";     24    the 12 and one edge plus or minus both others (a -> a+b+c, ...);",
      ";           these are the 3D Minkowski moves, which always reach the",
      ";           shortest edges",
      ";     145   one matrix from each class of the 3480; the 24 members of a",
      ";           class differ by a signed permutation and give the same trace,",
      ";           so 145 gives the same descent as 3480",
      ";     3480  every 3x3 matrix with determinant +1 and entries -1, 0, 1",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or G6 g1 ... g6, or S6 s1 ... s6, or RANDOM. Finish with:  end",
      ";   Each input cell is reduced and timed, and a plot of the traces the",
      ";   145 class matrices give for its reduced cell is written (SVG).",
      ";",
      "; CONTROL KEYWORDS (enter before 'end')",
      ";",
      ";   HELP  or  ?",
      ";      Show this message.",
      ";   MATRIXSET 12 | 24 | 145 | 3480      (default 24)",
      ";      Matrix set for the input cells.",
      ";   DESCENT BEST | FIRST                (default BEST)",
      ";      BEST: try every matrix, apply the one giving the lowest trace.",
      ";      FIRST: apply the first matrix (in list order) that lowers it.",
      ";   TOLERANCE t                         (default 1.0E-12)",
      ";      A move must lower the trace by more than t * trace.",
      ";   NMAX n                              (default 500)",
      ";      Most moves in one reduction; at the limit the last cell is",
      ";      reported with a note.",
      ";   REPEAT n                            (default 100)",
      ";      Each input cell is reduced n times for the timing.",
      ";   ROUNDS n                            (default 5)",
      ";      Every timing is done n times and the shortest is reported, so",
      ";      other activity on the computer matters less.",
      ";   BATCH n                             (default 0, off)",
      ";      Compare all four sets, with both descents, on n random cells:",
      ";      failures against Niggli, moves, matrices tried, time per cell.",
      ";   SKEW n                              (default 4)",
      ";      BATCH cells are random Delone-reduced cells transformed by n",
      ";      random matrices from the 3480 set.",
      ";   MAXTRACES n                         (default 30, 10 to 145)",
      ";      Points in the trace-distribution plot.",
      ";   TITLE text",
      ";      Shown on the plot.",
      ";   SEED n",
      ";      Random seed (RANDOM input, BATCH cells).",
      ";   SHOW",
      ";      Print the control settings.",
      ";   TEST            run all self-tests",
      ";   TEST n1 n2 ...  run the listed tests; TEST lines add up",
      ";   TEST 0          run all tests;  TEST 999  list the tests",
      ";",
      "; OUTPUT",
      ";   For each input cell: trace, moves, matrices tried and time for the",
      ";   chosen set and for Niggli, whether the shortest edges were reached,",
      ";   and the SVG plot (file prefix PRR).",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPEISENSTEIN_H
