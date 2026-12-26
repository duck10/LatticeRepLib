#include "Delone.h"
#include "G6.h"
#include "KrivyGruberG6.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "S6.h"
#include "LatticeConverter.h"
#include "LRL_MaximaTools.h"
#include "LRL_Vector3.h"
#include "MatG6.h"
#include "LRL_ReadLatticeData.h"
#include "LRL_ToString.h"
#include "MatS6.h"
#include "Niggli.h"
#include "Selling.h"

#include <iostream>
#include <string>


LatticeConverter::LatticeConverter(const eOutputType type)
   : m_OutputType(type)
{

}

LRL_Cell LatticeConverter::MakePrimitiveCell(const std::string& lattice, const LRL_Cell& cell) {
   if (lattice == "P") return cell;
   const G6 g6 = G6(cell);
   const MatG6 mLattice = LRL_Cell::LatSymMatG6(lattice, cell);
   const G6 returnG6 = mLattice * g6;
   return LRL_Cell(returnG6);
}

void LatticeConverter::SetOutputMaxima(void) { m_OutputType = emaxima; }
void LatticeConverter::SetOutputText(void) { m_OutputType = etext; }

LRL_Cell LatticeConverter::NiggliReduceCell(const std::string& lattice, const LRL_Cell& cell) {
   const G6 g6 = G6(cell);
   const MatG6 mLattice = LRL_Cell::LatSymMatG6(lattice, cell);
   // KrivyGruberG6 meets all the Niggli conditions, special ones included.
   // The Niggli::Reduce paths in Niggli.cpp can cycle (for example on
   // I 10 10 14 90 90 90) and can break the tie conditions.
   const ReductionResult result = KrivyGruberG6<double>::Reduce(mLattice * g6);
   if (!result.succeeded()) {
      std::cout << "; Warning: Niggli reduction hit its cycle limit; returning the last cell" << std::endl;
   }
   return LRL_Cell(result.reducedCell);
}

LRL_Cell LatticeConverter::NiggliReduceCell(const std::string& lattice, const LRL_Cell& cell, MatG6& mat) {
   const MatG6 mLattice = LRL_Cell::LatSymMatG6(lattice, cell);
   MatG6 m66;
   Matrix_3x3 m33;
   G6 redVec;
   // Dec 2026: was Niggli::Reduce(..., m66, redVec, 0.0), whose matrix did not
   // include MKnorm's sign changes and whose delta of 0 cannot see ties.
   // ReduceWithTransforms gives the KrivyGruber cell and a matching matrix;
   // 1.0E-5 is the tolerance KrivyGruberG6 uses in the overload above.
   const bool b = Niggli::ReduceWithTransforms(mLattice * G6(cell), m66, m33, redVec, 1.0E-5);
   if (!b) {
      std::cout << "; Warning: Niggli reduction hit its cycle limit; returning the last cell" << std::endl;
   }
   mat = m66 * mLattice;
   return LRL_Cell(redVec);
}

LRL_Cell LatticeConverter::DeloneReduceCell(const std::string& lattice, const LRL_Cell& cell) {
   const G6 g6 = G6(cell);
   const MatG6 mLattice = LRL_Cell::LatSymMatG6(lattice, cell);
   MatS6 m66;
   S6 redVec;
   const bool b = Delone::Reduce(S6(mLattice * g6), redVec);
   if (!b) {
      std::cout << "; Warning: Delone reduction hit its cycle limit; returning the last cell" << std::endl;
   }
   return LRL_Cell(redVec);
}

LRL_Cell LatticeConverter::SellingReduceCell(const std::string& lattice, const LRL_Cell& cell) {
   const MatG6 mLattice = LRL_Cell::LatSymMatG6(lattice, cell);
   MatS6 m66;
   S6 redVec;

   const bool b = Selling::Reduce(S6(mLattice * G6(cell)), redVec);
   if (!b) {
      std::cout << "; Warning: Selling reduction hit its cycle limit; returning the last cell" << std::endl;
   }
   return LRL_Cell(redVec);
}

LRL_Cell LatticeConverter::SellingReduceCell(const std::string& lattice, const LRL_Cell& cell, MatS6& mat) {
   const MatG6 mLattice = LRL_Cell::LatSymMatG6(lattice, cell);
   MatS6 m66;
   S6 redVec;

   const bool b = Selling::Reduce(S6(mLattice * G6(cell)), m66, redVec, 0.0);
   if (!b) {
      std::cout << "; Warning: Selling reduction hit its cycle limit; returning the last cell" << std::endl;
   }
   mat = m66 * mLattice;
   return LRL_Cell(redVec);;
}
