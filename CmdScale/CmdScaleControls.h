#ifndef INPUTHANDLER_CMD_SCALE_FEATURES_H
#define INPUTHANDLER_CMD_SCALE_FEATURES_H

// CmdScaleControls.h -- the controls of CmdScale.

#include "BaseControlVariables.h"
#include "CmdScaleUtils.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"

#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class CmdScaleControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const CmdScaleControls& ctrl) {
      os << "; CmdScaleControls" << std::endl;
      os << ";   type       " << ctrl.scaleType << std::endl;
      os << ";   from the web " << ((ctrl.hasWebInput) ? "true" : "false") << std::endl;
      os << ";   run tests " << ((ctrl.testMode) ? "true" : "false") << std::endl;
      return os;
   }

   // Dec 2026: "CmdScale S6" (the form the web page sends) is TYPE S6
   static std::vector<std::string> PositionalControlNames() {
      return { "TYPE" };
   }

   CmdScaleControls() {
      setPositionalControls(PositionalControlNames());

      // HELP or ? -- print the help text (HelpCmdScale.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // TYPE S6 | V | VOLUME -- how to scale
      InputHandler::registerHandler("TYPE", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            scaleType = CmdScaleUtils::verifyScaleType(value);
         });

      // TEST [n ...] -- run the self-tests in CmdScaleTests.h (CmdLMP3 convention:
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
   bool getHasWebInput() const { return hasWebInput; }
   void setWebRun(bool webInput) { hasWebInput = webInput; }
   std::string getScaleType() const { return scaleType; }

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
   // S6 when no TYPE is given (as the command-line form always defaulted)
   std::string scaleType = "S6";
   bool hasWebInput = false;
   bool helpRequested = false;
   bool testMode = false;
   std::vector<int> testNumbers;
};

#endif // INPUTHANDLER_CMD_SCALE_FEATURES_H
