#ifndef CMD_S6REFL_CONTROLS_H
#define CMD_S6REFL_CONTROLS_H

#include "BaseControlVariables.h"
#include "Filter_Duplicates.h"
#include "InputHandler.h"
#include "LatticeCell.h"
#include "LRL_StringTools.h"
#include "MatS6.h"
#include "S6.h"

#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class CmdS6ReflControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const CmdS6ReflControls& ctrl) {
      os << "; CmdS6ReflControls" << std::endl;
      os << ";   delta " << ctrl.delta << std::endl;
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

   // The optional command-line argument sets the starting DELTA, as before
   // (a value of zero or one that does not parse is ignored). DELTA in the
   // input overrides it.
   CmdS6ReflControls(const int argc, char* argv[]) {
      if (argc > 1) {
         const double deltatest = std::atof(argv[1]);
         if (deltatest > 0.0) delta = deltatest;
      }

      // HELP or ? -- print the help text (HelpCmdS6Refl.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // DELTA d -- two reflected vectors closer than d are the same
      InputHandler::registerHandler("DELTA", .35,
         [this](BaseControlVariables&, const std::string& value) {
            setDelta(value);
         });

      // TEST -- run the self-tests in CmdS6Refl.cpp before processing any input.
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
   double getDelta() const { return delta; }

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
   void setDelta(const std::string& value) {
      try {
         const double d = std::stod(value);
         if (d > 0.0) {
            delta = d;
            return;
         }
      }
      catch (...) {
      }
      std::cout << "; Warning: DELTA must be a positive number -- ignoring \"" << value
         << "\", delta stays " << delta << std::endl;
   }

   static constexpr double DEFAULT_DELTA = 1.0E-6;
   bool helpRequested = false;
   bool testMode = false;
   double delta = DEFAULT_DELTA;
   std::vector<int> testNumbers;
};

// ---------------------------------------------------------------------------
// The program's computations (used by CmdS6Refl.cpp and CmdS6ReflTests.h)
// ---------------------------------------------------------------------------

// The distinct vectors among the 24 S6 reflections of s; vectors closer
// than delta are kept once, in the order the reflections produce them.
inline std::vector<S6> DistinctReflections(const S6& s, const double delta) {
   static const std::vector<MatS6> reflections = MatS6::GetReflections();
   std::vector<S6> reflected;
   reflected.reserve(reflections.size());
   for (size_t i = 0; i < reflections.size(); ++i) {
      reflected.emplace_back(reflections[i] * s);
   }
   return EliminateDuplicates<S6>(reflected, delta);
}

// S6 of the primitive cell, so that centered input describes the lattice
inline S6 PrimitiveS6(const LatticeCell& cell) {
   return S6(cell.toPrimitive());
}

#endif // CMD_S6REFL_CONTROLS_H
