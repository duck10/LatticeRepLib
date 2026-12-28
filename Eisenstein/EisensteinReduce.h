#ifndef EISENSTEINREDUCE_H
#define EISENSTEINREDUCE_H

// EisensteinReduce.h -- reduce a cell to the shortest edges (minimum trace
// a^2 + b^2 + c^2) by applying matrices from a set, with no other goal.
//
// The cell is held as its metric tensor G (G6 g1..g6 as a symmetric 3x3);
// a matrix M gives G' = M G M^T. The trace of G' is computed directly,
// with no conversion to cell parameters or vectors, so the time measured
// is the time of the method (until Dec 2026 each move went G6 -> cell ->
// B4 -> cell -> G6, about 90% of the run time).
//
// Each move must lower the trace by more than tolerance * trace (relative;
// an absolute 1.0E-14 was below rounding, so moves that only reorder an
// equivalent cell could count as improvements).

#include <cstddef>
#include <vector>

#include "EisensteinSettings.h"
#include "G6.h"
#include "LRL_Vector3.h"

namespace EisensteinReduction {

   // a reduced trace this close (relative) to the Niggli trace is a match
   inline const double traceMatchTolerance = 1.0E-9;

   struct Metric {
      double g[3][3] = { { 0.0, 0.0, 0.0 }, { 0.0, 0.0, 0.0 }, { 0.0, 0.0, 0.0 } };
   };

   inline Metric MetricFromG6(const G6& v) {
      Metric m;
      m.g[0][0] = v[0];
      m.g[1][1] = v[1];
      m.g[2][2] = v[2];
      m.g[1][2] = m.g[2][1] = 0.5 * v[3];
      m.g[0][2] = m.g[2][0] = 0.5 * v[4];
      m.g[0][1] = m.g[1][0] = 0.5 * v[5];
      return m;
   }

   inline G6 G6FromMetric(const Metric& m) {
      return G6(m.g[0][0], m.g[1][1], m.g[2][2],
         2.0 * m.g[1][2], 2.0 * m.g[0][2], 2.0 * m.g[0][1]);
   }

   inline double Trace(const Metric& m) {
      return m.g[0][0] + m.g[1][1] + m.g[2][2];
   }

   inline double TraceOfG6(const G6& v) {
      return v[0] + v[1] + v[2];
   }

   // trace of M G M^T without forming it: sum over i of (row i) G (row i)
   inline double TransformedTrace(const Matrix_3x3& mat, const Metric& m) {
      double trace = 0.0;
      for (int i = 0; i < 3; ++i) {
         for (int j = 0; j < 3; ++j) {
            const double mij = mat[3 * i + j];
            if (mij == 0.0) continue;
            for (int k = 0; k < 3; ++k) {
               trace += mij * mat[3 * i + k] * m.g[j][k];
            }
         }
      }
      return trace;
   }

   // M G M^T
   inline Metric Transform(const Matrix_3x3& mat, const Metric& m) {
      double t[3][3];
      for (int i = 0; i < 3; ++i) {
         for (int k = 0; k < 3; ++k) {
            double s = 0.0;
            for (int j = 0; j < 3; ++j) s += mat[3 * i + j] * m.g[j][k];
            t[i][k] = s;
         }
      }
      Metric out;
      for (int i = 0; i < 3; ++i) {
         for (int l = 0; l < 3; ++l) {
            double s = 0.0;
            for (int k = 0; k < 3; ++k) s += t[i][k] * mat[3 * l + k];
            out.g[i][l] = s;
         }
      }
      return out;
   }

   inline G6 TransformG6(const Matrix_3x3& mat, const G6& v) {
      return G6FromMetric(Transform(mat, MetricFromG6(v)));
   }

   struct Result {
      G6 cell;
      double trace = 0.0;
      int steps = 0;              // moves made (each lowered the trace)
      long long evaluations = 0;  // matrices tried
      bool hitLimit = false;      // stopped at nmax moves; cell is the last one
   };

   // the matrix to apply next, or -1 if none lowers the trace enough
   inline int ChooseBest(const std::vector<Matrix_3x3>& matrices, const Metric& m,
      const double threshold, long long& evaluations) {
      int best = -1;
      double bestTrace = threshold;
      for (size_t i = 0; i < matrices.size(); ++i) {
         const double trace = TransformedTrace(matrices[i], m);
         if (trace < bestTrace) {
            bestTrace = trace;
            best = static_cast<int>(i);
         }
      }
      evaluations += static_cast<long long>(matrices.size());
      return best;
   }

   inline int ChooseFirst(const std::vector<Matrix_3x3>& matrices, const Metric& m,
      const double threshold, long long& evaluations) {
      for (size_t i = 0; i < matrices.size(); ++i) {
         ++evaluations;
         if (TransformedTrace(matrices[i], m) < threshold) return static_cast<int>(i);
      }
      return -1;
   }

   inline Result Reduce(const G6& start, const std::vector<Matrix_3x3>& matrices,
      const EisensteinSettings& settings) {
      Metric current = MetricFromG6(start);
      Result result;
      while (true) {
         const double trace = Trace(current);
         if (result.steps >= settings.nmax) {
            result.hitLimit = true;
            break;
         }
         const double threshold = trace - settings.tolerance * trace;
         const int choice = (settings.descent == DescentChoice::First)
            ? ChooseFirst(matrices, current, threshold, result.evaluations)
            : ChooseBest(matrices, current, threshold, result.evaluations);
         if (choice < 0) break;
         current = Transform(matrices[static_cast<size_t>(choice)], current);
         ++result.steps;
      }
      result.cell = G6FromMetric(current);
      result.trace = Trace(current);
      return result;
   }

   inline bool MatchesTrace(const double trace, const double targetTrace) {
      return trace <= targetTrace + traceMatchTolerance * targetTrace;
   }

} // namespace EisensteinReduction

#endif // EISENSTEINREDUCE_H
