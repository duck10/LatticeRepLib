#ifndef CMD_PATH_CONTROLS_H
#define CMD_PATH_CONTROLS_H

// CmdPathControls.h -- the controls of CmdPath, and the path it computes.

#include "BaseControlVariables.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"
#include "S6.h"

#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

// npts points from s1 towards s2 in steps of delta (s1 first)
inline std::vector<S6> CreatePathBetweenTwoPoints(const int npts, const S6& delta, const S6& s1, const S6& s2) {
   (void)s2;
   std::vector<S6> out(1, s1);
   for (int i = 0; i < npts - 1; ++i) {
      const S6 diff = double(i + 1) * delta;
      const S6 temp = s1 + diff;
      out.push_back(temp);
   }
   return out;
}

class CmdPathControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const CmdPathControls& ctrl) {
      os << "; CmdPathControls" << std::endl;
      os << ";   path length " << ctrl.pathLength << std::endl;
      os << ";   show controls " << ((ctrl.showControls) ? "true" : "false") << std::endl;
      os << ";   run tests " << ((ctrl.testMode) ? "true" : "false") << std::endl;
      return os;
   }

   CmdPathControls() {
      // Dec 2026: "CmdPath 20" (the form the web page sends) is LENGTH 20
      setPositionalControls({ "LENGTH" });

      // HELP or ? -- print the help text (HelpCmdPath.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // LENGTH n (also POINTS n or COUNT n) -- points in each path segment
      InputHandler::registerHandler("LENGTH", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            setPathLength(value);
         });
      InputHandler::registerHandler("POINTS", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            setPathLength(value);
         });
      InputHandler::registerHandler("COUNT", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            setPathLength(value);
         });

      // TEST [n ...] -- run the self-tests in CmdPathTests.h (CmdLMP3 convention:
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

   int getPathLength() const { return pathLength; }
   bool shouldShowControls() const { return showControls; }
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
   // a positive whole number; anything else (0, negative, not a number) gives
   // the default, as the old command-line form did
   void setPathLength(const std::string& value) {
      int length = 0;
      try {
         length = std::stoi(value);
      }
      catch (...) {
         length = 0;
      }
      if (length <= 0) {
         std::cout << "; Warning: path length must be a positive number, not '" << value
            << "'; using " << DEFAULT_PATH_LENGTH << std::endl;
         pathLength = DEFAULT_PATH_LENGTH;
      }
      else {
         pathLength = length;
      }
   }

   static constexpr int DEFAULT_PATH_LENGTH = 20;
   int pathLength = DEFAULT_PATH_LENGTH;
   bool helpRequested = false;
   bool testMode = false;
   std::vector<int> testNumbers;
};

#endif // CMD_PATH_CONTROLS_H
