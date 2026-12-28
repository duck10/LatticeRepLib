#ifndef BUNIQUE_CONTROLS_H
#define BUNIQUE_CONTROLS_H

#include "BaseControlVariables.h"
#include "InputHandler.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "LRL_StringTools.h"
#include "LRL_ToString.h"
#include "Matrix_3x3.h"
#include "MatrixCellOperator.h"

#include <cmath>
#include <cstddef>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class BUniqueControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const BUniqueControls& ctrl) {
      os << "; BUniqueControls" << std::endl;
      os << ";   show controls " << ((ctrl.showControls) ? "true" : "false") << std::endl;
      os << ";   webRun " << ((ctrl.webRun) ? "true" : "false") << std::endl;
      os << ";   angle tolerance " << ctrl.angleTolerance << " degrees" << std::endl;
      os << ";   run tests " << ((ctrl.testMode) ? "true" : "false");
      if (ctrl.testMode) {
         if (ctrl.testNumbers.empty()) {
            os << "  tests: all";
         }
         else {
            os << "  tests:";
            for (const int n : ctrl.testNumbers) os << " " << n;
         }
      }
      os << std::endl;
      return os;
   }

   BUniqueControls() {
      // HELP or ? -- print the help text (HelpBUnique.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // ANGLETOLERANCE d -- an angle within d degrees of 90 counts as a right angle.
      InputHandler::registerHandler("ANGLETOLERANCE", .35,
         [this](BaseControlVariables&, const std::string& value) {
            try {
               const double d = std::stod(value);
               if (d > 0.0) {
                  angleTolerance = d;
               }
               else {
                  std::cout << "; Warning: ANGLETOLERANCE must be positive -- ignored" << std::endl;
               }
            }
            catch (...) {
               std::cout << "; Warning: Invalid ANGLETOLERANCE value: " << value << " -- ignored" << std::endl;
            }
         });

      // TEST -- run the self-tests in BUnique.cpp before processing any input.
      // Same convention as CmdLMP3:
      //   TEST            run all tests
      //   TEST n          add test n to the list of tests to run
      //   TEST n1 n2 ...  add several tests in one line
      //   TEST may be repeated on separate lines; each occurrence adds to the list.
      //   TEST 0          run all tests (clears any accumulated list)
      //   TEST 999        list the tests
      //   Negative or non-numeric values are ignored with a warning.
      InputHandler::registerHandler("TEST", .35,
         [this](BaseControlVariables&, const std::string& value) {
            testMode = true;
            if (value.empty() || LRL_StringTools::strToupper(value) == "TEST") {
               return; // no numbers on this line -- run all, unless other TEST lines add numbers
            }
            std::istringstream iss(value);
            std::string token;
            while (iss >> token) {
               try {
                  const int n = std::stoi(token);
                  if (n < 0) {
                     std::cout << "; Warning: Negative test number " << n << " ignored" << std::endl;
                  }
                  else if (n == 0) {
                     testNumbers.clear();
                  }
                  else {
                     testNumbers.push_back(n);
                  }
               }
               catch (...) {
                  std::cout << "; Warning: Invalid test number: " << token << " -- ignored" << std::endl;
               }
            }
         });
   }

   bool shouldShowHelp() const { return helpRequested; }
   bool shouldRunTests() const { return testMode; }
   double getAngleTolerance() const { return angleTolerance; }

   // an empty list means run all tests
   const std::vector<int>& getTestNumbers() const { return testNumbers; }

   bool shouldRunTest(const int n) const {
      if (!testMode) return false;
      if (testNumbers.empty()) return true;
      for (const int t : testNumbers) {
         if (t == n) return true;
      }
      return false;
   }

private:
   bool helpRequested = false;
   bool testMode = false;
   double angleTolerance = 1.0E-4; // degrees
   std::vector<int> testNumbers;
};

// ---------------------------------------------------------------------------
// The program's computations (used by BUnique.cpp and BUniqueTests.h)
// ---------------------------------------------------------------------------

// Matrices act on the basis by rows: row i gives new axis i in terms of
// the old a, b, c (the convention of operator*(Matrix_3x3, LRL_Cell)).
// All have determinant +1.

const Matrix_3x3 identityMatrix(1, 0, 0, 0, 1, 0, 0, 0, 1);
const Matrix_3x3 alphaToBeta(0, 0, 1, 1, 0, 0, 0, 1, 0);   // (a',b',c') = (c, a, b):  beta' = alpha
const Matrix_3x3 gammaToBeta(0, 1, 0, 0, 0, 1, 1, 0, 0);   // (a',b',c') = (b, c, a):  beta' = gamma
const Matrix_3x3 exchangeAC(0, 0, 1, 0, -1, 0, 1, 0, 0);   // (a',b',c') = (c, -b, a): beta' = beta
const Matrix_3x3 makeObtuse(-1, 0, 0, 0, -1, 0, 0, 0, 1);  // (a',b',c') = (-a, -b, c): beta' = 180 - beta

struct BUniqueResult {
   bool accepted = false;
   std::string lattice;
   LRL_Cell cell;
   Matrix_3x3 matrix;
   std::string message;
};

inline bool IsRightAngle(const double angleRadians, const double toleranceDegrees) {
   const double degrees = angleRadians * 180.0 / (4.0 * std::atan(1.0));
   return std::abs(degrees - 90.0) <= toleranceDegrees;
}

// index (0, 1 or 2 for alpha, beta, gamma) of the one angle that is not 90
// degrees, or -1 when the cell does not have exactly two right angles
inline int UniqueAngleIndex(const LRL_Cell& cell, const double toleranceDegrees) {
   int rightAngles = 0;
   int unique = -1;
   for (int i = 0; i < 3; ++i) {
      if (IsRightAngle(cell[static_cast<size_t>(3 + i)], toleranceDegrees)) {
         ++rightAngles;
      }
      else {
         unique = i;
      }
   }
   return (rightAngles == 2) ? unique : -1;
}

// A, B, C centering letters name the face that is centered; after a
// permutation of the axes the letter must follow the axis it names.
// P, I, F (and anything else) are unchanged.
inline std::string RelabelCentering(const std::string& lattice, const Matrix_3x3& m) {
   const std::string faces = "ABC";
   const size_t oldAxis = faces.find(lattice);
   if (lattice.size() != 1 || oldAxis == std::string::npos) return lattice;
   for (size_t newAxis = 0; newAxis < 3; ++newAxis) {
      if (std::abs(m[static_cast<int>(3 * newAxis + oldAxis)]) > 0.5) {
         return std::string(1, faces[newAxis]);
      }
   }
   return lattice;
}

inline BUniqueResult MakeBUnique(const std::string& lattice, const LRL_Cell& input, const double toleranceDegrees) {
   BUniqueResult result;
   result.lattice = lattice;
   const int unique = UniqueAngleIndex(input, toleranceDegrees);
   if (unique < 0) {
      result.message = "; input cell does not have exactly two 90 degree angles: "
         + lattice + " " + LRL_ToString(LRL_Cell_Degrees(input));
      return result;
   }

   Matrix_3x3 m = identityMatrix;
   if (unique == 0) m = alphaToBeta;
   if (unique == 2) m = gammaToBeta;

   LRL_Cell cell = m * input;
   if (cell[0] > cell[2]) {
      m = exchangeAC * m;
      cell = m * input;
   }
   if (cell[4] < 2.0 * std::atan(1.0)) {   // beta < 90 degrees
      m = makeObtuse * m;
      cell = m * input;
   }

   result.accepted = true;
   result.cell = cell;
   result.matrix = m;
   result.lattice = RelabelCentering(lattice, m);
   return result;
}

#endif // BUNIQUE_CONTROLS_H
