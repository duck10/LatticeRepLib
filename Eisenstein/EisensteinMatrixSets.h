#ifndef EISENSTEINMATRIXSETS_H
#define EISENSTEINMATRIXSETS_H

// EisensteinMatrixSets.h -- the four matrix sets the Eisenstein descent can use.
//
// Convention (as in B4 * Matrix_3x3): row i of a matrix gives new basis
// vector i as a combination of the old ones, so the metric tensor becomes
// G' = M G M^T and the trace is a^2 + b^2 + c^2 of the new cell.
//
//   12   Shears12:   one edge plus or minus one other edge (a -> a+b, ...)
//   24   Edges24:    the 12 shears and one edge plus or minus both others
//                    (a -> a+b+c, ...). These are the 3D Minkowski moves: if
//                    none shortens an edge, the edges are the shortest
//                    possible, so the descent reaches the minimum trace.
//   3480 Full3480:   every 3x3 matrix with determinant +1 and entries -1,0,1
//   12+24 Shears12Then24: descend with the 12 shears until none helps, then
//                    continue with the 24 (which include the 12)
//   145  Classes145: the 3480 matrices fall into 145 classes of 24. The
//                    members of a class differ only by a rotation-like
//                    signed permutation P (P M: the new vectors reordered,
//                    with signs), which never changes the trace, so one
//                    matrix per class gives the same descent as all 3480.

#include <cmath>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "EdgeTransformationMatrices.h"
#include "EisensteinReduce.h"
#include "EisensteinSettings.h"
#include "LRL_Vector3.h"
#include "Niggli.h"
#include "TransformationMatrices.h"

namespace EisensteinMatrices {

   inline const std::vector<Matrix_3x3>& Full3480() {
      static const std::vector<Matrix_3x3> full = TransformationMatrices::generateUnimodularMatrices(1);
      return full;
   }

   // a matrix with exactly one nonzero entry, +1 or -1, in each row and column
   inline bool IsSignedPermutation(const Matrix_3x3& m) {
      for (int i = 0; i < 3; ++i) {
         int nRow = 0;
         int nCol = 0;
         for (int j = 0; j < 3; ++j) {
            if (std::abs(m[3 * i + j]) > 0.5) ++nRow;
            if (std::abs(m[3 * j + i]) > 0.5) ++nCol;
         }
         if (nRow != 1 || nCol != 1) return false;
      }
      return true;
   }

   inline std::vector<Matrix_3x3> MakeSignedPermutations24() {
      std::vector<Matrix_3x3> perms;
      for (const Matrix_3x3& m : Full3480()) {
         if (IsSignedPermutation(m)) perms.push_back(m);
      }
      return perms;
   }

   // the 24 signed permutations with determinant +1
   inline const std::vector<Matrix_3x3>& SignedPermutations24() {
      static const std::vector<Matrix_3x3> perms = MakeSignedPermutations24();
      return perms;
   }

   // the smallest P M (in Matrix_3x3's element order) over the 24 P: the
   // same for every member of a class, so it names the class
   inline Matrix_3x3 ClassKey(const Matrix_3x3& m) {
      const std::vector<Matrix_3x3>& perms = SignedPermutations24();
      Matrix_3x3 key = perms[0] * m;
      for (size_t i = 1; i < perms.size(); ++i) {
         const Matrix_3x3 pm = perms[i] * m;
         if (pm < key) key = pm;
      }
      return key;
   }

   // one matrix (the class key) per class, in the order the classes first
   // appear in Full3480
   inline std::vector<Matrix_3x3> MakeClasses145() {
      std::vector<Matrix_3x3> reps;
      std::map<Matrix_3x3, size_t> seen;
      for (const Matrix_3x3& m : Full3480()) {
         const Matrix_3x3 key = ClassKey(m);
         if (seen.find(key) == seen.end()) {
            seen[key] = reps.size();
            reps.push_back(key);
         }
      }
      return reps;
   }

   inline const std::vector<Matrix_3x3>& Classes145() {
      static const std::vector<Matrix_3x3> classes = MakeClasses145();
      return classes;
   }

   inline const std::vector<Matrix_3x3>& Shears12() {
      static const std::vector<Matrix_3x3> shears = GetSimpleEdgeTransforms();
      return shears;
   }

   inline const std::vector<Matrix_3x3>& Edges24() {
      static const std::vector<Matrix_3x3> edges = GetAllTransforms();
      return edges;
   }

   inline const std::vector<Matrix_3x3>& MatrixSet(const MatrixSetChoice choice) {
      switch (choice) {
      case MatrixSetChoice::Shears12:   return Shears12();
      case MatrixSetChoice::Edges24:    return Edges24();
      case MatrixSetChoice::Shears12Then24: return Edges24();
      case MatrixSetChoice::Classes145: return Classes145();
      case MatrixSetChoice::Full3480:   return Full3480();
      }
      return Edges24();
   }

   // the set prepared for the descent (EisensteinReduction::Move), built once
   inline const std::vector<EisensteinReduction::Move>& Moves(const MatrixSetChoice choice) {
      static const std::vector<EisensteinReduction::Move> m12 = EisensteinReduction::MakeMoves(Shears12());
      static const std::vector<EisensteinReduction::Move> m24 = EisensteinReduction::MakeMoves(Edges24());
      static const std::vector<EisensteinReduction::Move> m145 = EisensteinReduction::MakeMoves(Classes145());
      static const std::vector<EisensteinReduction::Move> m3480 = EisensteinReduction::MakeMoves(Full3480());
      switch (choice) {
      case MatrixSetChoice::Shears12:   return m12;
      case MatrixSetChoice::Edges24:    return m24;
      case MatrixSetChoice::Shears12Then24: return m24;
      case MatrixSetChoice::Classes145: return m145;
      case MatrixSetChoice::Full3480:   return m3480;
      }
      return m24;
   }

   inline std::string MatrixSetName(const MatrixSetChoice choice) {
      switch (choice) {
      case MatrixSetChoice::Shears12:   return "12 shears";
      case MatrixSetChoice::Edges24:    return "24 edge moves";
      case MatrixSetChoice::Shears12Then24: return "12 then 24";
      case MatrixSetChoice::Classes145: return "145 classes";
      case MatrixSetChoice::Full3480:   return "3480 all";
      }
      return "24 edge moves";
   }

   inline const std::vector<MatrixSetChoice>& AllMatrixSetChoices() {
      static const std::vector<MatrixSetChoice> all = {
         MatrixSetChoice::Shears12, MatrixSetChoice::Edges24, MatrixSetChoice::Shears12Then24,
         MatrixSetChoice::Classes145, MatrixSetChoice::Full3480 };
      return all;
   }

   inline EisensteinReduction::Result UnchangedResult(const G6& start) {
      EisensteinReduction::Result unchanged;
      for (size_t i = 0; i < 6; ++i) unchanged.g[i] = start[i];
      unchanged.trace = EisensteinReduction::TraceOfG6(start);
      return unchanged;
   }

   // NIGGLICHECK: a cell that is already Niggli-reduced has the shortest
   // edges and is in standard presentation, so nothing need be done
   inline bool SkipAsNiggli(const G6& start, const EisensteinSettings& settings) {
      return settings.niggliCheck
         && Niggli::IsNiggli(start, settings.tolerance * EisensteinReduction::TraceOfG6(start));
   }

   // the descent with a matrix-set choice; 12 then 24 is two descents, the
   // second starting where the first stopped (moves, matrices tried and
   // NMAX are counted over both)
   inline EisensteinReduction::Result Descend(const G6& start, const MatrixSetChoice choice,
      const EisensteinSettings& settings) {
      if (choice != MatrixSetChoice::Shears12Then24) {
         return EisensteinReduction::Reduce(start, Moves(choice), settings);
      }
      const EisensteinReduction::Result first =
         EisensteinReduction::Reduce(start, Moves(MatrixSetChoice::Shears12), settings);
      if (first.hitLimit) return first;
      EisensteinReduction::Result second = EisensteinReduction::ReduceFrom(
         first.g, Moves(MatrixSetChoice::Edges24), settings, settings.nmax - first.steps);
      second.steps += first.steps;
      second.evaluations += first.evaluations;
      return second;
   }

   // the descent alone. With NIGGLICHECK on, an already Niggli-reduced cell
   // is returned at once (0 moves, 0 matrices tried).
   inline EisensteinReduction::Result ReduceWith(const G6& start, const MatrixSetChoice choice,
      const EisensteinSettings& settings) {
      if (SkipAsNiggli(start, settings)) return UnchangedResult(start);
      return Descend(start, choice, settings);
   }

   // ReduceWith, then (STANDARD NIGGLI) Niggli reduction of the result, so
   // the cell is in standard presentation. The descent leaves the shortest
   // edges in any order and with any signs, and among cells with the same
   // minimum trace it keeps the first one reached; Niggli's conditions
   // pick one. On a cell with the shortest edges Niggli has little to do.
   // A cell skipped by NIGGLICHECK is already in standard presentation.
   inline EisensteinReduction::Result ReduceToStandard(const G6& start, const MatrixSetChoice choice,
      const EisensteinSettings& settings) {
      if (SkipAsNiggli(start, settings)) return UnchangedResult(start);
      EisensteinReduction::Result result = Descend(start, choice, settings);
      if (settings.standard == StandardChoice::Niggli) {
         const G6 descended = result.Cell();
         G6 standard;
         const double delta = settings.tolerance * result.trace;
         if (Niggli::ReduceWithoutMatrices(descended, standard, delta)) {
            for (size_t i = 0; i < 6; ++i) result.g[i] = standard[i];
            result.trace = EisensteinReduction::TraceOfG6(standard);
         }
      }
      return result;
   }

} // namespace EisensteinMatrices

#endif // EISENSTEINMATRIXSETS_H
