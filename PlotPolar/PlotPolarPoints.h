#ifndef PLOTPOLAR_POINTS_H
#define PLOTPOLAR_POINTS_H

// PlotPolarPoints.h -- the polar coordinates of the cells, scaled to plot
// units. Polar coordinate k of a cell is the point at distance a_k (the
// k-th edge) and angle alpha_k (the k-th interaxial angle) from the origin:
//    (a cos alpha, a sin alpha),  (b cos beta, b sin beta),  (c cos gamma, c sin gamma)

#include <vector>

#include "PlottedPolar.h"
#include "Polar.h"
#include "Vector_2.h"

namespace PlotPolarPoints {

   inline std::vector<PlottedPolar> ConvertToPlottedPolar(const std::vector<Polar>& polarData, const double scale) {
      std::vector<PlottedPolar> plottedData;
      for (const Polar& polar : polarData) {
         const Vector_2 coord1(polar[0][0] * scale, polar[0][1] * scale);
         const Vector_2 coord2(polar[1][0] * scale, polar[1][1] * scale);
         const Vector_2 coord3(polar[2][0] * scale, polar[2][1] * scale);
         plottedData.emplace_back(PlottedPolar(coord1, coord2, coord3));
      }
      return plottedData;
   }

} // namespace PlotPolarPoints

#endif // PLOTPOLAR_POINTS_H
