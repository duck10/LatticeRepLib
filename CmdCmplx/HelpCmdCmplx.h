#ifndef HELPCMDCMPLX_H
#define HELPCMDCMPLX_H

// HelpCmdCmplx.h -- the text printed by the HELP (or ?) control.

#include <iostream>
#include "ProgramHeader.h"

inline void ShowCmdCmplxHelp() {
   ShowProgramHeader("CmdCmplx -- HELP");
   static const char* const lines[] = {
      "; CmdCmplx -- complex cell parameters for any S6 vector",
      ";",
      "; WHAT IT DOES",
      ";   Every S6 vector (s1..s6) = (b.c, a.c, a.b, a.d, b.d, c.d) defines squared",
      ";   edge lengths and scalar products, whether or not it is a real lattice:",
      ";      a^2 = -(s2 + s3 + s4)   b^2 = -(s1 + s3 + s5)   c^2 = -(s1 + s2 + s6)",
      ";      cos(alpha) = s1/(b c)   cos(beta) = s2/(a c)   cos(gamma) = s3/(a b)",
      ";   CmdCmplx evaluates these with complex arithmetic. A negative squared",
      ";   length gives an imaginary edge; mixed signs give complex angles.",
      ";   For a valid lattice every length and angle is real.",
      ";",
      ";   Convention: when an edge length is 0, the two angles that involve it",
      ";   are reported as 90 degrees (their cosines are undefined).",
      ";",
      "; OUTPUT  (one block per vector)",
      ";   S6    the input vector, and whether it is a valid lattice",
      ";   cell  a b c alpha beta gamma (degrees); imaginary parts are shown",
      ";         with a trailing i, e.g. 14.1421i",
      ";   G6    the same vector as G6 (squared lengths may be negative)",
      ";",
      "; INPUT FORMAT",
      ";   VECTOR s1 s2 s3 s4 s5 s6",
      ";      An S6 vector, accepted even when it is not a valid lattice.",
      ";      Example:  VECTOR 100 100 100 30 20 10",
      ";   Ordinary cell input (P 10 11 12 90 100 90, S6 ..., G6 ...) is also",
      ";   accepted, but InputHandler discards anything that is not a valid",
      ";   lattice, so those inputs always give real results.",
      ";   VECTOR inputs are reported first, then the ordinary inputs.",
      ";   Finish input with:  end",
      ";",
      "; CONTROL KEYWORDS (enter before 'end')",
      ";",
      ";   HELP  or  ?",
      ";      Show this message.",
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

#endif // HELPCMDCMPLX_H