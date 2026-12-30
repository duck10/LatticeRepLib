#ifndef CMD_INVERSE_CONTROLS_H
#define CMD_INVERSE_CONTROLS_H

#include "BaseControlVariables.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"

#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class CmdInverseControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const CmdInverseControls& ctrl) {
      os << "; CmdInverseControls" << std::endl;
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

   CmdInverseControls() {
      // HELP or ? -- print the help text (HelpCmdInverse.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // TEST -- run the self-tests in CmdInverseTests.h before processing any input.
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
   std::vector<int> testNumbers;
};

#endif // CMD_INVERSE_CONTROLS_H
