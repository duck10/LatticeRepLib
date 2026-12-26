#ifndef RANDPL_CONTROLS_H
#define RANDPL_CONTROLS_H

// RandPLControls.h -- the controls of RandPL. RandPL reads no input cells,
// so these come from the command line only.

#include "BaseControlVariables.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"

#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class RandPLControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const RandPLControls& ctrl) {
      os << "; RandPLControls" << std::endl;
      os << ";   count " << ctrl.count << std::endl;
      os << ";   run tests " << ((ctrl.testMode) ? "true" : "false") << std::endl;
      return os;
   }

   // Dec 2026: "RandPL 20" is COUNT 20
   static std::vector<std::string> PositionalControlNames() {
      return { "COUNT" };
   }

   RandPLControls() {
      setPositionalControls(PositionalControlNames());

      // HELP or ? -- print the help text (HelpRandPL.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // COUNT n -- random polar points to try (default 50); only those that
      // give a valid cell are written
      InputHandler::registerHandler("COUNT", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            try {
               const int n = std::stoi(value);
               if (n < 1) throw std::invalid_argument("count");
               count = n;
            }
            catch (...) {
               std::cout << "; Warning: COUNT must be a whole number of 1 or more, not '" << value
                  << "'; using " << count << std::endl;
            }
         });

      // TEST [n ...] -- run the self-tests in RandPLTests.h (CmdLMP3 convention:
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

   int getCount() const { return count; }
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
   int count = 50;
   bool helpRequested = false;
   bool testMode = false;
   std::vector<int> testNumbers;
};

#endif // RANDPL_CONTROLS_H
