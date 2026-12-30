#ifndef RECIPROCALLATTICE_H
#define RECIPROCALLATTICE_H

// ReciprocalLattice.h -- the conventional cell of the reciprocal lattice of
// a cell given with a lattice letter (used by CmdInverse and its tests).
//
// For a centered lattice the reciprocal of the conventional cell is NOT a
// cell of the reciprocal lattice with the reciprocal letter: the reciprocal
// lattice is a sublattice of the lattice of the reciprocal cell, so some
// edges must be lengthened. With a*, b*, c* the edges of the reciprocal of
// the conventional cell (angles unchanged):
//
//    P  ->  P  (a*,  b*,  c*)
//    I  ->  F  (2a*, 2b*, 2c*)      F  ->  I  (2a*, 2b*, 2c*)
//    C  ->  C  (2a*, 2b*, c*)       A  ->  A  (a*, 2b*, 2c*)
//    B  ->  B  (2a*, b*, 2c*)
//    R, H (hexagonal setting a = b, 90 90 120)  ->  same letter,
//           hexagonal cell (2/a, 2/a, 3/c, 90 90 120)
//    R, H (rhombohedral setting a = b = c, alpha = beta = gamma)  ->  same
//           letter, (a*, b*, c*): that cell is primitive, and its
//           reciprocal is again a rhombohedral cell
//
// Each result is checked: the primitive cell of the result must be the same
// lattice (the same Niggli-reduced cell) as the reciprocal of the primitive
// cell of the input. If it is not (for example R or H in neither setting,
// or a letter not listed above), the result is the reciprocal of the
// primitive cell, with the letter P.
// (Until Dec 2026 CmdInverse exchanged I and F without lengthening the
// edges: I 10 10 10 90 90 90 gave F 0.1 ..., the reciprocal lattice is
// F 0.2 ....)

#include <cmath>
#include <string>

#include "G6.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "LRL_StringTools.h"
#include "Niggli.h"
#include "S6.h"
#include "Selling.h"

namespace ReciprocalLattice {

   struct Result {
      std::string lattice;
      LRL_Cell cell;
      bool primitiveFallback = false;  // the letter rule did not apply
   };

   inline G6 ReducedPrimitive(const std::string& lattice, const LRL_Cell& cell) {
      G6 reduced;
      Niggli::Reduce(G6(LatticeConverter::MakePrimitiveCell(lattice, cell)), reduced);
      return reduced;
   }

   // two reduced G6 of the same lattice: equal Niggli cells, or (for a cell
   // on a Niggli boundary, where rounding can give either of two settings)
   // Selling-reduced S6 that agree under one of the 24 S6 reflections
   inline bool SameLattice(const G6& a, const G6& b) {
      double diff = 0.0;
      double size = 0.0;
      for (size_t i = 0; i < 6; ++i) {
         diff += (a[i] - b[i]) * (a[i] - b[i]);
         size += b[i] * b[i];
      }
      if (diff <= 1.0E-12 * size) return true;
      S6 sa;
      S6 sb;
      Selling::Reduce(S6(a), sa);
      Selling::Reduce(S6(b), sb);
      const S6 match = sa.FindBestMatchAmongReflections(sb);
      return (sa - match).norm() <= 1.0E-6 * sa.norm();
   }

   inline bool IsHexagonalSetting(const LRL_Cell& cell) {
      const double pi = 4.0 * std::atan(1.0);
      const double tol = 1.0E-6;
      return std::abs(cell[0] - cell[1]) <= tol * cell[0]
         && std::abs(cell[3] - pi / 2.0) <= tol && std::abs(cell[4] - pi / 2.0) <= tol
         && std::abs(cell[5] - 2.0 * pi / 3.0) <= tol;
   }

   // a = b = c and alpha = beta = gamma
   inline bool IsRhombohedralSetting(const LRL_Cell& cell) {
      const double tol = 1.0E-6;
      return std::abs(cell[0] - cell[1]) <= tol * cell[0] && std::abs(cell[0] - cell[2]) <= tol * cell[0]
         && std::abs(cell[3] - cell[4]) <= tol && std::abs(cell[3] - cell[5]) <= tol;
   }

   // the letter rule above; ok is false when no rule applies
   inline Result ApplyLetterRule(const std::string& letter, const LRL_Cell& cell, bool& ok) {
      const LRL_Cell star = cell.Inverse();
      Result r;
      r.lattice = letter;
      r.cell = star;
      ok = true;
      if (letter == "P") {
      }
      else if (letter == "I" || letter == "F") {
         r.lattice = (letter == "I") ? "F" : "I";
         r.cell[0] = 2.0 * star[0];
         r.cell[1] = 2.0 * star[1];
         r.cell[2] = 2.0 * star[2];
      }
      else if (letter == "C") {
         r.cell[0] = 2.0 * star[0];
         r.cell[1] = 2.0 * star[1];
      }
      else if (letter == "A") {
         r.cell[1] = 2.0 * star[1];
         r.cell[2] = 2.0 * star[2];
      }
      else if (letter == "B") {
         r.cell[0] = 2.0 * star[0];
         r.cell[2] = 2.0 * star[2];
      }
      else if ((letter == "R" || letter == "H") && IsHexagonalSetting(cell)) {
         r.cell = LRL_Cell(2.0 / cell[0], 2.0 / cell[0], 3.0 / cell[2], 90.0, 90.0, 120.0);
      }
      else if ((letter == "R" || letter == "H") && IsRhombohedralSetting(cell)) {
         // primitive already: the reciprocal cell itself, also rhombohedral
      }
      else {
         ok = false;
      }
      return r;
   }

   inline Result Reciprocal(const std::string& latticeIn, const LRL_Cell& cell) {
      const std::string letter = LRL_StringTools::strToupper(latticeIn);
      const LRL_Cell primitiveStar = LatticeConverter::MakePrimitiveCell(letter, cell).Inverse();
      bool ok = false;
      Result r = ApplyLetterRule(letter, cell, ok);
      if (ok) {
         G6 truth;
         Niggli::Reduce(G6(primitiveStar), truth);
         ok = SameLattice(ReducedPrimitive(r.lattice, r.cell), truth);
      }
      if (!ok) {
         r.lattice = "P";
         r.cell = primitiveStar;
         r.primitiveFallback = true;
      }
      return r;
   }

} // namespace ReciprocalLattice

#endif // RECIPROCALLATTICE_H
