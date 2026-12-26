#ifndef CMD_SCALE_UTILS
#define CMD_SCALE_UTILS

#include <iostream>
#include <string>

#include "LRL_StringTools.h"

namespace CmdScaleUtils
{
   // Dec 2026: S6, V or VOLUME (any case). Anything else gives VOLUME, with a
   // warning. (This used to be a substring search, so S, 6 or OLU were
   // accepted and then produced no output.)
   inline std::string verifyScaleType(const std::string& s) {
      const std::string upper = LRL_StringTools::strToupper(s);
      if (upper == "S6" || upper == "V" || upper == "VOLUME") {
         return upper;
      }
      std::cout << "; Warning: TYPE must be S6, V or VOLUME, not '" << s
         << "'; using VOLUME" << std::endl;
      return "VOLUME";
   }
}

#endif  // CMD_SCALE_UTILS
