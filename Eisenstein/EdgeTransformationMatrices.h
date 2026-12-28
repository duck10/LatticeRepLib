#ifndef  EDGETRANSFORMMATRICES_H
#define EDGETRANSFORMMATRICES_H

#include <vector>

#include "LRL_Vector3.h"

// The 24 edge moves (GetAllTransforms; MATRIXSET 24 in program Eisenstein)
//
// Each matrix changes one edge vector and leaves the other two alone. The
// changed edge becomes itself plus or minus one or both of the others:
//
//    a -> a + i*b + j*c,   i, j in {-1, 0, +1}, not both 0
//
// and the same for b (adding a and c) and for c (adding a and b).
// 3 edges x 8 choices of (i, j) = 24 matrices:
//    12 shears (one coefficient 0):        a -> a +- b,  a -> a +- c, ...
//                                          (GetSimpleEdgeTransforms)
//    12 double moves (both nonzero):       a -> a +- b +- c, ...
//                                          (GetDoubleEdgeTransforms)
//
// Row i of a matrix is new edge i, so each matrix is the identity with
// two off-diagonal entries filled in one row. For example, a -> a - b + c:
//
//     1 -1  1
//     0  1  0
//     0  0  1
//
// The determinant is always +1, so the lattice is unchanged.
//
// A move changes only the length of the edge it replaces, so "no matrix
// lowers the trace" is the same as "no edge can be shortened by adding
// +-1 times the other edges". In 3D those are exactly Minkowski's
// reduction conditions, which guarantee the shortest edges -- why the 24
// never fail, while the 12 shears alone miss cells where only a +- b +- c
// (or the same for b or c) is shorter.

// single edge transforms
const Matrix_3x3 M_a_plus_b(1, 1, 0, 0, 1, 0, 0, 0, 1);
const Matrix_3x3 M_a_minus_b(1, -1, 0, 0, 1, 0, 0, 0, 1);
const Matrix_3x3 M_a_plus_c(1, 0, 1, 0, 1, 0, 0, 0, 1);
const Matrix_3x3 M_a_minus_c(1, 0, -1, 0, 1, 0, 0, 0, 1);

const Matrix_3x3 M_b_plus_a(1, 0, 0, 1, 1, 0, 0, 0, 1);
const Matrix_3x3 M_b_minus_a(1, 0, 0, -1, 1, 0, 0, 0, 1);
const Matrix_3x3 M_b_plus_c(1, 0, 0, 0, 1, 1, 0, 0, 1);
const Matrix_3x3 M_b_minus_c(1, 0, 0, 0, 1, -1, 0, 0, 1);

const Matrix_3x3 M_c_plus_a(1, 0, 0, 0, 1, 0, 1, 0, 1);
const Matrix_3x3 M_c_minus_a(1, 0, 0, 0, 1, 0, -1, 0, 1);
const Matrix_3x3 M_c_plus_b(1, 0, 0, 0, 1, 0, 0, 1, 1);
const Matrix_3x3 M_c_minus_b(1, 0, 0, 0, 1, 0, 0, -1, 1);

inline const std::vector<Matrix_3x3> SimpleEdgeTransforms = {
   M_a_plus_b, M_a_minus_b, M_a_plus_c, M_a_minus_c,
   M_b_plus_a, M_b_minus_a, M_b_plus_c, M_b_minus_c,
   M_c_plus_a, M_c_minus_a, M_c_plus_b, M_c_minus_b
};

inline std::vector<Matrix_3x3> GetSimpleEdgeTransforms() {
   return SimpleEdgeTransforms;
}

//double edge transforms
const Matrix_3x3 M_a_plus_b_plus_c(1, 1, 1, 0, 1, 0, 0, 0, 1);
const Matrix_3x3 M_a_plus_b_minus_c(1, 1, -1, 0, 1, 0, 0, 0, 1);
const Matrix_3x3 M_a_minus_b_plus_c(1, -1, 1, 0, 1, 0, 0, 0, 1);
const Matrix_3x3 M_a_minus_b_minus_c(1, -1, -1, 0, 1, 0, 0, 0, 1);

const Matrix_3x3 M_b_plus_a_plus_c(1, 0, 0, 1, 1, 1, 0, 0, 1);
const Matrix_3x3 M_b_plus_a_minus_c(1, 0, 0, 1, 1, -1, 0, 0, 1);
const Matrix_3x3 M_b_minus_a_plus_c(1, 0, 0, -1, 1, 1, 0, 0, 1);
const Matrix_3x3 M_b_minus_a_minus_c(1, 0, 0, -1, 1, -1, 0, 0, 1);

const Matrix_3x3 M_c_plus_a_plus_b(1, 0, 0, 0, 1, 0, 1, 1, 1);
const Matrix_3x3 M_c_plus_a_minus_b(1, 0, 0, 0, 1, 0, 1, -1, 1);
const Matrix_3x3 M_c_minus_a_plus_b(1, 0, 0, 0, 1, 0, -1, 1, 1);
const Matrix_3x3 M_c_minus_a_minus_b(1, 0, 0, 0, 1, 0, -1, -1, 1);

inline const std::vector<Matrix_3x3> DoubleEdgeTransforms = {
   M_a_plus_b_plus_c, M_a_plus_b_minus_c, M_a_minus_b_plus_c, M_a_minus_b_minus_c,
   M_b_plus_a_plus_c, M_b_plus_a_minus_c, M_b_minus_a_plus_c, M_b_minus_a_minus_c,
   M_c_plus_a_plus_b, M_c_plus_a_minus_b, M_c_minus_a_plus_b, M_c_minus_a_minus_b
};

inline std::vector<Matrix_3x3> GetDoubleEdgeTransforms() {
   return DoubleEdgeTransforms;
}

inline std::vector<Matrix_3x3> GetAllTransforms() {
   std::vector<Matrix_3x3> transforms = SimpleEdgeTransforms;
   transforms.insert(transforms.end(), 
      DoubleEdgeTransforms.begin(), DoubleEdgeTransforms.end());
   return transforms;
}

#endif // ! EDGETRANSFORMMATRICES_H

