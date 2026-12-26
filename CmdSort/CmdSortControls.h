#ifndef CMD_SORT_CONTROLS_H
#define CMD_SORT_CONTROLS_H

// CmdSortControls.h -- the controls of CmdSort and its two sorts.

#include "BaseControlVariables.h"
#include "C3.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"
#include "MatS6.h"
#include "S6.h"

#include <cfloat>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

// the reflection of var (of the 24 reflections of S6) that is nearest to ref
inline S6 FindNearestReflection(const S6& ref, const S6& var) {
   static const std::vector<MatS6> refl_one = MatS6::GetReflections();
   double distMin = DBL_MAX;
   S6 s6min;
   for (size_t i = 0; i < refl_one.size(); ++i) {
      const S6 reflected = refl_one[i] * var;
      const double d = (ref - reflected).norm();
      if (d < distMin) {
         distMin = d;
         s6min = reflected;
      }
   }
   return s6min;
}

// SORT SEQ: the first cell is unchanged; each later cell is replaced by its
// reflection nearest to the (already replaced) cell before it
inline std::vector<S6> FindNearestReflection(const std::vector<S6>& var) {
   if (var.empty()) return std::vector<S6>();
   std::vector<S6> out(1, var[0]);
   for (size_t i = 1; i < var.size(); ++i) {
      out.push_back(FindNearestReflection(out[i - 1], var[i]));
   }
   return out;
}

class CmdSortControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const CmdSortControls& ctrl) {
      os << "; CmdSortControls" << std::endl;
      os << ";   sort " << (ctrl.sortType.empty() ? "(none)" : ctrl.sortType) << std::endl;
      os << ";   show controls " << ((ctrl.showControls) ? "true" : "false") << std::endl;
      os << ";   webRun " << ((ctrl.webRun) ? "true" : "false") << std::endl;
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

   CmdSortControls() {
      // HELP or ? -- print the help text (HelpCmdSort.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // SORT SEQ | C3 | RI -- which sort to apply (replaces the old
      // command-line argument; "CmdSort SORT=SEQ" still works from the
      // command line, as does "CmdSort sort seq").
      InputHandler::registerHandler("SORT", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const std::string v = LRL_StringTools::strToupper(value);
            if (v == "SEQ" || v == "C3" || v == "RI") {
               sortType = v;
            }
            else {
               std::cout << "; Warning: SORT must be SEQ, C3 or RI, not '" << value
                  << "' -- ignored" << std::endl;
            }
         });

      // "CmdSort seq" is the same as "CmdSort SORT seq"
      setPositionalControls({ "SORT" });

      // TEST -- run the self-tests in CmdSortTests.h before processing any input.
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

   bool shouldShowControls() const { return showControls; }
   bool shouldShowHelp() const { return helpRequested; }
   bool shouldRunTests() const { return testMode; }

   // "SEQ", "C3", "RI", or empty if no SORT was given
   const std::string& getSortType() const { return sortType; }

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
   std::string sortType;
   std::vector<int> testNumbers;
};

#endif // CMD_SORT_CONTROLS_H
