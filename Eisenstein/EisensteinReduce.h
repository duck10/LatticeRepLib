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
// Each matrix is prepared once as a Move: the trace after the move is
// trace(M G M^T) = sum over j,k of (M^T M)jk Gjk, six products with the
// cell's G6 values. The inner loop touches only plain arrays (no
// Matrix_3x3 element access, which checks its index on every call).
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

   // a matrix prepared for the descent: the six coefficients of the new
   // trace in terms of g1..g6, and the matrix entries as a plain array
   struct Move {
      double coef[6] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
      double m[9] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
   };

   inline Move MakeMove(const Matrix_3x3& mat) {
      Move move;
      for (int i = 0; i < 9; ++i) move.m[i] = mat[i];
      double q[3][3];  // M^T M
      for (int j = 0; j < 3; ++j) {
         for (int k = 0; k < 3; ++k) {
            double sum = 0.0;
            for (int i = 0; i < 3; ++i) sum += move.m[3 * i + j] * move.m[3 * i + k];
            q[j][k] = sum;
         }
      }
      // trace = q00 g1 + q11 g2 + q22 g3 + q12 g4 + q02 g5 + q01 g6
      // (g4 = 2 G12, g5 = 2 G02, g6 = 2 G01)
      move.coef[0] = q[0][0];
      move.coef[1] = q[1][1];
      move.coef[2] = q[2][2];
      move.coef[3] = q[1][2];
      move.coef[4] = q[0][2];
      move.coef[5] = q[0][1];
      return move;
   }

   inline std::vector<Move> MakeMoves(const std::vector<Matrix_3x3>& matrices) {
      std::vector<Move> moves;
      moves.reserve(matrices.size());
      for (const Matrix_3x3& mat : matrices) moves.push_back(MakeMove(mat));
      return moves;
   }

   inline double TraceAfterMove(const Move& move, const double g[6]) {
      return move.coef[0] * g[0] + move.coef[1] * g[1] + move.coef[2] * g[2]
         + move.coef[3] * g[3] + move.coef[4] * g[4] + move.coef[5] * g[5];
   }

   // the cell after the move, as G6 values: G' = M G M^T
   inline void ApplyMove(const Move& move, double g[6]) {
      const double G[3][3] = {
         { g[0], 0.5 * g[5], 0.5 * g[4] },
         { 0.5 * g[5], g[1], 0.5 * g[3] },
         { 0.5 * g[4], 0.5 * g[3], g[2] } };
      double t[3][3];
      for (int i = 0; i < 3; ++i) {
         for (int k = 0; k < 3; ++k) {
            double sum = 0.0;
            for (int j = 0; j < 3; ++j) sum += move.m[3 * i + j] * G[j][k];
            t[i][k] = sum;
         }
      }
      double out[3][3];
      for (int i = 0; i < 3; ++i) {
         for (int l = 0; l < 3; ++l) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k) sum += t[i][k] * move.m[3 * l + k];
            out[i][l] = sum;
         }
      }
      g[0] = out[0][0];
      g[1] = out[1][1];
      g[2] = out[2][2];
      g[3] = 2.0 * out[1][2];
      g[4] = 2.0 * out[0][2];
      g[5] = 2.0 * out[0][1];
   }

   // plain values only, so a reduction makes no heap allocation (G6 holds a
   // std::vector; allocation was a large part of the time per cell on
   // Windows for the small matrix sets)
   struct Result {
      double g[6] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };  // the reduced cell, G6
      double trace = 0.0;
      int steps = 0;              // moves made (each lowered the trace)
      long long evaluations = 0;  // matrices tried
      bool hitLimit = false;      // stopped at nmax moves; cell is the last one

      G6 Cell() const { return G6(g[0], g[1], g[2], g[3], g[4], g[5]); }
   };

   // the move to apply next, or -1 if none lowers the trace enough
   inline int ChooseBest(const std::vector<Move>& moves, const double g[6],
      const double threshold, long long& evaluations) {
      int best = -1;
      double bestTrace = threshold;
      const size_t n = moves.size();
      for (size_t i = 0; i < n; ++i) {
         const double trace = TraceAfterMove(moves[i], g);
         if (trace < bestTrace) {
            bestTrace = trace;
            best = static_cast<int>(i);
         }
      }
      evaluations += static_cast<long long>(n);
      return best;
   }

   inline int ChooseFirst(const std::vector<Move>& moves, const double g[6],
      const double threshold, long long& evaluations) {
      const size_t n = moves.size();
      for (size_t i = 0; i < n; ++i) {
         if (TraceAfterMove(moves[i], g) < threshold) {
            evaluations += static_cast<long long>(i + 1);
            return static_cast<int>(i);
         }
      }
      evaluations += static_cast<long long>(n);
      return -1;
   }

   // nmax is separate from settings so a caller can lower it without
   // copying the settings
   inline Result ReduceFrom(const double start[6], const std::vector<Move>& moves,
      const EisensteinSettings& settings, const int nmax) {
      Result result;
      for (size_t i = 0; i < 6; ++i) result.g[i] = start[i];
      while (true) {
         const double trace = result.g[0] + result.g[1] + result.g[2];
         if (result.steps >= nmax) {
            result.hitLimit = true;
            break;
         }
         const double threshold = trace - settings.tolerance * trace;
         const int choice = (settings.descent == DescentChoice::First)
            ? ChooseFirst(moves, result.g, threshold, result.evaluations)
            : ChooseBest(moves, result.g, threshold, result.evaluations);
         if (choice < 0) break;
         ApplyMove(moves[static_cast<size_t>(choice)], result.g);
         ++result.steps;
      }
      result.trace = result.g[0] + result.g[1] + result.g[2];
      return result;
   }

   inline Result Reduce(const G6& start, const std::vector<Move>& moves,
      const EisensteinSettings& settings) {
      const double g[6] = { start[0], start[1], start[2], start[3], start[4], start[5] };
      return ReduceFrom(g, moves, settings, settings.nmax);
   }

   inline bool MatchesTrace(const double trace, const double targetTrace) {
      return trace <= targetTrace + traceMatchTolerance * targetTrace;
   }

} // namespace EisensteinReduction

#endif // EISENSTEINREDUCE_H
