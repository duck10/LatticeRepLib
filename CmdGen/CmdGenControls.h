#ifndef CMDGEN_CONTROLS_H
#define CMDGEN_CONTROLS_H

// CmdGenControls.h -- the controls of CmdGen.

#include "BaseControlVariables.h"
#include "CmdGenUtils.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"

#include <iostream>
#include <ostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

class CmdGenControls : public BaseControlVariables {
public:

   friend std::ostream& operator<< (std::ostream& os, const CmdGenControls& cgc) {
      os << "; CmdGenControls" << std::endl;
      os << ";   count (cells of each type) " << cgc.generateCount << std::endl;
      os << ";   types";
      if (cgc.selectedTypes.empty()) os << " (none: all)";
      for (const auto& t : cgc.selectedTypes) os << " " << t;
      os << std::endl;
      os << ";   show controls " << ((cgc.showControls) ? "true" : "false") << std::endl;
      os << ";   run tests " << ((cgc.testMode) ? "true" : "false") << std::endl;
      return os;
   }

   CmdGenControls() {
      // Dec 2026: the command-line words before any keyword are COUNT and then
      // TYPE, so "CmdGen 1 44 C1 T2" (the form the web page sends) is the
      // same as the lines "COUNT 1" and "TYPE 44 C1 T2".
      setPositionalControls({ "COUNT", "TYPE" });

      // HELP or ? -- print the help text (HelpCmdGen.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // COUNT n -- cells of each type to generate
      InputHandler::registerHandler("COUNT", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            try {
               generateCount = CmdGenUtils::validatePointCount(std::stoi(value));
            }
            catch (...) {
               std::cout << "; Warning: COUNT must be a number, not '" << value
                  << "' -- ignored" << std::endl;
            }
         });

      // TYPE name name ... -- the lattice types to generate (see HELP). The
      // names are case sensitive (mP, M4, m, C and c differ), so the value is
      // taken as typed (keepCase).
      InputHandler::registerHandler("TYPE", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            std::istringstream iss(value);
            std::string token;
            while (iss >> token) {
               // FIXED (2026-11-28): was insert(value), which stored the whole
               // line ("33 A1 C1 ...") as a single type name
               selectedTypes.insert(CmdGenUtils::validateTypes(token));
            }
         }, true);

      // TEST [n ...] -- run the self-tests in CmdGenTests.h (CmdLMP3 convention:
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

   int getCount() const { return generateCount; }

   std::vector<std::string> getTypesAsVector() const {
      return std::vector<std::string>(selectedTypes.begin(), selectedTypes.end());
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
   int generateCount = 5;
   std::set<std::string> selectedTypes;
   bool helpRequested = false;
   bool testMode = false;
   std::vector<int> testNumbers;
};
#endif // CMDGEN_CONTROLS_H
