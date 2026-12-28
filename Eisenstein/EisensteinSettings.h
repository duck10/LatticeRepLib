#ifndef EISENSTEINSETTINGS_H
#define EISENSTEINSETTINGS_H

// EisensteinSettings.h -- the settings of one Eisenstein run. EisenControls
// fills one from the controls; the reductions, the batch comparison and the
// self-tests read a copy, so a test can change a setting without touching
// the controls.

#include <string>

// which matrices the descent may apply
enum class MatrixSetChoice {
   Shears12,    // a -> a +- b, etc.: one edge plus or minus one other edge
   Edges24,     // the 12 shears plus a -> a +- b +- c, etc. (the 3D Minkowski moves)
   Shears12Then24, // descend with the 12 shears, then finish with the 24
   Classes145,  // one matrix from each class of the 3480 that give the same trace
   Full3480     // every 3x3 matrix with determinant +1 and entries -1, 0, 1
};

// how the descent chooses its next move
enum class DescentChoice {
   Best,   // try every matrix, take the one with the lowest trace
   First   // take the first matrix (in list order) that lowers the trace
};

// what is done to the cell after the descent
enum class StandardChoice {
   None,   // the cell as the descent left it (shortest edges, any order and signs)
   Niggli  // Niggli-reduce it: the standard presentation
};

struct EisensteinSettings {
   MatrixSetChoice matrixSet = MatrixSetChoice::Edges24;
   DescentChoice descent = DescentChoice::Best;

   // a move must lower the trace by more than tolerance * trace (relative,
   // so the test is above rounding for any cell size)
   double tolerance = 1.0E-12;

   // NIGGLICHECK: if the input cell is already Niggli-reduced, its edges
   // are the shortest, so return it without a descent
   bool niggliCheck = true;

   // STANDARD: put the reduced cell in standard (Niggli) presentation
   StandardChoice standard = StandardChoice::Niggli;

   // most moves in one reduction; when reached, the last cell is returned
   // with a note
   int nmax = 500;

   // BATCH n: compare all matrix sets on n random cells (0 = off)
   int batchCells = 0;

   // random cells for BATCH: a random Delone-reduced cell transformed by
   // this many random matrices from the 3480 set
   int skew = 4;

   // timing of one input cell: the reduction is repeated this many times
   int timingRepeats = 100;

   // every timing is done this many times and the shortest is reported
   // (the shortest is the run least disturbed by the rest of the computer)
   int timingRounds = 5;

   int maxTraces = 30;   // points in the trace-distribution plot
   std::string title;    // TITLE, shown on the plot
};

#endif // EISENSTEINSETTINGS_H
