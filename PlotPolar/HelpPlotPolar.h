#ifndef HELPPLOTPOLAR_H
#define HELPPLOTPOLAR_H

// HelpPlotPolar.h -- the text printed by the HELP (or ?) control.

#include <iostream>

#include "ProgramHeader.h"

inline void ShowPlotPolarHelp() {
   ShowProgramHeader("PlotPolar -- HELP");
   static const char* const lines[] = {
      "; PlotPolar -- plot cells in polar coordinates",
      ";",
      "; WHAT IT DOES",
      ";   Writes an SVG file with three plots of the input cells. Each edge and",
      ";   its interaxial angle make one polar point: the distance from the",
      ";   origin is the edge length and the direction is the angle:",
      ";      plot 1: (a cos alpha, a sin alpha)",
      ";      plot 2: (b cos beta,  b sin beta)",
      ";      plot 3: (c cos gamma, c sin gamma)",
      ";   Each cell is one point in each plot. The points are colored in input",
      ";   order, from blue (first cell) to yellow (last cell); the row of circles",
      ";   under the legend is the color guide. All three plots use one scale,",
      ";   set so that the largest coordinate of all the cells reaches 90% of the",
      ";   axis. The cells are plotted as entered: not reduced, not made primitive.",
      ";",
      ";   With 5 or more cells, each plot gets a zoom inset: an enlarged view of",
      ";   the box that holds the densest CLUSTERFRACTION of the points.",
      ";",
      "; OUTPUT",
      ";   The SVG file, named PPL_<date and time>_0.svg (a link on the web page),",
      ";   the first 5 and last 3 input cells, and the number of points. With",
      ";   ENABLE3D, a second SVG file, P3D_<date and time>_0.svg, with stereo",
      ";   views of the three polar coordinates together.",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma  (angles in degrees),",
      ";   or G6 g1 ... g6, or S6 s1 ... s6, or RANDOM.",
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
      ";   TITLE <text>",
      ";      A title printed under the legend.",
      ";",
      ";   INSETSIZE n            (0 to 1000, default 270; 0 turns the insets off)",
      ";      Size of the zoom insets, in plot units.",
      ";",
      ";   CLUSTERFRACTION f      (0.1 to 1.0, default 0.6)",
      ";      The fraction of the points the zoom box must hold.",
      ";",
      ";   DETAILS",
      ";      Print the scale factor and what the zoom insets found.",
      ";",
      ";   ENABLE3D",
      ";      Also write the 3D stereo file. Its controls:",
      ";      STEREOANGLE d       (0 to 45 degrees, default 10)",
      ";      CANVAS3DWIDTH n     (600 to 2000, default 1200)",
      ";      CANVAS3DHEIGHT n    (400 to 1600, default 900)",
      ";      POINTSCALE3D f      (0.1 to 5.0, default 1.0)",
      ";      VIEWSIZE3D n        (100 to 500, default 200)",
      ";      CROSSEYED, PARALLEL (TRUE or FALSE; both shown by default)",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPPLOTPOLAR_H
