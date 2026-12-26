#ifndef CMD_PERTURB_CONTROLS_H
#define CMD_PERTURB_CONTROLS_H

#include "BaseControlVariables.h"
#include "G6.h"
#include "InputHandler.h"
#include "LatticeCell.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "LRL_MinMaxTools.h"
#include "LRL_StringTools.h"
#include "rhrand.h"
#include "S6.h"
#include "VecN.h"

#include <cstddef>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class CmdPerturbControls : public BaseControlVariables {
public:
   static constexpr int DEFAULT_COUNT = 20;
   static constexpr double DEFAULT_DELTA = 1.0;

   friend std::ostream& operator<< (std::ostream& os, const CmdPerturbControls& ctrl) {
      os << "; CmdPerturbControls" << std::endl;
      os << ";   number of perturbations " << ctrl.perturbCount << std::endl;
      os << ";   perturbation value per thousand " << ctrl.perturbDelta << std::endl;
      os << ";   random seed " << ctrl.getRandomSeed() << std::endl;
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

   // Dec 2026: the command-line words before any keyword are COUNT and then
   // DELTA, so "CmdPerturb 20 10" (the form the web page sends) is the same
   // as the lines "COUNT 20" and "DELTA 10"
   static std::vector<std::string> PositionalControlNames() {
      return { "COUNT", "DELTA" };
   }

   CmdPerturbControls() {
      setPositionalControls(PositionalControlNames());

      // HELP or ? -- print the help text (HelpCmdPerturb.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      InputHandler::registerHandler("COUNT", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            try {
               setPerturbCount(std::stoi(value));
            }
            catch (...) {
               std::cout << "; Warning: Invalid COUNT value: " << value << " -- ignored" << std::endl;
            }
         });

      InputHandler::registerHandler("DELTA", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            try {
               setPerturbDelta(std::stod(value));
            }
            catch (...) {
               std::cout << "; Warning: Invalid DELTA value: " << value << " -- ignored" << std::endl;
            }
         });

      // TEST -- run the self-tests in CmdPerturb.cpp before processing any input.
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
   int getPerturbCount() const { return perturbCount; }
   double getPerturbDelta() const { return perturbDelta; }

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
   void setPerturbCount(const int count) {
      if (count <= 0) {
         std::cout << "; Warning: Perturbation count must be positive, using "
            << DEFAULT_COUNT << std::endl;
         perturbCount = DEFAULT_COUNT;
      }
      else {
         perturbCount = count;
      }
   }

   void setPerturbDelta(const double delta) {
      if (delta <= 0.0) {
         std::cout << "; Warning: Perturbation delta must be positive, using "
            << DEFAULT_DELTA << std::endl;
         perturbDelta = DEFAULT_DELTA;
      }
      else {
         perturbDelta = delta;
      }
   }

   int perturbCount = DEFAULT_COUNT;
   double perturbDelta = DEFAULT_DELTA;
   bool helpRequested = false;
   bool testMode = false;
   std::vector<int> testNumbers;
};

// ---------------------------------------------------------------------------
// The program's computations (used by CmdPerturb.cpp and CmdPerturbTests.h)
// ---------------------------------------------------------------------------

// a random unit vector orthogonal to t, drawn from the generator that
// the SEED control seeds
inline S6 RandomUnitOrthogonalComponent(const S6& t) {
   // assumes t is not null and the random vector is not parallel to t
   const S6 base = t / t.norm();
   S6 temp;
   for (size_t i = 0; i < 6; ++i) temp[i] = SharedRHrand().urand() - 0.5;
   temp /= temp.norm();
   const double d = dot(VecN(base.GetVector()), VecN(temp.GetVector()));
   S6 ortho = temp - d * base;
   ortho.SetValid(true);
   return ortho / ortho.norm();
}

inline bool IsAcceptablePerturbedCell(const S6& s6) {
   const LRL_Cell_Degrees cell(s6);
   if (!cell.IsValid()) return false;
   const double alpha = cell[3];
   const double beta = cell[4];
   const double gamma = cell[5];
   return (alpha + beta + gamma - 2.0 * maxNC(alpha, beta, gamma)) >= -0.00001;
}

// Tries up to maxAttempts random orthogonal perturbations of length
// (delta/1000)*|base|, each starting from base. On success sets perturbed
// (rescaled to |base|) and returns true; on failure sets perturbed = base
// and returns false.
inline bool PerturbOneVector(const S6& base, const double delta, S6& perturbed) {
   const int maxAttempts = 100;
   const double scale = base.norm();
   for (int attempt = 0; attempt < maxAttempts; ++attempt) {
      const S6 perturbation = delta * scale * RandomUnitOrthogonalComponent(base) / 1000.0;
      S6 trial = base + perturbation;
      if (IsAcceptablePerturbedCell(trial)) {
         trial *= scale / trial.norm();
         perturbed = trial;
         return true;
      }
   }
   perturbed = base;
   return false;
}

// the keyword at the start of the input line: S6, G6, a lattice letter, RANDOM
inline std::string InputKind(const LatticeCell& input) {
   std::istringstream iss(input.GetInput());
   std::string first;
   iss >> first;
   first = LRL_StringTools::strToupper(first);
   if (first == "S6" || first == "S") return "S6";
   if (first == "G6" || first == "G") return "G6";
   if (first == "RANDOM") return "RANDOM";
   return "CELL";
}

// one output line, in the same form as the input
inline std::string FormatPerturbedLine(const std::string& kind, const std::string& lattice,
   const S6& perturbed, const std::string& label) {
   std::ostringstream os;
   if (kind == "S6") {
      os << "S6 " << perturbed;
   }
   else if (kind == "G6") {
      os << "G6 " << G6(perturbed);
   }
   else {
      os << lattice << " " << LRL_Cell_Degrees(perturbed);
   }
   os << "  perturbed  " << label;
   return os.str();
}

inline std::string FormatUnperturbableLine(const S6& base, const std::string& label) {
   std::ostringstream os;
   os << "; S6 " << base << "  no valid perturbation found at this delta  " << label;
   return os.str();
}

inline void HandleOneInputCell(const LatticeCell& input, const int count, const double delta) {
   const std::string lattice = input.getLatticeType();
   const std::string strcel = input.GetInput();
   const std::string kind = InputKind(input);

   std::cout << std::endl;
   if (kind == "RANDOM") {
      std::cout << ";" << strcel << "    original input cell" << std::endl;
   }
   else {
      std::cout << strcel << " ;    original input cell" << std::endl;
   }

   const size_t pos = strcel.find("IT#");
   const std::string label = (pos != std::string::npos) ? strcel.substr(pos) : "";
   const S6 base(input.getCell());
   for (int k = 0; k < count; ++k) {
      S6 perturbed;
      if (PerturbOneVector(base, delta, perturbed)) {
         std::cout << FormatPerturbedLine(kind, lattice, perturbed, label) << std::endl;
      }
      else {
         std::cout << FormatUnperturbableLine(base, label) << std::endl;
      }
   }
}

#endif // CMD_PERTURB_CONTROLS_H
