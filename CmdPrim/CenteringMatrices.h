#ifndef CENTERING_MATRICES_H
#define CENTERING_MATRICES_H

// CenteringMatrices.h -- the centered-to-primitive matrices of
// International Tables for Crystallography, Vol. A, Table 5.1.3.1, and the
// primitive cell they give.
//
// Convention: each row of M gives one primitive edge as a combination of the
// conventional edges a, b, c:
//    a_p = M11 a + M12 b + M13 c
//    b_p = M21 a + M22 b + M23 c
//    c_p = M31 a + M32 b + M33 c
// det M = V_primitive / V_conventional = 1 / (lattice points per cell):
//    P: 1     A, B, C, I: 1/2     F: 1/4     R (hexagonal axes, obverse): 1/3
//
// R and H: as in the rest of LatticeRepLib (and the PDB), H is a
// rhombohedral lattice on hexagonal axes, the same as R. A cell in the
// hexagonal setting (90 90 120) gets the obverse matrix; any other R or H
// cell is taken as the primitive rhombohedral cell (the identity), as in
// LatticeConverter::MakePrimitiveCell.

#include <cmath>
#include <sstream>
#include <string>

#include "G6.h"
#include "LRL_Cell.h"
#include "LRL_Vector3.h"

namespace CenteringMatrices {

   // P -- primitive: the identity
   inline Matrix_3x3 P() {
      return Matrix_3x3(
         1.0, 0.0, 0.0,
         0.0, 1.0, 0.0,
         0.0, 0.0, 1.0);
   }

   // A-centered, centering vector (0, 1/2, 1/2):
   //   a_p = a,  b_p = (b+c)/2,  c_p = (-b+c)/2
   inline Matrix_3x3 A() {
      return Matrix_3x3(
         1.0, 0.0, 0.0,
         0.0, 0.5, 0.5,
         0.0, -0.5, 0.5);
   }

   // B-centered, centering vector (1/2, 0, 1/2):
   //   a_p = (a+c)/2,  b_p = b,  c_p = (-a+c)/2
   inline Matrix_3x3 B() {
      return Matrix_3x3(
         0.5, 0.0, 0.5,
         0.0, 1.0, 0.0,
         -0.5, 0.0, 0.5);
   }

   // C-centered, centering vector (1/2, 1/2, 0):
   //   a_p = (a+b)/2,  b_p = (-a+b)/2,  c_p = c
   inline Matrix_3x3 C() {
      return Matrix_3x3(
         0.5, 0.5, 0.0,
         -0.5, 0.5, 0.0,
         0.0, 0.0, 1.0);
   }

   // I-centered, centering vector (1/2, 1/2, 1/2):
   //   a_p = (-a+b+c)/2,  b_p = (a-b+c)/2,  c_p = (a+b-c)/2
   inline Matrix_3x3 I() {
      return Matrix_3x3(
         -0.5, 0.5, 0.5,
         0.5, -0.5, 0.5,
         0.5, 0.5, -0.5);
   }

   // F-centered, centering vectors (0,1/2,1/2), (1/2,0,1/2), (1/2,1/2,0):
   //   a_p = (b+c)/2,  b_p = (a+c)/2,  c_p = (a+b)/2
   inline Matrix_3x3 F() {
      return Matrix_3x3(
         0.0, 0.5, 0.5,
         0.5, 0.0, 0.5,
         0.5, 0.5, 0.0);
   }

   // R on hexagonal axes, obverse setting (the IUCr standard), centering
   // vectors (2/3, 1/3, 1/3) and (1/3, 2/3, 2/3):
   //   a_p = (2a+b+c)/3,  b_p = (-a+b+c)/3,  c_p = (-a-2b+c)/3
   inline Matrix_3x3 R() {
      return Matrix_3x3(
         2.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0,
         -1.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0,
         -1.0 / 3.0, -2.0 / 3.0, 1.0 / 3.0);
   }

   inline bool IsRhombohedralLetter(const std::string& lattice) {
      return !lattice.empty() && (lattice[0] == 'R' || lattice[0] == 'r' || lattice[0] == 'H' || lattice[0] == 'h');
   }

   // a = b = c and alpha = beta = gamma
   inline bool IsRhombohedralSetting(const LRL_Cell& cell) {
      const double tol = 1.0E-6;
      return std::abs(cell[0] - cell[1]) <= tol * cell[0] && std::abs(cell[0] - cell[2]) <= tol * cell[0]
         && std::abs(cell[3] - cell[4]) <= tol && std::abs(cell[3] - cell[5]) <= tol;
   }

   // The matrix for a lattice letter (first character) and its cell
   inline Matrix_3x3 ForLattice(const std::string& lattice, const LRL_Cell& cell) {
      if (lattice.empty()) return P();
      switch (lattice[0]) {
      case 'A': case 'a': return A();
      case 'B': case 'b': return B();
      case 'C': case 'c': return C();
      case 'I': case 'i': return I();
      case 'F': case 'f': return F();
      case 'R': case 'r':
      case 'H': case 'h':
         return LRL_Cell::IsRhomobhedralAsHex(cell) ? R() : P();
      default:            return P();   // P, or unknown -> identity
      }
   }

   // The primitive cell with edges M (a, b, c): with G the metric tensor of
   // the cell, the metric tensor of the primitive cell is M G M^T.
   inline LRL_Cell ApplyToCell(const Matrix_3x3& M, const LRL_Cell& cell) {
      const double a = cell[0];
      const double b = cell[1];
      const double c = cell[2];
      const Matrix_3x3 g(
         a * a, a * b * std::cos(cell[5]), a * c * std::cos(cell[4]),
         a * b * std::cos(cell[5]), b * b, b * c * std::cos(cell[3]),
         a * c * std::cos(cell[4]), b * c * std::cos(cell[3]), c * c);
      const Matrix_3x3 gp = M * g * M.Transpose();
      G6 g6;
      g6[0] = gp[0];
      g6[1] = gp[4];
      g6[2] = gp[8];
      g6[3] = 2.0 * gp[5];
      g6[4] = 2.0 * gp[2];
      g6[5] = 2.0 * gp[1];
      return LRL_Cell(g6);
   }

   // A matrix element as an exact fraction where it is one of the simple
   // crystallographic fractions, otherwise as a decimal
   inline std::string Fraction(const double x) {
      static const double values[] = {
         0.0, 1.0, -1.0, 0.5, -0.5, 1.0 / 3.0, -1.0 / 3.0, 2.0 / 3.0, -2.0 / 3.0,
         0.25, -0.25, 0.75, -0.75 };
      static const char* const names[] = {
         "0", "1", "-1", "1/2", "-1/2", "1/3", "-1/3", "2/3", "-2/3",
         "1/4", "-1/4", "3/4", "-3/4" };
      for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
         if (std::abs(x - values[i]) < 1.0e-9) return names[i];
      }
      std::ostringstream oss;
      oss << x;
      return oss.str();
   }

   // The matrix as [row1  row2  row3], e.g. [1 0 0  0 1/2 1/2  0 -1/2 1/2]
   inline std::string ToString(const Matrix_3x3& M) {
      std::ostringstream oss;
      oss << "["
         << Fraction(M[0]) << " " << Fraction(M[1]) << " " << Fraction(M[2]) << "  "
         << Fraction(M[3]) << " " << Fraction(M[4]) << " " << Fraction(M[5]) << "  "
         << Fraction(M[6]) << " " << Fraction(M[7]) << " " << Fraction(M[8])
         << "]";
      return oss.str();
   }

} // namespace CenteringMatrices

#endif // CENTERING_MATRICES_H
