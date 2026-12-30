#ifndef COLOR_GUIDE_H
#define COLOR_GUIDE_H

// ColorGuide.h -- the color guide under the PlotC3 and PlotPolar plots: a
// row of circles running through the colors of the points, from the first
// point's color (left) to the last point's (right).

#include <cstddef>
#include <string>

#include "ColorTables.h"

namespace ColorGuide {

   const size_t nColorGuideCircles = 9;

   inline std::string PrepareColorGuide(const ColorRange& colorRange, const int xint, const int yint) {
      std::string out;
      for (size_t i = 0; i < nColorGuideCircles; ++i) {
         // i = 0 is the first color, i = nColorGuideCircles - 1 the last
         const double frac = static_cast<double>(i) / static_cast<double>(nColorGuideCircles - 1);
         unsigned long r = 0;
         unsigned long g = 0;
         unsigned long b = 0;
         colorRange.GetRGBFromRangeFraction(frac, r, g, b);
         const std::string x = std::to_string(xint + static_cast<int>(i) * 15);
         const std::string y = std::to_string(yint);
         out += "<circle  r=\"12\" stroke = \"black\" stroke-width=\"0.5\""
            " fill= \"rgb(" + std::to_string(r) + ", " + std::to_string(g) + ", " + std::to_string(b) + ")\""
            " cx=\"" + x + "\""
            " cy=\"" + y + "\"/>\n";
      }
      return out;
   }

} // namespace ColorGuide

#endif // COLOR_GUIDE_H
