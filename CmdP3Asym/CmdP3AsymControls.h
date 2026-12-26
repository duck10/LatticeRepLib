#ifndef CMD_P3_ASYM_CONTROLS_H
#define CMD_P3_ASYM_CONTROLS_H

// CmdP3AsymControls.h -- the controls of CmdP3Asym, and the change it makes.

#include "B4.h"
#include "BaseControlVariables.h"
#include "G6.h"
#include "InputHandler.h"
#include "LRL_Cell.h"
#include "LRL_StringTools.h"
#include "LRL_Vector3.h"

#include <cstddef>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

inline std::vector<Vector_3> GetBaseVectors(const LRL_Cell& cell) {
   const B4 b4(cell);
   return { b4[0], b4[1], b4[2] };
}

// Dec 2026: the cell is built from the vectors' G6 (squared lengths and
// twice the dot products). It used to put the dot products themselves where
// the angles belong, so even epsilon 0 did not give back the input cell.
inline LRL_Cell GetCellFromBaseVectors(const std::vector<Vector_3>& vecs) {
   G6 g;
   g[0] = vecs[0].Dot(vecs[0]);
   g[1] = vecs[1].Dot(vecs[1]);
   g[2] = vecs[2].Dot(vecs[2]);
   g[3] = 2.0 * vecs[1].Dot(vecs[2]);
   g[4] = 2.0 * vecs[0].Dot(vecs[2]);
   g[5] = 2.0 * vecs[0].Dot(vecs[1]);
   return LRL_Cell(g);
}

// Inject a controlled asymmetry: add epsilon to the y component of base
// vector targetIndex (0, 1 or 2)
inline LRL_Cell applyAsymmetry(const LRL_Cell& cell, const double epsilon, const size_t targetIndex) {
   std::vector<Vector_3> vecs = GetBaseVectors(cell);
   if (targetIndex < vecs.size()) {
      vecs[targetIndex][1] += epsilon;
   }
   return GetCellFromBaseVectors(vecs);
}

class CmdP3AsymControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const CmdP3AsymControls& ctrl) {
      os << "; CmdP3AsymControls" << std::endl;
      os << ";   stride " << ctrl.stride << std::endl;
      os << ";   epsilon " << ctrl.epsilon << std::endl;
      os << ";   target vector " << ctrl.targetIndex << std::endl;
      os << ";   run tests " << ((ctrl.testMode) ? "true" : "false") << std::endl;
      return os;
   }

   // Dec 2026: the command-line words before any keyword are STRIDE, EPSILON
   // and TARGET, in the order the old hand-parsed arguments had
   static std::vector<std::string> PositionalControlNames() {
      return { "STRIDE", "EPSILON", "TARGET" };
   }

   CmdP3AsymControls() {
      setPositionalControls(PositionalControlNames());

      // HELP or ? -- print the help text (HelpCmdP3Asym.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // STRIDE n -- change every n-th input cell (the first, then every n-th)
      InputHandler::registerHandler("STRIDE", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            try {
               const int n = std::stoi(value);
               if (n < 1) throw std::invalid_argument("stride");
               stride = n;
            }
            catch (...) {
               std::cout << "; Warning: STRIDE must be a whole number of 1 or more, not '" << value
                  << "' -- ignored" << std::endl;
            }
         });

      // EPSILON e -- amount added to the y component of the target vector
      InputHandler::registerHandler("EPSILON", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            try {
               epsilon = std::stod(value);
            }
            catch (...) {
               std::cout << "; Warning: EPSILON must be a number, not '" << value
                  << "' -- ignored" << std::endl;
            }
         });

      // TARGET i -- which base vector to change: 0 (a), 1 (b) or 2 (c)
      InputHandler::registerHandler("TARGET", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            try {
               const int n = std::stoi(value);
               if (n < 0 || n > 2) throw std::invalid_argument("target");
               targetIndex = static_cast<size_t>(n);
            }
            catch (...) {
               std::cout << "; Warning: TARGET must be 0, 1 or 2, not '" << value
                  << "' -- ignored" << std::endl;
            }
         });

      // TEST [n ...] -- run the self-tests in CmdP3AsymTests.h (CmdLMP3 convention:
      // TEST alone or 0 = all, numbers accumulate, 999 lists the tests)
      InputHandler::registerHandler("TEST", .35,
         [this](BaseControlVariables&, const std::string& value) {
            testMode = true;
            if (value.empty() || LRL_StringTools::strToupper(value) == "TEST") return;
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

   bool shouldShowControls() const { return showControls; }
   int getStride() const { return stride; }
   double getEpsilon() const { return epsilon; }
   size_t getTargetIndex() const { return targetIndex; }

   bool shouldShowHelp() const { return helpRequested; }
   bool shouldRunTests() const { return testMode; }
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
   int stride = 10;
   double epsilon = 0.05;
   size_t targetIndex = 1;
   bool helpRequested = false;
   bool testMode = false;
   std::vector<int> testNumbers;
};

#endif // CMD_P3_ASYM_CONTROLS_H
