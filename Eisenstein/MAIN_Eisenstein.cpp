// Eisenstein -- reduce cells to the shortest edges (minimum trace) by
// applying matrices from a chosen set, with no other goal, to test and time
// sets of matrices against Niggli reduction. See HelpEisenstein.h.
//
// RESULTS (Dec 2026): SEED 3, BATCH 1000, SKEW 4, TOLERANCE 1e-12,
// times the shortest of ROUNDS 5. The counts are identical on Windows
// and Linux; only the times differ.
//
//   matrix set, descent    failures  moves  max  matrices  us/cell  us/cell
//                                                          Windows  Linux
//                                                          (MSVC)   (gcc)
//   12 shears, BEST             108   6.48   16      89.7    2.154    0.331
//   12 shears, FIRST            141  10.70   35      81.8    2.193    0.409
//   24 edge moves, BEST           0   5.07   11     145.8    2.519    0.408
//   24 edge moves, FIRST          0  10.95   35      97.9    1.741    0.447
//   145 classes, BEST             0   3.38    7     635.7    2.797    1.340
//   145 classes, FIRST            0  21.98   57    2080.1    7.403    4.128
//   3480 all, BEST                0   3.38    7   15256.3   58.118   37.056
//   3480 all, FIRST               0  21.98   57   13404.2   36.634   33.169
//   Niggli                                                   8.403    1.331
//
//   failures: cells whose trace stayed above the Niggli trace (edges not
//   the shortest); no cell reached NMAX.
//
// Conclusions
// - The 12 shears alone are not enough: about 11% (BEST) to 14% (FIRST)
//   of cells stop above the minimum trace, where only a -> a+-b+-c (and
//   the same for b and c) would shorten an edge.
// - 24 (the 12 shears plus those 12 moves, the 3D Minkowski moves) never
//   failed, and is the fastest set that always reaches the shortest edges.
//   BEST and FIRST are within the timing noise for 24 (Windows: FIRST
//   faster; Linux: BEST faster); BEST takes half the moves.
// - 145 (one matrix per class of 24 equal-trace matrices among the 3480)
//   makes exactly the same moves as 3480 at 1/24 of the matrices tried.
//   Larger sets take fewer moves (3.38 vs 5.07) but try more matrices,
//   so they are slower.
// - 24 BEST is about as fast as Niggli on Linux and faster on Windows,
//   but its cell is not put in a standard form.
// - 12 then 24 (MATRIXSET 12+24: the 12 shears until none helps, then the
//   24), Linux, two runs of the same batch:
//
//   matrix set, descent    failures  moves  max  matrices  us/cell (2 runs)
//   24 edge moves, BEST           0   5.07   11     145.8    0.348  0.358
//   12 then 24, BEST              0   6.59   16     116.3    0.340  0.351
//   24 edge moves, FIRST          0  10.95   35      97.9    0.372  0.383
//   12 then 24, FIRST             0  10.95   35     109.9    0.396  0.403
//   Niggli                                                   1.142  1.190
//
//   (Linux times change from one session to another -- the main table
//   above was a different session -- so compare rows from the same run.)
//
//   With BEST it tries 20% fewer matrices but makes 30% more moves, and the
//   time is the same within the run-to-run difference. With FIRST it makes
//   the same moves as 24 FIRST (which already tries the shears first) and
//   tries more matrices, since the second phase starts over. So it is not
//   faster: trying a matrix costs about as little as a move.
// - Cells that are already Niggli-reduced (the usual crystallographic
//   input): the same 1000 cells after Niggli reduction, Linux, one run.
//
//   us/cell                    NIGGLICHECK ON   NIGGLICHECK OFF
//   24 edge moves, BEST             0.030            0.046
//   145 classes, BEST               0.031            0.245
//   3480 all, BEST                  0.030            6.376
//   Niggli                          0.040            0.041
//
//   Niggli quits at once on a reduced cell (0.04 us). Without the check,
//   24 needs one pass of 24 matrices to find nothing to do (0.046 us);
//   with the check (Niggli::IsNiggli, about 0.013 us), every set returns a
//   reduced cell at once and is a little faster than Niggli. On the
//   unreduced cells the check costs about 0.01-0.03 us per cell, within
//   the run-to-run differences. NIGGLICHECK is ON by default.
// - Standard presentation (STANDARD NIGGLI, the default): the descent
//   leaves the shortest edges in any order and with any signs (only 28 of
//   the 1000 cells came out in Niggli form), so its cell is Niggli-reduced
//   afterwards; that gives exactly the Niggli cell of the input (TEST 8).
//   Linux, two runs, us/cell:
//
//                                  random cells    already reduced
//   24 edge moves, BEST            0.383  0.382     0.029  0.029
//   24 edge moves, BEST + Niggli   0.715  0.670     0.029  0.029
//   24 edge moves, FIRST + Niggli  0.639  0.667     0.030  0.029
//   Niggli                         1.172  1.189     0.042  0.043
//
//   Niggli on the cell the descent leaves takes about 0.3 us instead of
//   1.2 us on the original, so 24 + Niggli gives the standard Niggli cell
//   in a little over half the time of Niggli alone. An already reduced
//   cell is returned by NIGGLICHECK without either step.
// - Windows times carry a fixed cost of about 2 us per cell, the same for
//   every set (not traced); it hides the small differences among 12 and
//   24 there. Per matrix tried, Windows and Linux are about equally fast.

#include <cstddef>
#include <exception>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "EisensteinCompare.h"
#include "EisensteinControls.h"
#include "EisensteinPlot.h"
#include "EisensteinReduce.h"
#include "EisensteinTests.h"
#include "G6.h"
#include "HelpEisenstein.h"
#include "LatticeCell.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "ProgramSetup.h"
#include "WebIO.h"

int main(int argc, char* argv[]) {
   const std::string programName("Eisenstein");
   std::cout << "; Eisenstein reduction: shortest edges by matrix moves" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      EisenControls controls;
      const BasicProgramInput<EisenControls> dc_setup(argc, argv, programName, controls);
      const EisensteinSettings& settings = controls.getSettings();

      if (controls.shouldShowHelp()) {
         ShowEisensteinHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         EisensteinTests::RunEisensteinTests(controls);
      }

      if (settings.batchCells > 0) {
         EisensteinCompare::RunBatch(settings);
      }

      const std::vector<LatticeCell>& inputList = dc_setup.getInputList();
      const size_t numInputs = inputList.size();
      if (numInputs == 0) {
         if (!controls.shouldRunTests() && settings.batchCells == 0) {
            std::cout << "; No input cells" << std::endl;
         }
         return 0;
      }

      WebIO webio(argc, argv, programName, numInputs);
      webio.CreateFilenamesAndLinks(numInputs, controls.getPrefix());

      for (size_t inputIndex = 0; inputIndex < numInputs; ++inputIndex) {
         const LRL_Cell cell = inputList[inputIndex].getCell();
         const G6 g6cell = cell;

         std::cout << std::endl << std::string(80, '=') << std::endl;
         std::cout << "; Input " << (inputIndex + 1) << " of " << numInputs << std::endl;
         std::cout << "; Input cell (P) " << LRL_Cell_Degrees(cell) << std::endl;
         std::cout << "; Input cell (G6) " << g6cell << std::endl;
         std::cout << "; Input trace " << std::setprecision(8)
            << EisensteinReduction::TraceOfG6(g6cell) << std::defaultfloat << std::endl;

         const EisensteinCompare::OneCellComparison comparison =
            EisensteinCompare::CompareOneCell(g6cell, settings);
         EisensteinCompare::PrintOneCellComparison(comparison, settings);

         std::cout << std::endl << "; Eisenstein graphics file "
            << webio.m_FullfileNameList[inputIndex] << std::endl;
         GenerateTracePlot(comparison.niggli, webio.m_FileNameList[inputIndex],
            settings.maxTraces, settings.title);
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
