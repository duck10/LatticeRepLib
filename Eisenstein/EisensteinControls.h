#ifndef EISENSTEIN_CONTROLS_H
#define EISENSTEIN_CONTROLS_H

// EisensteinControls.h -- the controls of program Eisenstein. Every
// registerHandler call is here; the values go into an EisensteinSettings,
// which the program reads through getSettings().

#include "BaseControlVariables.h"
#include "EisensteinMatrixSets.h"
#include "EisensteinSettings.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"

#include <cctype>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class EisenControls : public BaseControlVariables {
public:

   friend std::ostream& operator<<(std::ostream& os, const EisenControls& ctrl) {
      const EisensteinSettings& st = ctrl.m_settings;
      os << "; Eisenstein controls" << std::endl;
      os << ";   prefix " << ctrl.getPrefix() << std::endl;
      os << ";   MATRIXSET " << EisensteinMatrices::MatrixSetName(st.matrixSet) << std::endl;
      os << ";   DESCENT " << ((st.descent == DescentChoice::First) ? "FIRST" : "BEST") << std::endl;
      os << ";   TOLERANCE " << st.tolerance << " (relative)" << std::endl;
      os << ";   NIGGLICHECK " << (st.niggliCheck ? "ON" : "OFF") << std::endl;
      os << ";   STANDARD " << ((st.standard == StandardChoice::Niggli) ? "NIGGLI" : "NONE") << std::endl;
      os << ";   NMAX " << st.nmax << std::endl;
      os << ";   BATCH " << st.batchCells << std::endl;
      os << ";   SKEW " << st.skew << std::endl;
      os << ";   REPEAT " << st.timingRepeats << std::endl;
      os << ";   ROUNDS " << st.timingRounds << std::endl;
      os << ";   MAXTRACES " << st.maxTraces << std::endl;
      if (!st.title.empty()) os << ";   TITLE " << st.title << std::endl;
      os << ";   run tests " << ((ctrl.m_testMode) ? "true" : "false");
      if (ctrl.m_testMode) {
         if (ctrl.m_testNumbers.empty()) {
            os << "  tests: all";
         }
         else {
            os << "  tests:";
            for (const int n : ctrl.m_testNumbers) os << " " << n;
         }
      }
      return os;
   }

   EisenControls() {

      // MATRIXSET 12 | 24 | 12+24 | 145 | 3480 -- the matrices the descent may apply
      InputHandler::registerHandler("MATRIXSET", 0.30,
         [this](const BaseControlVariables&, const std::string& value) {
            SetMatrixSet(value);
         });

      // DESCENT BEST | FIRST -- best of all matrices, or the first that helps
      InputHandler::registerHandler("DESCENT", 0.30,
         [this](const BaseControlVariables&, const std::string& value) {
            const std::string v = LRL_StringTools::strToupper(value);
            if (v == "BEST") m_settings.descent = DescentChoice::Best;
            else if (v == "FIRST") m_settings.descent = DescentChoice::First;
            else std::cout << "; Warning: DESCENT must be BEST or FIRST" << std::endl;
         });

      // TOLERANCE t -- a move must lower the trace by more than t * trace
      InputHandler::registerHandler("TOLERANCE", 0.30,
         [this](const BaseControlVariables&, const std::string& value) {
            SetDouble(value, "TOLERANCE", 1.0E-16, 1.0E-3, m_settings.tolerance);
         });

      // NIGGLICHECK ON | OFF -- return an already Niggli-reduced cell at once
      InputHandler::registerHandler("NIGGLICHECK", 0.30,
         [this](const BaseControlVariables&, const std::string& value) {
            m_settings.niggliCheck = IsSwitchOn(value);
         });

      // STANDARD NIGGLI | NONE -- Niggli-reduce the result (standard presentation)
      InputHandler::registerHandler("STANDARD", 0.30,
         [this](const BaseControlVariables&, const std::string& value) {
            const std::string v = LRL_StringTools::strToupper(value);
            if (v == "NIGGLI") m_settings.standard = StandardChoice::Niggli;
            else if (v == "NONE") m_settings.standard = StandardChoice::None;
            else std::cout << "; Warning: STANDARD must be NIGGLI or NONE" << std::endl;
         });

      // NMAX n -- most moves in one reduction
      InputHandler::registerHandler("NMAX", 0.30,
         [this](const BaseControlVariables&, const std::string& value) {
            SetInt(value, "NMAX", 1, 100000, m_settings.nmax);
         });

      // BATCH n -- compare all matrix sets on n random cells
      InputHandler::registerHandler("BATCH", 0.30,
         [this](const BaseControlVariables&, const std::string& value) {
            SetInt(value, "BATCH", 0, 1000000, m_settings.batchCells);
         });

      // SKEW n -- random matrices applied to each random BATCH cell
      InputHandler::registerHandler("SKEW", 0.30,
         [this](const BaseControlVariables&, const std::string& value) {
            SetInt(value, "SKEW", 0, 20, m_settings.skew);
         });

      // REPEAT n -- repetitions when timing one input cell
      InputHandler::registerHandler("REPEAT", 0.30,
         [this](const BaseControlVariables&, const std::string& value) {
            SetInt(value, "REPEAT", 1, 100000, m_settings.timingRepeats);
         });

      // ROUNDS n -- each timing is done n times; the shortest is reported
      InputHandler::registerHandler("ROUNDS", 0.30,
         [this](const BaseControlVariables&, const std::string& value) {
            SetInt(value, "ROUNDS", 1, 100, m_settings.timingRounds);
         });

      // MAXTRACES n -- points in the trace-distribution plot
      InputHandler::registerHandler("MAXTRACES", 0.30,
         [this](const BaseControlVariables&, const std::string& value) {
            SetInt(value, "MAXTRACES", 10, 145, m_settings.maxTraces);
         });

      // TITLE text -- shown on the plot
      InputHandler::registerHandler("TITLE", 0.30,
         [this](const BaseControlVariables&, const std::string& value) {
            m_settings.title = ConvertFromAllCaps(value);
         });

      // HELP or ? -- print the help text (HelpEisenstein.h) and exit
      InputHandler::registerHandler("HELP", 0.30,
         [this](const BaseControlVariables&, const std::string&) {
            m_helpRequested = true;
         });
      InputHandler::registerHandler("?", 0.30,
         [this](const BaseControlVariables&, const std::string&) {
            m_helpRequested = true;
         });

      // TEST -- run the self-tests in EisensteinTests.h (CmdLMP3 convention):
      //   TEST            run all tests
      //   TEST n1 n2 ...  add tests to the list; TEST lines accumulate
      //   TEST 0          run all tests (clears any accumulated list)
      //   TEST 999        list the tests
      InputHandler::registerHandler("TEST", 0.30,
         [this](const BaseControlVariables&, const std::string& value) {
            AddTests(value);
         });
   }

   const EisensteinSettings& getSettings() const { return m_settings; }

   bool shouldShowControls() const { return showControls; }
   std::string getPrefix() const { return m_prefix; }

   bool shouldShowHelp() const { return m_helpRequested; }
   bool shouldRunTests() const { return m_testMode; }
   const std::vector<int>& getTestNumbers() const { return m_testNumbers; }

   bool shouldRunTest(const int n) const {
      if (!m_testMode) return false;
      if (m_testNumbers.empty()) return true;
      for (const int t : m_testNumbers) {
         if (t == n) return true;
      }
      return false;
   }

private:

   void SetMatrixSet(const std::string& value) {
      const std::string v = LRL_StringTools::strToupper(value);
      if (v == "12" || v == "SHEARS") m_settings.matrixSet = MatrixSetChoice::Shears12;
      else if (v == "24" || v == "EDGES") m_settings.matrixSet = MatrixSetChoice::Edges24;
      else if (v == "12+24" || v == "1224" || v == "TWOPHASE") m_settings.matrixSet = MatrixSetChoice::Shears12Then24;
      else if (v == "145" || v == "CLASSES") m_settings.matrixSet = MatrixSetChoice::Classes145;
      else if (v == "3480" || v == "FULL") m_settings.matrixSet = MatrixSetChoice::Full3480;
      else std::cout << "; Warning: MATRIXSET must be 12, 24, 12+24, 145 or 3480, keeping "
         << EisensteinMatrices::MatrixSetName(m_settings.matrixSet) << std::endl;
   }

   void AddTests(const std::string& value) {
      m_testMode = true;
      if (value.empty() || LRL_StringTools::strToupper(value) == "TEST") return;
      std::istringstream iss(value);
      std::string token;
      while (iss >> token) {
         try {
            const int n = std::stoi(token);
            if (n < 0) std::cout << "; Warning: Negative test number " << n << " ignored" << std::endl;
            else if (n == 0) m_testNumbers.clear();
            else m_testNumbers.push_back(n);
         }
         catch (...) {
            std::cout << "; Warning: Invalid test number: " << token << " -- ignored" << std::endl;
         }
      }
   }

   static void SetInt(const std::string& value, const std::string& name,
      const int lo, const int hi, int& target) {
      try {
         const int n = std::stoi(value);
         if (n < lo || n > hi) {
            std::cout << "; Warning: " << name << " must be " << lo << " to " << hi
               << ", keeping " << target << std::endl;
         }
         else {
            target = n;
         }
      }
      catch (...) {
         std::cout << "; Warning: invalid " << name << " value " << value
            << ", keeping " << target << std::endl;
      }
   }

   static void SetDouble(const std::string& value, const std::string& name,
      const double lo, const double hi, double& target) {
      try {
         const double d = std::stod(value);
         if (d < lo || d > hi) {
            std::cout << "; Warning: " << name << " must be " << lo << " to " << hi
               << ", keeping " << target << std::endl;
         }
         else {
            target = d;
         }
      }
      catch (...) {
         std::cout << "; Warning: invalid " << name << " value " << value
            << ", keeping " << target << std::endl;
      }
   }

   static std::string ConvertFromAllCaps(const std::string& input) {
      std::string result;
      result.reserve(input.length());
      bool capitalize = true;
      for (const char c : input) {
         const unsigned char uc = static_cast<unsigned char>(c);
         if (std::isspace(uc)) {
            result += c;
            capitalize = true;
         }
         else if (capitalize) {
            result += static_cast<char>(std::toupper(uc));
            capitalize = false;
         }
         else {
            result += static_cast<char>(std::tolower(uc));
         }
      }
      return result;
   }

   const std::string m_prefix = "PRR";  // prefix for Eisenstein plot files
   EisensteinSettings m_settings;
   bool m_helpRequested = false;
   bool m_testMode = false;
   std::vector<int> m_testNumbers;
};

#endif // EISENSTEIN_CONTROLS_H
