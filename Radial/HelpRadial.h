#ifndef HELPRADIAL_H
#define HELPRADIAL_H

// HelpRadial.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowRadialHelp() {
   ShowProgramHeader("Radial -- HELP");
   static const char* const lines[] = {
      "; Radial -- two distances from the first input cell to every input cell",
      ";",
      "; WHAT IT DOES",
      ";   The first input cell is the reference; it is Niggli-reduced first.",
      ";   For every input cell (the reference included, which gives 0 0) the",
      ";   program prints an x distance and a y distance from the reference:",
      ";      x/y <x> <y>  --  cell <the input cell>",
      ";",
      ";   x axis, XAXIS POLAR (default): both cells Niggli-reduced; each edge is",
      ";      written as the 2-vector (length*sin(angle), length*cos(angle)) with",
      ";      the angle opposite it (a with alpha, b with beta, c with gamma), and x",
      ";      is the Euclidean distance between the two sets of three 2-vectors.",
      ";   x axis, XAXIS G6: Euclidean distance between the Niggli-reduced G6",
      ";      vectors.",
      ";   y axis, YAXIS NCDIST (default): NCDist between the Niggli-reduced cells.",
      ";   y axis, YAXIS CS6DIST: CS6Dist between the Selling-reduced S6 vectors.",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma,",
      ";   or S6 s1 ... s6, or G6 g1 ... g6, or RANDOM.",
      ";   Example:  P 10 11 12 80 85 95",
      ";   Finish input with:  end",
      ";",
      "; COMMAND LINE (optional)",
      ";   Radial <arg>   any argument selects XAXIS G6; an argument containing C",
      ";   also selects YAXIS CS6DIST. XAXIS and YAXIS in the input override it.",
      ";",
      "; CONTROL KEYWORDS (enter before 'end')",
      ";",
      ";   HELP  or  ?",
      ";      Show this message.",
      ";",
      ";   XAXIS POLAR | G6        (default POLAR)",
      ";   YAXIS NCDIST | CS6DIST  (default NCDIST)",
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

#endif // HELPRADIAL_H
