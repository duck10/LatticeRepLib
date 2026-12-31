#ifndef CMD_SAUC_CONTROLS_H
#define CMD_SAUC_CONTROLS_H

// CmdSaucControls.h -- the controls of CmdSauc. Each control's value is
// parsed by the pure functions in CmdSaucSettings.h and stored in a small
// copyable SaucSettings, which the program reads with getSettings().

#include "BaseControlVariables.h"
#include "CmdSaucSettings.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"

#include <cstddef>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

class CmdSaucControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const CmdSaucControls& fc) {
      os << fc.getState();
      return os;
   }

   CmdSaucControls() {
      // HELP or ? -- print the help text (HelpCmdSauc.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // TEST -- run the self-tests in CmdSaucTests.h before processing any input.
      // Same convention as CmdLMP3: TEST alone or TEST 0 runs all tests;
      // numbers accumulate, also over repeated TEST lines; TEST 999 lists them.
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

      // BLOCKSTART and BLOCKSIZE are accepted (the web page may send them)
      // but not used: CmdSauc writes no files.
      InputHandler::registerHandler("BLOCKSIZE", 0.35,
         [](const BaseControlVariables&, const std::string&) {
         });
      InputHandler::registerHandler("BLOCKSTART", 0.35,
         [](const BaseControlVariables&, const std::string&) {
         });

      InputHandler::registerHandler("METRIC", 0.2,
         [this](const BaseControlVariables&, const std::string& value) {
            SetMetric(value);
         });
      InputHandler::registerHandler("SPACE", 0.2,
         [this](const BaseControlVariables&, const std::string& value) {
            SetMetric(value);
         });
      InputHandler::registerHandler("SAUCMETRIC", 0.4,
         [this](const BaseControlVariables&, const std::string& value) {
            SetMetric(value);
         });

      InputHandler::registerHandler("RANGEA", 0.4,
         [this](const BaseControlVariables&, const std::string& value) {
            SetRange(value, CmdSaucSettings::MAX_RANGE_LENGTH, "RANGEA", settings.rangeA);
         });
      InputHandler::registerHandler("RANGEB", 0.4,
         [this](const BaseControlVariables&, const std::string& value) {
            SetRange(value, CmdSaucSettings::MAX_RANGE_LENGTH, "RANGEB", settings.rangeB);
         });
      InputHandler::registerHandler("RANGEC", 0.4,
         [this](const BaseControlVariables&, const std::string& value) {
            SetRange(value, CmdSaucSettings::MAX_RANGE_LENGTH, "RANGEC", settings.rangeC);
         });
      InputHandler::registerHandler("RANGEALPHA", 0.4,
         [this](const BaseControlVariables&, const std::string& value) {
            SetRange(value, CmdSaucSettings::MAX_RANGE_ANGLE, "RANGEALPHA", settings.rangeAlpha);
         });
      InputHandler::registerHandler("RANGEBETA", 0.4,
         [this](const BaseControlVariables&, const std::string& value) {
            SetRange(value, CmdSaucSettings::MAX_RANGE_ANGLE, "RANGEBETA", settings.rangeBeta);
         });
      InputHandler::registerHandler("RANGEGAMMA", 0.4,
         [this](const BaseControlVariables&, const std::string& value) {
            SetRange(value, CmdSaucSettings::MAX_RANGE_ANGLE, "RANGEGAMMA", settings.rangeGamma);
         });

      InputHandler::registerHandler("RADIUS", 0.4,
         [this](const BaseControlVariables&, const std::string& value) {
            SetRadius(value);
         });
      InputHandler::registerHandler("RANGESPHERE", 0.4,
         [this](const BaseControlVariables&, const std::string& value) {
            SetRadius(value);
         });
      InputHandler::registerHandler("SPHERERADIUS", 0.4,
         [this](const BaseControlVariables&, const std::string& value) {
            SetRadius(value);
         });

      InputHandler::registerHandler("NEAREST", 0.2,
         [this](const BaseControlVariables&, const std::string&) {
            settings.similarity = 1;
         });
      InputHandler::registerHandler("SPHERE", 0.2,
         [this](const BaseControlVariables&, const std::string&) {
            settings.similarity = 2;
         });
      InputHandler::registerHandler("RANGE", 0.2,
         [this](const BaseControlVariables&, const std::string&) {
            settings.similarity = 3;
         });
      InputHandler::registerHandler("DOMAIN", 0.4,
         [this](const BaseControlVariables&, const std::string& value) {
            const int d = CmdSaucSettings::ParseDomain(value);
            if (d < 0) {
               std::cout << "; Warning: unknown DOMAIN '" << value << "', using "
                  << CmdSaucSettings::SimilarityName(CmdSaucSettings::DEFAULT_SIMILARITY) << std::endl;
               settings.similarity = CmdSaucSettings::DEFAULT_SIMILARITY;
            }
            else {
               settings.similarity = d;
            }
         });

      InputHandler::registerHandler("HITS", 0.4,
         [this](const BaseControlVariables&, const std::string& value) {
            const int h = CmdSaucSettings::ParseHits(value);
            if (h < 0) {
               std::cout << "; Warning: invalid number of hits '" << value << "' (1 to "
                  << CmdSaucSettings::MAX_HITS << "), using " << CmdSaucSettings::DEFAULT_HITS << std::endl;
               settings.hits = CmdSaucSettings::DEFAULT_HITS;
            }
            else {
               settings.hits = h;
            }
         });
   }

   std::string getState() const {
      std::ostringstream oss;
      oss << "; Web run: " << ((this->getHasWebInput()) ? "true" : "false") << std::endl
         << "; metric: " << settings.algorithm << " " << CmdSaucSettings::AlgorithmName(settings.algorithm) << std::endl
         << "; domain: " << CmdSaucSettings::SimilarityName(settings.similarity) << std::endl
         << "; hits: " << settings.hits << std::endl
         << "; sphere radius: " << settings.radius << (settings.radiusIsPercent ? " percent" : " Angstroms") << std::endl
         << "; ranges a b c: " << settings.rangeA << " " << settings.rangeB << " " << settings.rangeC << std::endl
         << "; ranges alpha beta gamma: " << settings.rangeAlpha << " " << settings.rangeBeta << " " << settings.rangeGamma << std::endl
         << "; run tests " << (testMode ? "true" : "false") << std::endl;
      return oss.str();
   }

   const CmdSaucSettings::SaucSettings& getSettings() const { return settings; }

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
   void SetMetric(const std::string& value) {
      const int m = CmdSaucSettings::ParseMetric(value);
      if (m < 0) {
         std::cout << "; Warning: unknown METRIC '" << value << "', using "
            << CmdSaucSettings::AlgorithmName(CmdSaucSettings::DEFAULT_ALGORITHM) << std::endl;
         settings.algorithm = CmdSaucSettings::DEFAULT_ALGORITHM;
      }
      else {
         settings.algorithm = m;
      }
   }

   void SetRadius(const std::string& value) {
      double radius = settings.radius;
      bool isPercent = settings.radiusIsPercent;
      bool ok = false;
      CmdSaucSettings::ParseRadius(value, radius, isPercent, ok);
      if (ok) {
         settings.radius = radius;
         settings.radiusIsPercent = isPercent;
      }
      else {
         std::cout << "; Warning: invalid sphere radius '" << value << "' (0.1 to "
            << CmdSaucSettings::MAX_RADIUS_ANGSTROMS << " Angstroms, or 0.1% to "
            << CmdSaucSettings::MAX_RADIUS_PERCENT << "%), using "
            << CmdSaucSettings::DEFAULT_RADIUS << " percent" << std::endl;
         settings.radius = CmdSaucSettings::DEFAULT_RADIUS;
         settings.radiusIsPercent = CmdSaucSettings::DEFAULT_RADIUS_IS_PERCENT;
      }
   }

   static void SetRange(const std::string& value, const double max, const std::string& name, double& target) {
      const double r = CmdSaucSettings::ParseRange(value, max);
      if (r < 0.0) {
         std::cout << "; Warning: invalid " << name << " '" << value << "' (0.1 to " << max
            << "), using " << CmdSaucSettings::DEFAULT_RANGE << std::endl;
         target = CmdSaucSettings::DEFAULT_RANGE;
      }
      else {
         target = r;
      }
   }

   CmdSaucSettings::SaucSettings settings;
   bool helpRequested = false;
   bool testMode = false;
   std::vector<int> testNumbers;
};

#endif // CMD_SAUC_CONTROLS_H
