#ifndef CMD_SPECTRAL_CONTROLS_H
#define CMD_SPECTRAL_CONTROLS_H

// CmdSpectralControls.h (2026-12-16) -- controls for CmdSpectral.
// All InputHandler::registerHandler calls are here; the help text is in
// HelpSpectral.h. The tuned constants of the method are controls, and
// getSettings() copies them into a SpectralSettings object, which is what
// the computation and the tests use.

#include "BaseControlVariables.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"
#include "SpectralDistance.h"

#include <algorithm>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

// Limits. Web runs read untrusted input, so the counts that set the run time
// are capped more tightly there.
inline constexpr int SPECTRAL_MAX_POINTS_WEB = 10000;
inline constexpr int SPECTRAL_MAX_POINTS_DESKTOP = 1000000;
inline constexpr int SPECTRAL_MAX_VECTORS_WEB = 1000;
inline constexpr int SPECTRAL_MAX_VECTORS_DESKTOP = 20000;
inline constexpr int SPECTRAL_MAX_PATH_WEB = 100;
inline constexpr int SPECTRAL_MAX_PATH_DESKTOP = 10000;
inline constexpr int SPECTRAL_MAX_TESTCOUNT_WEB = 200;
inline constexpr int SPECTRAL_MAX_TESTCOUNT_DESKTOP = 100000;

class CmdSpectralControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const CmdSpectralControls& ctrl) {
      const SpectralSettings s = ctrl.getSettings();
      os << "; CmdSpectralControls" << std::endl;
      os << ";   show controls " << ((ctrl.showControls) ? "true" : "false") << std::endl;
      os << ";   webRun " << ((ctrl.webRun) ? "true" : "false") << std::endl;
      os << ";   points on the line " << s.samplePoints << std::endl;
      os << ";   vectors below q_max " << s.vectorCount << std::endl;
      os << ";   blur (relative error e) " << s.relativeError << std::endl;
      os << ";   base width (fraction of q_max) " << s.baseWidth << std::endl;
      os << ";   taper start (fraction of q_max) " << s.taperStart << std::endl;
      os << ";   width cut (widths) " << s.widthCut << std::endl;
      os << ";   algorithm " << SpectralAlgorithmName(s.algorithm) << std::endl;
      os << ";   spectrum " << SpectralSpaceName(s.space) << std::endl;
      os << ";   scale to unit volume " << ((s.scaleToUnitVolume) ? "true" : "false") << std::endl;
      os << ";   path points " << ctrl.getPathPoints() << ((ctrl.getPathPoints() == 0) ? " (no path)" : "") << std::endl;
      os << ";   test count " << ctrl.getTestCount() << std::endl;
      os << ";   file prefix " << ctrl.getPrefix() << std::endl;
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

   CmdSpectralControls() {
      // HELP or ? -- print the help text (HelpSpectral.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // POINTS n -- number of points on the line 0 < q < q_max at which the
      // blurred spectra are sampled and compared
      InputHandler::registerHandler("POINTS", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const int n = std::stoi(value);
            if (n < 10) {
               std::cout << "; Warning: POINTS must be at least 10; value " << n << " ignored" << std::endl;
            }
            else {
               samplePoints = n;
            }
         });

      // VECTORS n -- number of lattice vectors below q_max (sets the end of the line)
      InputHandler::registerHandler("VECTORS", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const int n = std::stoi(value);
            if (n < 10) {
               std::cout << "; Warning: VECTORS must be at least 10; value " << n << " ignored" << std::endl;
            }
            else {
               vectorCount = n;
            }
         });

      // BLUR e -- relative error in cell lengths; the width grows as 2 e q
      InputHandler::registerHandler("BLUR", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const double e = std::stod(value);
            if (e < 0.0 || e > 0.5) {
               std::cout << "; Warning: BLUR must be in [0, 0.5]; value " << e << " ignored" << std::endl;
            }
            else {
               relativeError = e;
            }
         });

      // BASEWIDTH w -- the width at q = 0, as a fraction of q_max
      InputHandler::registerHandler("BASEWIDTH", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const double w = std::stod(value);
            if (w <= 0.0 || w > 0.5) {
               std::cout << "; Warning: BASEWIDTH must be in (0, 0.5]; value " << w << " ignored" << std::endl;
            }
            else {
               baseWidth = w;
            }
         });

      // TAPER f -- weight 1 below f*q_max, falling smoothly to 0 at q_max
      InputHandler::registerHandler("TAPER", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const double f = std::stod(value);
            if (f < 0.0 || f >= 1.0) {
               std::cout << "; Warning: TAPER must be in [0, 1); value " << f << " ignored" << std::endl;
            }
            else {
               taperStart = f;
            }
         });

      // WIDTHCUT k -- overlap terms farther apart than k widths are skipped
      InputHandler::registerHandler("WIDTHCUT", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const double k = std::stod(value);
            if (k < 2.0 || k > 50.0) {
               std::cout << "; Warning: WIDTHCUT must be in [2, 50]; value " << k << " ignored" << std::endl;
            }
            else {
               widthCut = k;
            }
         });

      // ALGORITHM name -- CUMULATIVE (default), RELATIVE, COSINE or L2
      InputHandler::registerHandler("ALGORITHM", .35,
         [this](BaseControlVariables&, const std::string& value) {
            setAlgorithm(value);
         });
      InputHandler::registerHandler("METHOD", .35,
         [this](BaseControlVariables&, const std::string& value) {
            setAlgorithm(value);
         });

      // SPECTRUM RECIPROCAL (default) or DIRECT -- which lattice's vectors
      InputHandler::registerHandler("SPECTRUM", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const std::string v = FirstWord(value);
            if (v == "RECIPROCAL" || v == "R") {
               space = SpectralSpace::Reciprocal;
            }
            else if (v == "DIRECT" || v == "D") {
               space = SpectralSpace::Direct;
            }
            else {
               std::cout << "; Warning: SPECTRUM must be RECIPROCAL or DIRECT; '" << value << "' ignored" << std::endl;
            }
         });

      // SCALE VOLUME -- rescale each lattice to unit volume (compare shape only)
      // SCALE NONE (default) -- compare as given
      InputHandler::registerHandler("SCALE", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const std::string v = FirstWord(value);
            if (v == "VOLUME" || v == "V") {
               scaleToUnitVolume = true;
            }
            else if (v == "NONE" || v == "N") {
               scaleToUnitVolume = false;
            }
            else {
               scaleToUnitVolume = IsSwitchOn(value);
            }
         });

      // PATH n -- n points on a straight S6 line between successive input
      // cells; PATH 0 (default) compares the input cells themselves
      InputHandler::registerHandler("PATH", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const int n = (value.empty()) ? 20 : std::stoi(value);
            if (n == 0) {
               pathPoints = 0;
            }
            else if (n < 2) {
               std::cout << "; Warning: PATH needs at least 2 points; value " << n << " ignored" << std::endl;
            }
            else {
               pathPoints = n;
            }
         });

      // TESTCOUNT n -- number of random pairs in the statistical tests
      InputHandler::registerHandler("TESTCOUNT", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const int n = std::stoi(value);
            if (n < 1) {
               std::cout << "; Warning: TESTCOUNT must be positive; value " << n << " ignored" << std::endl;
            }
            else {
               testCount = n;
            }
         });

      // TEST -- run the self-tests before processing any input.
      // Same convention as CmdLMP3:
      //   TEST            run all tests
      //   TEST n          add test n to the list of tests to run
      //   TEST n1 n2 ...  add several tests in one line
      //   TEST may be repeated on separate lines; each occurrence adds to the list.
      //   TEST 0          run all tests (clears any accumulated list)
      //   TEST 999        list the tests
      InputHandler::registerHandler("TEST", .35,
         [this](BaseControlVariables&, const std::string& value) {
            testMode = true;
            if (value.empty() || LRL_StringTools::strToupper(value) == "TEST") {
               return;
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

   // The settings used by the computation and the tests. Counts are capped
   // here, at use, so the result does not depend on the order of the input
   // lines (WEB_INPUT may come after POINTS).
   SpectralSettings getSettings() const {
      SpectralSettings s;
      s.samplePoints = std::min(samplePoints, (webRun) ? SPECTRAL_MAX_POINTS_WEB : SPECTRAL_MAX_POINTS_DESKTOP);
      s.vectorCount = std::min(vectorCount, (webRun) ? SPECTRAL_MAX_VECTORS_WEB : SPECTRAL_MAX_VECTORS_DESKTOP);
      s.relativeError = relativeError;
      s.baseWidth = baseWidth;
      s.taperStart = taperStart;
      s.widthCut = widthCut;
      s.algorithm = algorithm;
      s.space = space;
      s.scaleToUnitVolume = scaleToUnitVolume;
      return s;
   }

   int getPathPoints() const {
      return std::min(pathPoints, (webRun) ? SPECTRAL_MAX_PATH_WEB : SPECTRAL_MAX_PATH_DESKTOP);
   }

   int getTestCount() const {
      return std::min(testCount, (webRun) ? SPECTRAL_MAX_TESTCOUNT_WEB : SPECTRAL_MAX_TESTCOUNT_DESKTOP);
   }

   std::string getPrefix() const { return prefix; }
   bool shouldShowHelp() const { return helpRequested; }
   bool shouldRunTests() const { return testMode; }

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
   static std::string FirstWord(const std::string& value) {
      std::istringstream iss(LRL_StringTools::strToupper(value));
      std::string word;
      iss >> word;
      return word;
   }

   void setAlgorithm(const std::string& value) {
      const std::string v = FirstWord(value);
      if (v == "CUMULATIVE" || v == "CUM") {
         algorithm = SpectralAlgorithm::Cumulative;
      }
      else if (v == "RELATIVE" || v == "REL") {
         algorithm = SpectralAlgorithm::Relative;
      }
      else if (v == "COSINE" || v == "COS") {
         algorithm = SpectralAlgorithm::Cosine;
      }
      else if (v == "L2") {
         algorithm = SpectralAlgorithm::L2;
      }
      else {
         std::cout << "; Warning: ALGORITHM must be CUMULATIVE, RELATIVE, COSINE or L2; '" << value << "' ignored" << std::endl;
      }
   }

   bool helpRequested = false;
   bool testMode = false;
   std::vector<int> testNumbers;

   int samplePoints = 2000;
   int vectorCount = 200;
   double relativeError = 0.002;
   double baseWidth = 0.001;
   double taperStart = 0.8;
   double widthCut = 6.0;
   SpectralAlgorithm algorithm = SpectralAlgorithm::Cumulative;
   SpectralSpace space = SpectralSpace::Reciprocal;
   bool scaleToUnitVolume = false;
   int pathPoints = 0;
   int testCount = 1000;

   const std::string prefix = "SPC";
};

#endif // CMD_SPECTRAL_CONTROLS_H
