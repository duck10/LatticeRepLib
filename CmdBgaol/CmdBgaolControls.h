#ifndef CMDBGAOL_CONTROLS_H
#define CMDBGAOL_CONTROLS_H

#include "BaseControlVariables.h"
#include "Bgaol.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class BgaolControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const BgaolControls& ctrl) {
      os << "; CmdBgaol   Controls" << std::endl;
      os << ";   from the web " << ((ctrl.hasWebInput) ? "true" : "false") << std::endl;
      os << "; showDetails " << ((ctrl.showDetails) ? "true" : "false") << std::endl;
      os << "; compact output " << ((ctrl.compactOutput) ? "true" : "false") << std::endl;
      os << "; test mode " << ((ctrl.testMode) ? "true" : "false") << std::endl;
      os << "; blocksize = " << ctrl.blocksize << std::endl;
      os << "; blockstart = " << ctrl.blockstart << std::endl;
      os << "; sigmas = ";
      if (ctrl.sigmas.empty()) {
         os << "(none)";
      }
      else {
         for (size_t i = 0; i < ctrl.sigmas.size(); ++i) {
            os << ctrl.sigmas[i] << " ";
         }
      }
      os << std::endl;
      os << ctrl.describeSearchConstants();

      return os;
   }

   BgaolControls() {
      // HELP or ? -- print the help text (HelpBgaol.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         }
      );

      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         }
      );

      // TEST -- run the built-in tests (TestBgaol.h) and exit. As in CmdSella
      // and CmdLMP3:
      //   TEST            -- run all tests (testNumbers left empty)
      //   TEST 1          -- run only test 1
      //   TEST 1 3 5      -- run tests 1, 3 and 5
      //   TEST 999        -- list the tests, run nothing
      //   TEST FALSE      -- turn test mode off
      InputHandler::registerHandler("TEST", .35,
         [this](BaseControlVariables&, const std::string& value) {
            testMode = true;
            testNumbers.clear();
            const std::string upper = LRL_StringTools::strToupper(value);
            if (value.empty() || upper == "TRUE") {
               return; // run all: testNumbers stays empty
            }
            if (upper == "FALSE") {
               testMode = false;
               return;
            }
            std::istringstream istr(value);
            int n = 0;
            while (istr >> n) testNumbers.push_back(n);
         }
      );

      // SHOW is not registered here: BaseControlVariables registers it, and a
      // second registration under the same name would compete with it.

      InputHandler::registerHandler("DETAILS", .35,
         [this](BaseControlVariables&, const std::string& value) {
            showDetails = (value == "1" || LRL_StringTools::strToupper(value) == "TRUE" || value.empty());
         }
      );

      InputHandler::registerHandler("COMPACT", .35,
         [this](BaseControlVariables&, const std::string& value) {
            compactOutput = (value == "1" || LRL_StringTools::strToupper(value) == "TRUE" || value.empty());
         }
      );

      InputHandler::registerHandler("SIGMAS", .5,
         [this](BaseControlVariables&, const std::string& value) {
            setSigmas(value);
         }
      );

      // The candidate search constants (Bgaol::SearchConstants), for
      // experiments. The defaults are the Fortran values, chosen with
      // small-molecule cells. A bad value is reported and ignored.
      //   DMINCAP x        largest duplicate distance DMIN, A^2 (0.05)
      //   DMINFRACTION x   DMIN as a fraction of the G6 error size (0.1)
      //   NVMAX n          candidate list size (20000)
      //   RADIUSGROWTH x   duplicate radius growth per generation (1.85)
      //   ERRORSHRINK x    seed error divisor per generation (1.414)
      //   GENERATIONS n    generations walked from (10)
      //   SEEDLIMIT x      seed g1+g2+g3 limit, multiple of the reduced cell's (10)
      //   KEEPGENERATION   a re-reduced image keeps its generation (Fortran: off,
      //                    it restarts the walk at generation 1)
      InputHandler::registerHandler("DMINCAP", .35,
         [this](BaseControlVariables&, const std::string& value) {
            if (setPositive("DMINCAP", value, 0.0, search.dminCap)) {
               SnapToDefault(search.dminCap, Bgaol::SearchConstants().dminCap);
            }
         }
      );

      InputHandler::registerHandler("DMINFRACTION", .35,
         [this](BaseControlVariables&, const std::string& value) {
            if (setPositive("DMINFRACTION", value, 0.0, search.dminFraction)) {
               SnapToDefault(search.dminFraction, Bgaol::SearchConstants().dminFraction);
            }
         }
      );

      InputHandler::registerHandler("NVMAX", .35,
         [this](BaseControlVariables&, const std::string& value) {
            double d = 0.0;
            if (setPositive("NVMAX", value, 100.0, d)) search.nvmax = static_cast<int>(d);
         }
      );

      InputHandler::registerHandler("RADIUSGROWTH", .35,
         [this](BaseControlVariables&, const std::string& value) {
            if (setPositive("RADIUSGROWTH", value, 0.0, search.radiusGrowth)) {
               SnapToDefault(search.radiusGrowth, Bgaol::SearchConstants().radiusGrowth);
            }
         }
      );

      InputHandler::registerHandler("ERRORSHRINK", .35,
         [this](BaseControlVariables&, const std::string& value) {
            if (setPositive("ERRORSHRINK", value, 0.0, search.errorShrink)) {
               SnapToDefault(search.errorShrink, Bgaol::SearchConstants().errorShrink);
            }
         }
      );

      InputHandler::registerHandler("GENERATIONS", .35,
         [this](BaseControlVariables&, const std::string& value) {
            double d = 0.0;
            if (setPositive("GENERATIONS", value, 0.0, d)) search.maxGeneration = static_cast<int>(d);
         }
      );

      InputHandler::registerHandler("KEEPGENERATION", .35,
         [this](BaseControlVariables&, const std::string& value) {
            search.keepGeneration = IsSwitchOn(value);
         }
      );

      InputHandler::registerHandler("SEEDLIMIT", .35,
         [this](BaseControlVariables&, const std::string& value) {
            if (setPositive("SEEDLIMIT", value, 0.0, search.seedLimit)) {
               SnapToDefault(search.seedLimit, Bgaol::SearchConstants().seedLimit);
            }
         }
      );
   }

   const Bgaol::SearchConstants& getSearchConstants() const { return search; }

   // The search constants, each marked if it differs from the Fortran value
   std::string describeSearchConstants() const {
      const Bgaol::SearchConstants d;
      std::ostringstream os;
      os << "; search constants" << (search.IsDefault() ? " (all Fortran values)" : " (CHANGED from the Fortran values)") << std::endl;
      os << ";   DMINCAP " << search.dminCap << Mark(search.dminCap != d.dminCap) << std::endl;
      os << ";   DMINFRACTION " << search.dminFraction << Mark(search.dminFraction != d.dminFraction) << std::endl;
      os << ";   NVMAX " << search.nvmax << Mark(search.nvmax != d.nvmax) << std::endl;
      os << ";   RADIUSGROWTH " << search.radiusGrowth << Mark(search.radiusGrowth != d.radiusGrowth) << std::endl;
      os << ";   ERRORSHRINK " << search.errorShrink << Mark(search.errorShrink != d.errorShrink) << std::endl;
      os << ";   GENERATIONS " << search.maxGeneration << Mark(search.maxGeneration != d.maxGeneration) << std::endl;
      os << ";   SEEDLIMIT " << search.seedLimit << Mark(search.seedLimit != d.seedLimit) << std::endl;
      os << ";   KEEPGENERATION " << (search.keepGeneration ? "on" : "off")
         << Mark(search.keepGeneration != d.keepGeneration) << std::endl;
      return os.str();
   }

   bool shouldShowHelp() const { return helpRequested; }
   bool shouldRunTests() const { return testMode; }
   const std::vector<int>& getTestNumbers() const { return testNumbers; }
   bool shouldShowDetails() const { return showDetails; }
   bool getHasWebInput() const { return hasWebInput; }
   bool showCompactOutput() const { return compactOutput; }
   void setWebRun(bool webInput) { hasWebInput = webInput; }

   // Decode the first 6 floating point values (separated by blanks and/or commas).
   // Text after the sixth value is ignored.
   // On any failure among the first 6 tokens -- a bad token, fewer than 6 values,
   // overflow, a non-finite value, or a negative value -- sigmas is left empty.
   void setSigmas(const std::string& value) {
      sigmas.clear();

      std::string text(value);
      for (size_t i = 0; i < text.size(); ++i) {
         if (text[i] == ',') text[i] = ' ';
      }

      std::istringstream iss(text);
      std::vector<double> parsed;
      std::string token;
      while (parsed.size() < 6 && (iss >> token)) {
         double d = 0.0;
         if (!parseDouble(token, d)) return;
         parsed.push_back(d);
      }
      // anything after the sixth value is ignored

      if (parsed.size() != 6) return;
      sigmas = parsed;
   }

   const std::vector<double>& getSigmas() const { return sigmas; }
   bool hasSigmas() const { return !sigmas.empty(); }

   // The cell parameter errors for an analysis: the SIGMAS values if given,
   // otherwise .2 .2 .2 (Angstroms) .3 .3 .3 (degrees)
   void getErrors(double* ce) const {
      static const double defaultSigmas[6] = { 0.2, 0.2, 0.2, 0.3, 0.3, 0.3 };
      for (size_t i = 0; i < 6; ++i) {
         ce[i] = hasSigmas() ? sigmas[i] : defaultSigmas[i];
      }
   }

private:
   // The Fortran constants are single precision (0.05 is 0.0500000007), so a
   // value typed to match a default within 1e-6 is given the default exactly
   static void SnapToDefault(double& value, const double defaultValue) {
      if (std::fabs(value - defaultValue) <= 1.0e-6 * defaultValue) value = defaultValue;
   }

   static const std::string Mark(const bool changed) {
      return changed ? "   <-- changed" : "";
   }

   // Sets result from the first word of value, which must be a number
   // greater than minimum (or 0 < x for minimum 0); otherwise a warning is
   // printed and result is unchanged. Returns whether it was set.
   static bool setPositive(const std::string& name, const std::string& value,
      const double minimum, double& result) {
      std::istringstream iss(value);
      std::string token;
      iss >> token;
      double d = 0.0;
      if (!parseDouble(token, d) || d <= 0.0 || d < minimum) {
         std::cout << "; Warning: " << name << " needs a number";
         if (minimum > 0.0) std::cout << " of at least " << minimum;
         else std::cout << " greater than 0";
         std::cout << " -- \"" << value << "\" ignored" << std::endl;
         return false;
      }
      result = d;
      return true;
   }

   // The whole token must be a valid, finite number; "1.2x" is rejected.
   static bool parseDouble(const std::string& token, double& result) {
      const char* begin = token.c_str();
      char* end = nullptr;
      errno = 0;
      const double d = std::strtod(begin, &end);
      if (end == begin) return false;
      if (*end != '\0') return false;
      if (errno == ERANGE) return false;
      if (!std::isfinite(d)) return false;
      if (d < 0.0) return false;
      result = d;
      return true;
   }

   size_t blocksize = 0;
   size_t blockstart = 0;
   bool helpRequested = false;
   bool testMode = false;
   std::vector<int> testNumbers;
   bool showDetails = false;
   bool hasWebInput = false;
   bool compactOutput = false;
   std::vector<double> sigmas;
   Bgaol::SearchConstants search;   // the Fortran values unless changed
};

#endif // CMDBGAOL_CONTROLS_H
