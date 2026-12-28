// DirichletControls.h
#ifndef INPUTHANDLER_DIRICHLET_FEATURES_H
#define INPUTHANDLER_DIRICHLET_FEATURES_H

#include "BaseControlVariables.h"
#include "BlockUtils.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"

#include "DirichletSettings.h"

#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class DirichletControls : public BaseControlVariables {
public:

   friend std::ostream& operator<< (std::ostream& os, const DirichletControls& csc) {
      const DirichletSettings& st = csc.settings;
      os << "; DirichletControls" << std::endl;
      os << ";   file prefix " << csc.prefix << std::endl;
      os << ";   blockstart " << csc.blockstart << std::endl;
      os << ";   blocksize  " << csc.blocksize << std::endl;
      os << ";   reduction " << st.reduction << std::endl;
      os << ";   lattice limit " << st.latticeLimit << std::endl;
      os << ";   images " << st.numberOfImages << std::endl;
      os << ";   rotate x " << st.rotateX << std::endl;
      os << ";   stereo " << st.rotateStereo << std::endl;
      os << ";   scale " << st.scale << std::endl;
      os << ";   face color " << st.faceColor << std::endl;
      os << ";   vertices " << ((st.printVertices) ? "true" : "false") << std::endl;
      for (const std::string& note : st.notes) os << ";   note " << note << std::endl;
      os << ";   from the web " << ((csc.webRun) ? "true" : "false") << std::endl;
      os << ";   run tests " << ((csc.testMode) ? "true" : "false");
      if (csc.testMode) {
         if (csc.testNumbers.empty()) {
            os << "  tests: all";
         }
         else {
            os << "  tests:";
            for (const int n : csc.testNumbers) os << " " << n;
         }
      }
      return os;
   }

   DirichletControls() {

      InputHandler::registerHandler("BLOCKSIZE", 0.35,
         [this](const BaseControlVariables&, const std::string& value) {
            setBlockSize(static_cast<int>(std::stoul(value)));
         });

      InputHandler::registerHandler("BLOCKSTART", 0.35,
         [this](const BaseControlVariables&, const std::string& value) {
            setBlockStart(static_cast<int>(std::stoul(value)));
         });

      // REDUCTION SELLING (default) or NIGGLI -- how the cell is reduced
      // before its Dirichlet faces are found
      InputHandler::registerHandler("REDUCTION", 0.35,
         [this](const BaseControlVariables&, const std::string& value) {
            const std::string v = LRL_StringTools::strToupper(value);
            if (v == "SELLING" || v == "NIGGLI") settings.reduction = v;
            else std::cout << "; Warning: REDUCTION must be SELLING or NIGGLI, keeping "
               << settings.reduction << std::endl;
         });

      // LATTICELIMIT n -- search lattice points with indices -n..n for faces
      InputHandler::registerHandler("LATTICELIMIT", 0.35,
         [this](const BaseControlVariables&, const std::string& value) {
            SetInt(value, "LATTICELIMIT", 1, 3, settings.latticeLimit);
         });

      // IMAGES n -- number of images in the rotation series
      InputHandler::registerHandler("IMAGES", 0.35,
         [this](const BaseControlVariables&, const std::string& value) {
            SetInt(value, "IMAGES", 1, 72, settings.numberOfImages);
         });

      // ROTATEX degrees -- tilt about x before the series
      InputHandler::registerHandler("ROTATEX", 0.35,
         [this](const BaseControlVariables&, const std::string& value) {
            SetDouble(value, "ROTATEX", -360.0, 360.0, settings.rotateX);
         });

      // STEREO degrees -- rotation about y from one image to the next
      InputHandler::registerHandler("STEREO", 0.35,
         [this](const BaseControlVariables&, const std::string& value) {
            SetDouble(value, "STEREO", -180.0, 180.0, settings.rotateStereo);
         });

      // SCALE factor -- image size multiplier
      InputHandler::registerHandler("SCALE", 0.35,
         [this](const BaseControlVariables&, const std::string& value) {
            SetDouble(value, "SCALE", 0.1, 10.0, settings.scale);
         });

      // FACECOLOR name -- an SVG color name (the input cleaner removes #)
      InputHandler::registerHandler("FACECOLOR", 0.35,
         [this](const BaseControlVariables&, const std::string& value) {
            if (value.empty()) std::cout << "; Warning: FACECOLOR needs a color" << std::endl;
            else settings.faceColor = value;
         });

      // VERTICES (or VERTICES ON / OFF) -- list the vertices of each Dirichlet
      // cell, on the console and in the comment at the end of the SVG
      InputHandler::registerHandler("VERTICES", 0.35,
         [this](const BaseControlVariables&, const std::string& value) {
            settings.printVertices = IsSwitchOn(value);
         });

      // NOTE text -- a line for the comment at the end of the SVG; may be repeated
      InputHandler::registerHandler("NOTE", 0.35,
         [this](const BaseControlVariables&, const std::string& value) {
            settings.notes.push_back(value);
         });

      // HELP or ? -- print the help text (HelpDirichlet.h) and exit.
      InputHandler::registerHandler("HELP", 0.35,
         [this](const BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", 0.35,
         [this](const BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // TEST -- run the self-tests in DirichletTests.h. Same convention as CmdLMP3:
      //   TEST            run all tests
      //   TEST n1 n2 ...  add tests to the list; TEST lines accumulate
      //   TEST 0          run all tests (clears any accumulated list)
      //   TEST 999        list the tests
      InputHandler::registerHandler("TEST", 0.35,
         [this](const BaseControlVariables&, const std::string& value) {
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

   // a copy of the drawing and computing settings, for each DirichletCell
   const DirichletSettings& getSettings() const { return settings; }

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

   int getBlockSize() const { return  static_cast<int>(blocksize); }
   int getBlockStart() const { return static_cast<int>(blockstart); }
   std::string getPrefix() const { return prefix; }

private:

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

   DirichletSettings settings;
   bool helpRequested = false;
   bool testMode = false;
   std::vector<int> testNumbers;

   void setBlockSize(int size) {
      long long val = static_cast<long long>(size);
      if (val <= 0) {
         std::cout << ";Warning: Blocksize must be positive, using "
            << DEFAULT_BLOCKSIZE << std::endl;
         blocksize = DEFAULT_BLOCKSIZE;
      }
      else if (webRun && static_cast<size_t>(val) > MAX_BLOCKSIZE) {
         std::cout << ";Warning: Blocksize exceeds web limit, using "
            << MAX_BLOCKSIZE << std::endl;
         blocksize = MAX_BLOCKSIZE;
      }
      else {
         blocksize = static_cast<size_t>(val);
      }
   }

   void setBlockStart(int start) {
      long long val = static_cast<long long>(start);
      if (val < 0) {
         std::cout << ";Warning: Blockstart cannot be negative, using 0" << std::endl;
         blockstart = 0;
      }
      else {
         blockstart = start;
      }
   }

   static constexpr size_t MIN_BLOCKSIZE = BlockUtils::MIN_BLOCKSIZE;
   static constexpr size_t MAX_BLOCKSIZE = BlockUtils::MAX_BLOCKSIZE;
   static constexpr size_t DEFAULT_BLOCKSIZE = BlockUtils::MAX_BLOCKSIZE;

   size_t blockstart = BlockUtils::MIN_BLOCKSTART;
   size_t blocksize = BlockUtils::DEFAULT_BLOCKSIZE;

   // File prefix member
   const std::string prefix = "DIR";

};

#endif // INPUTHANDLER_DIRICHLET_FEATURES_H
