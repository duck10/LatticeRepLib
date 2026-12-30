#ifndef HELPDIRICHLET_H
#define HELPDIRICHLET_H

// HelpDirichlet.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowDirichletHelp() {
   ShowProgramHeader("Dirichlet -- HELP");
   static const char* const lines[] = {
      "; Dirichlet -- draw the Dirichlet (Voronoi, Wigner-Seitz) cell of each lattice",
      ";",
      "; WHAT IT DOES",
      ";   Each cell is reduced (Selling reduction by default), and the Dirichlet",
      ";   cell is built from the planes that bisect the vectors to neighboring",
      ";   lattice points. With a Selling-reduced cell (an obtuse superbase) every",
      ";   face comes from one of a, b, c, a+b, a+c, b+c, a+b+c and their negatives,",
      ";   so lattice indices -1, 0, 1 (LATTICELIMIT 1) are enough.",
      ";   Each cell gives one SVG file: a series of images rotating about the",
      ";   vertical axis (adjacent pairs can be viewed as stereo pairs). A comment",
      ";   at the end of the SVG file holds the reduced cell, the face indices,",
      ";   areas and edge lengths, and any NOTE lines.",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or S6 s1 ... s6, or G6 g1 ... g6, or RANDOM.",
      ";   Example:  I 10 10 10 90 90 90",
      ";   Finish input with:  end",
      ";",
      "; CONTROL KEYWORDS (enter before 'end')",
      ";",
      ";   HELP  or  ?",
      ";      Show this message.",
      ";   REDUCTION SELLING | NIGGLI       (default SELLING)",
      ";      Reduction applied before the faces are found.",
      ";   LATTICELIMIT n                   (default 1, 1 to 3)",
      ";      Search lattice points with indices -n..n for faces.",
      ";   IMAGES n                         (default 12)",
      ";      Number of images in the rotation series.",
      ";   ROTATEX degrees                  (default 25)",
      ";      Tilt about the horizontal axis before the series.",
      ";   STEREO degrees                   (default 15)",
      ";      Rotation about the vertical axis from one image to the next.",
      ";   SCALE factor                     (default 1)",
      ";      Image size multiplier.",
      ";   FACECOLOR name                   (default CYAN)",
      ";      SVG color name for the faces (for example ORANGE, LIGHTBLUE).",
      ";   VERTICES  (or VERTICES ON / OFF)  (default OFF)",
      ";      List the vertices of each Dirichlet cell, on the console and in",
      ";      the comment at the end of the SVG file: Cartesian x y z (Angstrom,",
      ";      origin at the lattice point), then fractional coordinates of the",
      ";      reduced cell.",
      ";   NOTE text",
      ";      A line added to the comment at the end of the SVG file; may be",
      ";      repeated. The input reader capitalizes it and removes punctuation",
      ";      other than . - + ( ).",
      ";   BLOCKSIZE n,  BLOCKSTART n",
      ";      Which input cells get SVG files (for long input lists).",
      ";   SHOW",
      ";      Print the control settings.",
      ";   TEST            run all self-tests",
      ";   TEST n1 n2 ...  run the listed tests; TEST lines add up",
      ";   TEST 0          run all tests;  TEST 999  list the tests",
      ";",
      "; OUTPUT",
      ";   One SVG file per cell, named with the prefix DIR.",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPDIRICHLET_H
