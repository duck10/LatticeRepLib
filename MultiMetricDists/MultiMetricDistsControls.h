#ifndef CMD_MULTI_METRIC_DISTS_CONTROLS_H
#define CMD_MULTI_METRIC_DISTS_CONTROLS_H

// MultiMetricDistsControls.h -- the controls of MultiMetricDists.

#include "BaseControlVariables.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"

#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

// MAXIMA's value: on for a word starting with Y (as the old command-line
// argument), TRUE, 1 or ON, or no value; off for anything else
inline bool IsMaximaOn(const std::string& value) {
   std::istringstream iss(value);
   std::string word;
   iss >> word;
   word = LRL_StringTools::strToupper(word);
   return word.empty() || word[0] == 'Y' || word == "TRUE" || word == "1" || word == "ON";
}

class MultiMetricDistsControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const MultiMetricDistsControls& ctrl) {
      os << "; MultiMetricDistsControls" << std::endl;
      os << ";   Maxima output " << ((ctrl.useMaxima) ? "true" : "false") << std::endl;
      os << ";   webRun " << ((ctrl.getHasWebInput()) ? "true" : "false") << std::endl;
      os << ";   echo " << ((ctrl.getEcho()) ? "true" : "false") << std::endl;
      os << ";   run tests " << ((ctrl.testMode) ? "true" : "false") << std::endl;
      return os;
   }

   // Dec 2026: "MultiMetricDists Y" (the old command-line form) is MAXIMA Y
   static std::vector<std::string> PositionalControlNames() {
      return { "MAXIMA" };
   }

   MultiMetricDistsControls() {
      setPositionalControls(PositionalControlNames());

      // HELP or ? -- print the help text (HelpMultiMetricDists.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // MAXIMA [Y | N] -- write the cells in Maxima form
      InputHandler::registerHandler("MAXIMA", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            useMaxima = IsMaximaOn(value);
         });

      // TEST [n ...] -- run the self-tests in MultiMetricDistsTests.h (CmdLMP3
      // convention: TEST alone or 0 = all, numbers accumulate, 999 lists the tests)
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

   bool getUseMaxima() const { return useMaxima; }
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
   bool useMaxima = false;
   bool helpRequested = false;
   bool testMode = false;
   std::vector<int> testNumbers;
};

#endif // CMD_MULTI_METRIC_DISTS_CONTROLS_H
