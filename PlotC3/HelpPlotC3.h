#ifndef HELPPLOTC3_H
#define HELPPLOTC3_H

// HelpPlotC3.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowPlotC3Help() {
   ShowProgramHeader("PlotC3 -- HELP");
   static const char* const lines[] = {
      "; PlotC3 -- plot cells in the three C3 coordinates",
      ";",
      "; WHAT IT DOES",
      ";   Writes an SVG file with three plots of the input cells. The C3",
      ";   coordinates pair the six S6 scalars: c1 = (s1, s4), c2 = (s2, s5),",
      ";   c3 = (s3, s6). Plot k has -s_k across and -s_(k+3) up, so plot 1 is",
      ";   -s1 against -s4, plot 2 is -s2 against -s5, plot 3 is -s3 against -s6.",
      ";   Each cell is one point in each plot. The points are colored in input",
      ";   order, from blue (first cell) to yellow (last cell); the row of circles",
      ";   under the plots is the color guide. All three plots use one scale,",
      ";   set so that the largest -s of all the cells reaches 90% of the axis.",
      ";",
      ";   The S6 of each cell is plotted as entered: it is not reduced and not",
      ";   made primitive. For a Selling-reduced cell every s is 0 or negative,",
      ";   so the points fall between the axes; a positive s puts its point",
      ";   outside them.",
      ";",
      "; OUTPUT",
      ";   The SVG file, named PLT_<date and time>_0.svg (a link on the web page),",
      ";   the range of the S6 values, the first 5 and last 3 input cells, and",
      ";   the number of points.",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma  (angles in degrees),",
      ";   or G6 g1 ... g6, or S6 s1 ... s6, or RANDOM.",
      ";   Example:  S6 -10 -20 -30 -40 -50 -60",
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

#endif // HELPPLOTC3_H
