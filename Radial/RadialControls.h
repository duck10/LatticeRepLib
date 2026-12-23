#ifndef RADIAL_CONTROLS_H
#define RADIAL_CONTROLS_H

#include "BaseControlVariables.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"

#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class RadialControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const RadialControls& ctrl) {
      os << "; RadialControls" << std::endl;
      os << ";   x axis " << ctrl.xAxis << std::endl;
      os << ";   y axis " << ctrl.yAxis << std::endl;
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

   // The optional command-line argument sets the starting values, as before:
   // any argument selects the G6 x axis; one containing C selects the CS6Dist
   // y axis. XAXIS and YAXIS in the input override them.
   RadialControls(const int argc, char* argv[]) {
      if (argc == 2) {
         xAxis = "G6";
         const std::string arg = LRL_StringTools::strToupper(std::string(argv[1]));
         if (arg.find('C') != std::string::npos) yAxis = "CS6DIST";
      }

      // HELP or ? -- print the help text (HelpRadial.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // XAXIS POLAR | G6
      InputHandler::registerHandler("XAXIS", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const std::string v = LRL_StringTools::strToupper(value);
            if (v == "POLAR" || v == "G6") {
               xAxis = v;
            }
            else {
               std::cout << "; Warning: XAXIS must be POLAR or G6 -- ignoring \"" << value << "\"" << std::endl;
            }
         });

      // YAXIS NCDIST | CS6DIST
      InputHandler::registerHandler("YAXIS", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const std::string v = LRL_StringTools::strToupper(value);
            if (v == "NCDIST" || v == "CS6DIST") {
               yAxis = v;
            }
            else {
               std::cout << "; Warning: YAXIS must be NCDIST or CS6DIST -- ignoring \"" << value << "\"" << std::endl;
            }
         });

      // TEST -- run the self-tests in main_Radial.cpp before processing any input.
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
   const std::string& getXAxis() const { return xAxis; }
   const std::string& getYAxis() const { return yAxis; }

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
   std::string xAxis = "POLAR";
   std::string yAxis = "NCDIST";
   std::vector<int> testNumbers;
};

#endif // RADIAL_CONTROLS_H
