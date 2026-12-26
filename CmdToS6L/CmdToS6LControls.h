#ifndef INPUTHANDLER_CMD_TO_S6L_FEATURES_H
#define INPUTHANDLER_CMD_TO_S6L_FEATURES_H

// CmdToS6LControls.h -- the controls of CmdToS6L.

#include "BaseControlVariables.h"
#include "BlockUtils.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"

#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class CmdToS6LControlVariables : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const CmdToS6LControlVariables& ctrl) {
      os << "; CmdToS6LControlVariables" << std::endl;
      os << ";   format     " << ctrl.format << std::endl;
      os << ";   from the web " << ((ctrl.getHasWebInput()) ? "true" : "false") << std::endl;
      os << ";   run tests " << ((ctrl.testMode) ? "true" : "false") << std::endl;
      return os;
   }

   // Dec 2026: "CmdToS6L S6L" or "CmdToS6L RI" (the forms the web page sends)
   // is TYPE S6L or TYPE RI. (The web page's choice used to be ignored: the
   // argument was only read when --web arguments were also present.)
   static std::vector<std::string> PositionalControlNames() {
      return { "TYPE" };
   }

   CmdToS6LControlVariables() {
      setPositionalControls(PositionalControlNames());

      // HELP or ? -- print the help text (HelpCmdToS6L.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // TYPE (or FORMAT) S6L | RI | RS -- which output: S for linearized S6,
      // R for root invariants, both letters for both
      InputHandler::registerHandler("TYPE", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            setFormat(value);
         });
      InputHandler::registerHandler("FORMAT", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            setFormat(value);
         });

      // ROOT -- root invariants only; LINEAR -- linearized S6 only
      InputHandler::registerHandler("ROOT", 0.35,
         [this](BaseControlVariables&, const std::string&) {
            format = "R";
         });
      InputHandler::registerHandler("LINEAR", 0.35,
         [this](BaseControlVariables&, const std::string&) {
            format = "S";
         });

      // TEST [n ...] -- run the self-tests in CmdToS6LTests.h (CmdLMP3 convention:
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

   bool hasRoot() const { return format.find('R') != std::string::npos; }
   bool hasLinear() const { return format.find('S') != std::string::npos; }
   std::string getFormat() const { return format; }

   // S anywhere selects linearized S6, R anywhere root invariants; empty, or
   // neither letter, gives both
   void setFormat(const std::string& value) {
      format = LRL_StringTools::strToupper(value);
      if (format.empty()) {
         format = "RS";
      }
      else if (format.find('R') == std::string::npos && format.find('S') == std::string::npos) {
         std::cout << "; Warning: TYPE must contain S (linearized S6) and/or R (root invariants), not '"
            << value << "'; using both" << std::endl;
         format = "RS";
      }
   }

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
   std::string format = "RS";  // Default to both Root and Linear
   bool helpRequested = false;
   bool testMode = false;
   std::vector<int> testNumbers;
};

#endif // INPUTHANDLER_CMD_TO_S6L_FEATURES_H
