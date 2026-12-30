#ifndef HELPTORI_H
#define HELPTORI_H

// HelpToRI.h (2026-12-14) -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowToRIHelp() {
   ShowProgramHeader("CmdToRI -- HELP");
   static const char* const lines[] = {
      "; CmdToRI -- Root Invariant (RI) of a lattice, per V. Kurlin",
      ";",
      "; Reference: V. Kurlin, A complete isometry classification of",
      ";   3-dimensional lattices, arXiv:2201.10543 (Definition 5.1, Lemmas 4.1-4.5);",
      ";   general procedure also in Bright, Cooper and Kurlin, arXiv:2109.11538.",
      ";",
      "; HOW IT WORKS",
      ";   The cell is Selling-reduced and written as S6 = (b.c, a.c, a.b, a.d, b.d, c.d),",
      ";   with d = -(a+b+c). The root products are r = sqrt(-s), in A.",
      ";   In this order they are Kurlin's root form  r23 r13 r12 / r01 r02 r03;",
      ";   each column (1,4), (2,5), (3,6) holds an opposite pair of the superbase.",
      ";   The RI is the lexicographically smallest root form over all 24",
      ";   relabelings of every obtuse (Selling-reduced) superbase of the lattice,",
      ";   so it does not depend on which reduced cell the reduction gave.",
      ";",
      "; OUTPUT  (RI followed by six numbers; layout depends on the Voronoi type,",
      ";          i.e. on how many roots are zero)",
      ";   V1  no zeros           r23 r13 r12 r01 r02 r03  (Kurlin's ordering)",
      ";   V2  one zero           0 r13 r12 r01 r02 r03, with r03 >= r13 <= r12 <= r02",
      ";   V3  two zeros, 1 col   0 a b 0 c d,   a <= b <= c <= d",
      ";   V4  two zeros, 2 cols  0 0 x y z r03, x <= y <= z",
      ";   V5  three zeros        0 0 0 a b c,   a <= b <= c",
      ";   Roots below 1.0E-6 are treated as zero.",
      ";",
      "; CAUTION",
      ";   RI is an exact invariant, but it is not continuous across Voronoi-type",
      ";   boundaries: two nearly identical cells on opposite sides of a boundary",
      ";   (one S6 scalar slightly negative vs slightly positive) can have RIs that",
      ";   differ by a finite amount. TEST shows an example.",
      ";",
      "; INPUT FORMAT",
      ";   One cell per line:  <lattice> a b c alpha beta gamma",
      ";   Lattice letters: P I A B C F R H",
      ";   Example:  P 10 11 12 85 95 100",
      ";   An S6 vector may be given instead:  S s1 s2 s3 s4 s5 s6",
      ";   Finish input with:  end",
      ";",
      "; CONTROL KEYWORDS (enter before 'end')",
      ";",
      ";   HELP  or  ?",
      ";      Show this message.",
      ";",
      ";   TEST [n1 n2 ...]",
      ";      Run the self-tests. Input cells, if any, are processed afterwards.",
      ";      TEST alone (or TEST 0) runs all tests; TEST 5 runs only test 5;",
      ";      TEST 1 3 runs tests 1 and 3. TEST may be repeated on several lines.",
      ";      TEST 999 lists the tests.",
      ";        TEST 1  RI of the four orthorhombic lattices oP, oS, oF, oI against",
      ";                Example 5.4 of V. Kurlin, arXiv:2201.10543 (v1, 25 Jan 2022)",
      ";        TEST 2  alternative obtuse superbases of one lattice give the same",
      ";                RI, for types V2-V5 (Lemmas 4.2-4.5 of the same paper)",
      ";        TEST 3  random cells: RI is a valid root form of the cell and is",
      ";                unchanged by the 24 relabelings",
      ";        TEST 4  (information) the RI jump across a V1/V2 boundary: the same",
      ";                pair of nearby cells at eps = 1E-2, 1E-4, 1E-6",
      ";        TEST 5  (information) a straight S6 path through that boundary,",
      ";                with the S6 step and RI step between successive points",
      ";        TEST 6  (information) real cells: P 10 11 12 90 90 90 and copies with",
      ";                angles changed by 0.01 degrees; S6 distance, RI distance and",
      ";                root metric (Bright, Cooper and Kurlin, arXiv:2109.11538)",
      ";",
      ";   SHOW",
      ";      Print the control settings.",
      ";",
   };
   for (const char* const line : lines) {
      std::cout << line << std::endl;
   }
}

#endif // HELPTORI_H
