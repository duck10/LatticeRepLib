#ifndef EISENSTEINCOMPARE_H
#define EISENSTEINCOMPARE_H

// EisensteinCompare.h -- timing and checking the Eisenstein descent against
// Niggli reduction: one input cell (CompareOneCell) or a batch of random
// cells over every matrix set and both descents (RunBatch).
// The Niggli-reduced cell has the shortest edges, so its trace is the
// target; a descent that stops above it has failed.

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "EisensteinMatrixSets.h"
#include "EisensteinReduce.h"
#include "EisensteinSettings.h"
#include "G6.h"
#include "Niggli.h"
#include "rhrand.h"
#include "S6.h"

namespace EisensteinCompare {

   inline G6 NiggliReduce(const G6& cell, const EisensteinSettings& settings) {
      G6 out;
      const double delta = settings.tolerance * EisensteinReduction::TraceOfG6(cell);
      if (!Niggli::ReduceWithoutMatrices(cell, out, delta)) {
         std::cout << "; Note: Niggli reduction did not finish for " << cell << std::endl;
      }
      return out;
   }

   inline double ElapsedMicroseconds(const std::chrono::steady_clock::time_point& start) {
      const std::chrono::duration<double, std::micro> d = std::chrono::steady_clock::now() - start;
      return d.count();
   }

   inline std::string DescentName(const DescentChoice d) {
      return (d == DescentChoice::First) ? "FIRST" : "BEST";
   }

   // a random Delone-reduced cell transformed by skew random matrices from
   // the 3480 set (SEED makes the series reproducible)
   inline G6 RandomSkewedCell(const int skew) {
      const std::vector<Matrix_3x3>& full = EisensteinMatrices::Full3480();
      G6 cell = G6(S6::randDeloneReduced());
      for (int i = 0; i < skew; ++i) {
         size_t k = static_cast<size_t>(SharedRHrand().urand() * static_cast<double>(full.size()));
         if (k >= full.size()) k = full.size() - 1;
         cell = EisensteinReduction::TransformG6(full[k], cell);
      }
      return cell;
   }

   // ---------------------------------------------------------------------
   // one input cell
   // ---------------------------------------------------------------------

   struct OneCellComparison {
      EisensteinReduction::Result eisenstein;
      double eisensteinMicroseconds = 0.0;
      G6 niggli;
      double niggliTrace = 0.0;
      double niggliMicroseconds = 0.0;
   };

   inline OneCellComparison CompareOneCell(const G6& cell, const EisensteinSettings& settings) {
      OneCellComparison c;
      const int repeats = std::max(1, settings.timingRepeats);

      const int rounds = std::max(1, settings.timingRounds);
      c.eisenstein = EisensteinMatrices::ReduceToStandard(cell, settings.matrixSet, settings);
      c.niggli = NiggliReduce(cell, settings);
      c.niggliTrace = EisensteinReduction::TraceOfG6(c.niggli);

      // the sums keep the compiler from dropping the repeated runs; each
      // timing is done ROUNDS times and the shortest kept
      volatile double sink = 0.0;
      for (int round = 0; round < rounds; ++round) {
         const auto t0 = std::chrono::steady_clock::now();
         for (int i = 0; i < repeats; ++i) sink = sink + EisensteinMatrices::ReduceToStandard(cell, settings.matrixSet, settings).trace;
         const double e = ElapsedMicroseconds(t0) / static_cast<double>(repeats);
         if (round == 0 || e < c.eisensteinMicroseconds) c.eisensteinMicroseconds = e;

         const auto t1 = std::chrono::steady_clock::now();
         for (int i = 0; i < repeats; ++i) sink = sink + NiggliReduce(cell, settings)[0];
         const double n = ElapsedMicroseconds(t1) / static_cast<double>(repeats);
         if (round == 0 || n < c.niggliMicroseconds) c.niggliMicroseconds = n;
      }
      return c;
   }

   inline void PrintOneCellComparison(const OneCellComparison& c, const EisensteinSettings& settings) {
      const std::string name = EisensteinMatrices::MatrixSetName(settings.matrixSet)
         + ", " + DescentName(settings.descent)
         + ((settings.standard == StandardChoice::Niggli) ? " + Niggli" : "");
      std::cout << "; " << std::left << std::setw(36) << "method" << std::right
         << std::setw(14) << "trace" << std::setw(8) << "moves"
         << std::setw(12) << "matrices" << std::setw(12) << "time (us)" << std::endl;
      std::cout << "; " << std::left << std::setw(36) << name << std::right << std::fixed
         << std::setprecision(6) << std::setw(14) << c.eisenstein.trace
         << std::setw(8) << c.eisenstein.steps << std::setw(12) << c.eisenstein.evaluations
         << std::setprecision(3) << std::setw(12) << c.eisensteinMicroseconds << std::endl;
      std::cout << "; " << std::left << std::setw(36) << "Niggli" << std::right
         << std::setprecision(6) << std::setw(14) << c.niggliTrace
         << std::setw(8) << "" << std::setw(12) << ""
         << std::setprecision(3) << std::setw(12) << c.niggliMicroseconds << std::endl;
      std::cout << std::defaultfloat;
      std::cout << "; times are the mean of " << std::max(1, settings.timingRepeats)
         << " runs (REPEAT), shortest of " << std::max(1, settings.timingRounds)
         << " such timings (ROUNDS)" << std::endl;
      std::cout << "; shortest edges reached (trace equals Niggli trace): "
         << (EisensteinReduction::MatchesTrace(c.eisenstein.trace, c.niggliTrace) ? "yes" : "NO")
         << std::endl;
      if (c.eisenstein.hitLimit) {
         std::cout << "; Note: the descent stopped at NMAX " << settings.nmax
            << " moves; the cell shown is the last one" << std::endl;
      }
      std::cout << "; Eisenstein cell (G6) " << c.eisenstein.Cell() << std::endl;
      std::cout << "; Niggli cell (G6)     " << c.niggli << std::endl;
      if (settings.standard == StandardChoice::None) {
         std::cout << "; (STANDARD NONE: the Eisenstein cell has the shortest edges but is not put in a"
            << " standard form, so signs and order can differ from Niggli)" << std::endl;
      }
   }

   // ---------------------------------------------------------------------
   // batch of random cells
   // ---------------------------------------------------------------------

   struct BatchRow {
      std::string name;
      int failures = 0;
      int hitLimit = 0;
      long long steps = 0;
      int maxSteps = 0;
      long long evaluations = 0;
      double microseconds = 0.0;
   };

   inline BatchRow RunOneSet(const std::vector<G6>& cells, const std::vector<double>& niggliTraces,
      const MatrixSetChoice choice, const DescentChoice descent, const StandardChoice standard,
      const EisensteinSettings& base) {
      EisensteinSettings settings(base);
      settings.matrixSet = choice;
      settings.descent = descent;
      settings.standard = standard;
      BatchRow row;
      row.name = EisensteinMatrices::MatrixSetName(choice) + ", " + DescentName(descent)
         + ((standard == StandardChoice::Niggli) ? " + Niggli" : "");
      std::vector<EisensteinReduction::Result> results(cells.size());
      const int rounds = std::max(1, settings.timingRounds);
      for (int round = 0; round < rounds; ++round) {
         const auto t0 = std::chrono::steady_clock::now();
         for (size_t i = 0; i < cells.size(); ++i) {
            results[i] = EisensteinMatrices::ReduceToStandard(cells[i], choice, settings);
         }
         const double e = ElapsedMicroseconds(t0);
         if (round == 0 || e < row.microseconds) row.microseconds = e;
      }

      for (size_t i = 0; i < results.size(); ++i) {
         const EisensteinReduction::Result& r = results[i];
         if (!EisensteinReduction::MatchesTrace(r.trace, niggliTraces[i])) ++row.failures;
         if (r.hitLimit) ++row.hitLimit;
         row.steps += r.steps;
         row.maxSteps = std::max(row.maxSteps, r.steps);
         row.evaluations += r.evaluations;
      }
      return row;
   }

   inline void PrintBatchRow(const BatchRow& row, const size_t nCells) {
      const double n = static_cast<double>(nCells);
      std::cout << "; " << std::left << std::setw(30) << row.name << std::right
         << std::setw(9) << row.failures << std::setw(7) << row.hitLimit
         << std::fixed << std::setprecision(2)
         << std::setw(9) << static_cast<double>(row.steps) / n
         << std::setw(6) << row.maxSteps
         << std::setprecision(1) << std::setw(12) << static_cast<double>(row.evaluations) / n
         << std::setprecision(3) << std::setw(12) << row.microseconds / n << std::endl;
      std::cout << std::defaultfloat;
   }

   inline void PrintBatchTable(const std::vector<G6>& cells, const std::vector<double>& niggliTraces,
      const double niggliMicroseconds, const EisensteinSettings& settings) {
      const double nCells = static_cast<double>(cells.size());
      std::cout << "; " << std::left << std::setw(30) << "matrix set, descent" << std::right
         << std::setw(9) << "failures" << std::setw(7) << "NMAX"
         << std::setw(9) << "moves" << std::setw(6) << "max"
         << std::setw(12) << "matrices" << std::setw(12) << "us/cell" << std::endl;
      // the descents alone, then 24 followed by Niggli reduction (standard
      // presentation, as STANDARD NIGGLI does for input cells)
      for (const MatrixSetChoice choice : EisensteinMatrices::AllMatrixSetChoices()) {
         for (const DescentChoice descent : { DescentChoice::Best, DescentChoice::First }) {
            PrintBatchRow(RunOneSet(cells, niggliTraces, choice, descent, StandardChoice::None, settings),
               cells.size());
         }
      }
      for (const DescentChoice descent : { DescentChoice::Best, DescentChoice::First }) {
         PrintBatchRow(RunOneSet(cells, niggliTraces, MatrixSetChoice::Edges24, descent,
            StandardChoice::Niggli, settings), cells.size());
      }
      std::cout << "; " << std::left << std::setw(30) << "Niggli" << std::right
         << std::setw(55) << std::fixed << std::setprecision(3)
         << niggliMicroseconds / nCells << std::endl;
      std::cout << std::defaultfloat;
   }

   inline void RunBatch(const EisensteinSettings& settings) {
      const int nCells = settings.batchCells;
      std::cout << "; BATCH: " << nCells << " random cells (Delone-reduced, then SKEW "
         << settings.skew << " random matrices from the 3480 set), TOLERANCE "
         << settings.tolerance << ", NMAX " << settings.nmax << ", NIGGLICHECK "
         << (settings.niggliCheck ? "ON" : "OFF") << std::endl;
      std::cout << "; times: shortest of ROUNDS " << std::max(1, settings.timingRounds)
         << " timings of all the cells" << std::endl;

      std::vector<G6> cells;
      cells.reserve(static_cast<size_t>(nCells));
      for (int i = 0; i < nCells; ++i) cells.push_back(RandomSkewedCell(settings.skew));

      // build the matrix sets before timing anything
      for (const MatrixSetChoice choice : EisensteinMatrices::AllMatrixSetChoices()) {
         EisensteinMatrices::Moves(choice);
      }

      std::vector<double> niggliTraces(cells.size());
      double niggliMicroseconds = 0.0;
      for (int round = 0; round < std::max(1, settings.timingRounds); ++round) {
         const auto t0 = std::chrono::steady_clock::now();
         for (size_t i = 0; i < cells.size(); ++i) {
            niggliTraces[i] = EisensteinReduction::TraceOfG6(NiggliReduce(cells[i], settings));
         }
         const double e = ElapsedMicroseconds(t0);
         if (round == 0 || e < niggliMicroseconds) niggliMicroseconds = e;
      }

      PrintBatchTable(cells, niggliTraces, niggliMicroseconds, settings);

      // the same cells, already Niggli-reduced: the usual case when a
      // crystallographer starts from a reduced cell
      std::vector<G6> reducedCells;
      reducedCells.reserve(cells.size());
      for (const G6& cell : cells) reducedCells.push_back(NiggliReduce(cell, settings));
      double reducedNiggliMicroseconds = 0.0;
      for (int round = 0; round < std::max(1, settings.timingRounds); ++round) {
         volatile double sink = 0.0;
         const auto t0 = std::chrono::steady_clock::now();
         for (const G6& cell : reducedCells) sink = sink + NiggliReduce(cell, settings)[0];
         const double e = ElapsedMicroseconds(t0);
         if (round == 0 || e < reducedNiggliMicroseconds) reducedNiggliMicroseconds = e;
      }
      std::cout << ";" << std::endl;
      std::cout << "; the same cells, already Niggli-reduced (NIGGLICHECK "
         << (settings.niggliCheck ? "ON" : "OFF") << ")" << std::endl;
      PrintBatchTable(reducedCells, niggliTraces, reducedNiggliMicroseconds, settings);

      std::cout << "; failures: trace above the Niggli trace (edges not shortest);"
         << " NMAX: cells that hit the move limit;" << std::endl;
      std::cout << "; moves and matrices: means per cell; max: most moves for one cell;" << std::endl;
      std::cout << "; + Niggli: the descent, then Niggli reduction of its cell (standard presentation)" << std::endl;
   }

} // namespace EisensteinCompare

#endif // EISENSTEINCOMPARE_H
