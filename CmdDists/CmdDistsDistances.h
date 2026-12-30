#ifndef CMDDISTS_DISTANCES_H
#define CMDDISTS_DISTANCES_H

// CmdDistsDistances.h -- the three distances CmdDists reports between two
// cells, used by the program and by its self-tests.
//
//   G6-Euclid  Euclidean distance between the G6 vectors of the cells as
//              entered: not reduced, not made primitive. It depends on the
//              description of each cell, so it is zero only for identical
//              input, and cells of one lattice described differently can
//              be far apart.
//   NCDist     the Andrews-Bernstein distance between the Niggli-reduced
//              primitive cells (G6 space). NCDist is an iterative search
//              for a short path through the boundaries of the Niggli cone,
//              and now and then NCDist(a,b) and NCDist(b,a) differ (about
//              0.5% of random pairs, by up to about 1.5%). The search can
//              only miss a shorter path, so the smaller value is reported.
//   CS6Dist    the Andrews-Bernstein distance between the Selling-reduced
//              primitive cells (S6 space)
// NCDist and CS6Dist are distances between lattices: zero for two
// descriptions of the same lattice. All three are in G6/S6 units, length^2.

#include <algorithm>
#include <string>

#include "CS6Dist.c"
#include "G6.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "NCDist.h"
#include "S6.h"

namespace CmdDistsDistances {

   // a cell as CmdDists keeps it: the input, and its reduced primitive forms
   struct PreparedCell {
      std::string lattice;
      LRL_Cell cell;
      G6 niggli;
      S6 selling;
   };

   inline PreparedCell Prepare(const std::string& lattice, const LRL_Cell& cell) {
      PreparedCell p;
      p.lattice = lattice;
      p.cell = cell;
      p.niggli = G6(LatticeConverter::NiggliReduceCell(lattice, cell));
      p.selling = S6(LatticeConverter::SellingReduceCell(lattice, cell));
      return p;
   }

   struct Distances {
      double euclid = 0.0;
      double ncdist = 0.0;
      double cs6dist = 0.0;
   };

   inline Distances Between(const PreparedCell& a, const PreparedCell& b) {
      // NCDist and CS6Dist take non-const arrays, so work on copies
      G6 g1(a.niggli);
      G6 g2(b.niggli);
      S6 s1(a.selling);
      S6 s2(b.selling);
      Distances d;
      d.euclid = (G6(a.cell) - G6(b.cell)).norm();
      d.ncdist = std::min(NCDist(g1.data(), g2.data()), NCDist(g2.data(), g1.data()));
      d.cs6dist = CS6Dist(s1.data(), s2.data());
      return d;
   }

} // namespace CmdDistsDistances

#endif // CMDDISTS_DISTANCES_H
