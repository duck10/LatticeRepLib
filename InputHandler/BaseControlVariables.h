// BaseControlVariables.h
#ifndef BASE_CONTROL_VARIABLES_H
#define BASE_CONTROL_VARIABLES_H

#include "ControlFeature.h"
#include "InputHandler.h"
#include "Polar.h"
#include "rhrand.h"
#include "S6.h"

#include <cctype>
#include <memory>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

// Value of an on/off control such as SHOW, ECHO or SHOWCONTROLS (Dec 2026).
// The switch is off only for an explicit 0, FALSE, NO or OFF (any case, first
// word of the value); anything else -- including no value -- turns it on.
// Previously only "", 1 and TRUE turned a switch on, so a line such as
// "SHOW xxx" silently turned it off.
inline bool IsSwitchOn(const std::string& value) {
   std::istringstream iss(value);
   std::string word;
   iss >> word;
   for (char& c : word) {
      c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
   }
   return !(word == "0" || word == "FALSE" || word == "NO" || word == "OFF");
}

class BaseControlVariables {
protected:
   std::vector<std::unique_ptr<ControlFeature>> features;
   bool webRun = false;
   bool showControls = false;
   bool echo = false;
   // The starting seed of SharedRHrand() (rhrand.h), so this displays
   // honestly when SEED/RANDOMSEED is never set.
   int randomSeed = 19195;
   // controls filled by leading command-line words; see setPositionalControls
   std::vector<std::string> positionalControls;

public:
   // Oct 2026: the handlers registered in the constructors (here and in
   // every derived Controls class) capture 'this'. A copy would not
   // re-register, so its handlers would still point at the original object,
   // and input would silently go to the wrong object -- or to a destroyed
   // one. Copying is therefore forbidden. If the build fails with
   // "attempting to reference a deleted function", that code was copying a
   // controls object; pass it by reference instead.
   BaseControlVariables(const BaseControlVariables&) = delete;
   BaseControlVariables& operator=(const BaseControlVariables&) = delete;

   // Oct 2026: remove all registered handlers when the controls object is
   // destroyed, so nothing in InputHandler's static registry can point at a
   // dead object. Any input read afterwards gets "Unrecognized command"
   // instead of writing into freed memory.
   virtual ~BaseControlVariables() {
      InputHandler::clearHandlers();
   }

   BaseControlVariables() {
      InputHandler::registerHandler("ECHO", .5,
         [this](BaseControlVariables& controls, const std::string& value) {
            echo = IsSwitchOn(value);
         }
      );

      InputHandler::registerHandler("SHOW", .5,
         [this](BaseControlVariables& controls, const std::string& value) {
            showControls = IsSwitchOn(value);
         }
      );

      InputHandler::registerHandler("SHOWCONTROLS", .5,
         [this](BaseControlVariables& controls, const std::string& value) {
            showControls = IsSwitchOn(value);
         }
      );

      // WEB_INPUT can only turn web mode ON (Oct 2026). Stdin is untrusted
      // in web runs, and web mode is what enforces the output-file and
      // RANDOM-count limits, so input must never be able to switch it off.
      InputHandler::registerHandler("WEB_INPUT", .5,
         [](BaseControlVariables& controls, const std::string& value) {
            if (value == "1" || value == "TRUE" || value.empty()) {
               controls.webRun = true;
            }
         }
      );

      // SEED / RANDOMSEED -- seeds SharedRHrand() (rhrand.h), the one
      // generator that every random number in the library comes from
      // (Dec 2026; before that S6, Polar and several other places each had
      // a generator of their own, and SEED reached only some of them). The
      // same input with the same SEED therefore gives the same output.
      // The default seed is 19195. Registered here, not in any
      // one program's own Controls class, so every program built on this
      // framework gets it automatically -- Larry's point: the only way
      // this can be genuinely universal (not just "applied once instead
      // of at several call sites in one program") is for it to take
      // effect eagerly, inside the base class, as the line is parsed --
      // not deferred to some later single call site in a specific
      // main(), which only ever reaches that one program and only
      // whatever runs after that call.
      //
      // Two names for the same handler, both kept (not one renamed to
      // the other) -- SEED was briefly renamed to RANDOMSEED out of a
      // (subsequently disproven, via CmdSellaControls's own SHOW output)
      // concern that it collided with SEEDBOUNDARIES; both names are
      // now registered so nothing that already used SEED breaks.
      const auto seedHandler = [this](BaseControlVariables&, const std::string& value) {
         randomSeed = std::stoi(value);
         SharedRHrand().srandom(randomSeed);
         };
      InputHandler::registerHandler("SEED", .5, seedHandler);
      InputHandler::registerHandler("RANDOMSEED", .5, seedHandler);
   }

   template<typename T>
   T* getFeature() {
      for (auto& feature : features) {
         if (auto* p = dynamic_cast<T*>(feature.get())) {
            return p;
         }
      }
      return nullptr;
   }

   virtual bool handleInput(const std::string& command, const std::string& value) {
      for (auto& feature : features) {
         if (feature->handleInput(command, value)) {
            return true;
         }
      }
      return false;
   }

   virtual std::string getState() const {
      std::ostringstream oss;
      for (const auto& feature : features) {
         oss << feature->getFeatureState();
      }
      return oss.str();
   }

   bool getWebRun() const { return webRun; }
   void setWebRun(const bool webrun) { webRun = webrun; }
   void setHasWebInput(const bool b) { webRun = b; }
   bool getHasWebInput() const { return webRun; }
   bool getShowControls() const { return showControls; }
   bool getShouldControls() const { return showControls; }
   void setShowContols(const bool b) { showControls = b; }
   bool getEcho() const { return echo; }
   void setEcho(const bool b) { echo = b; }
   bool shouldShowControls() const { return showControls; }
   int getRandomSeed() const { return randomSeed; }

   // Dec 2026: positional command-line arguments. Call this in a program's
   // controls constructor, next to its registerHandler calls, to let
   // command-line words that come before any keyword fill controls in order:
   //    setPositionalControls({ "COUNT", "TYPE" });
   // makes "CmdGen 1 44 C1" mean the lines "COUNT 1" and "TYPE 44 C1" -- one
   // word for each control, the last control taking all the remaining words.
   // Keywords work as well ("CmdGen COUNT 1 TYPE 44 C1"), and the same
   // controls given in the input override the command line. Programs that do
   // not call this take keywords only.
   void setPositionalControls(const std::vector<std::string>& names) { positionalControls = names; }
   const std::vector<std::string>& getPositionalControls() const { return positionalControls; }

   friend std::ostream& operator<<(std::ostream& os, const BaseControlVariables& cv);
};

inline std::ostream& operator<<(std::ostream& os, const BaseControlVariables& cv) {
   os << ";Control Variables:" << std::endl;
   for (const auto& feature : cv.features) {
      feature->writeToStream(os);
   }
   return os;
}

#endif // BASE_CONTROL_VARIABLES_H
