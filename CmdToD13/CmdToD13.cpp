
#include <iostream>

#include "CmdToD13Controls.h"
#include "CmdToD13Tests.h"
#include "CS6Dist.h"
#include "CS6Dist.cpp"
#include "D13.h"
#include "HelpCmdToD13.h"
#include "LRL_MinMaxTools.h"
#include "LRL_ToString.h"
#include "LRL_Vector3.h"
#include "MatD13.h"
#include "Niggli.h"
#include "PairReporter.h"
#include "ProgramSetup.h"
#include "S6.h"
#include "Selling.h"
#include "TNear.h"

#include <stdexcept>
#include <vector>

// Dec 2026: the functions from here down to main (CompressMatD13 through
// FollowerStyleTest, and the store global) are experimental code kept for
// reference. Nothing calls them now: the only call was the loop that is
// commented out in the old main, kept below main.

size_t inputPoint = 0;

//http://www.cplusplus.com/forum/general/55651/  // REFERENCE FOR VECTOR FOR CLASSES

std::string CompressMatD13(const MatD13& m) {
   std::string s;
   s.resize(13 * 13);
   for (size_t i = 0; i < 13 * 13; ++i) s[i] = (m[i] == 0) ? '0' : '1';
   return s;
}

inline size_t Index2(const size_t i1, const size_t i2) {
   const size_t index = i1 + 13 * i2;
   return index;
}

void PrintMatD13(const MatD13& m) {
   const std::vector<double> v = m.GetVector();
   for (size_t t = 0; t < 13 * 13; t+=13) {
      for (size_t i = 0; i < 13; ++i) {
         std::cout << v[i + t] << " ";
      }
      std::cout << std::endl;
   }
   std::cout << std::endl;
}

MatD13 Differences_To_Matrix13(const D13& d1, const D13& d2) {
   CNearTree<double> tree(d2.GetVector());
   MatD13 m;
   m.zeros();
   m[0] = 0;
   std::vector<double> v(d1.GetVector());
   for (size_t i = 0; i < 13; ++i) {
      if (v[i] > 1.0E-4) {
         const auto it = tree.NearestNeighbor(DBL_MAX, v[i]);
         const long n = it.get_position();
         if (it == tree.end()) {
            [[maybe_unused]] const int i19191 = 19191;
            m[Index2(i, i)] = 0;
         }
         else {
            const double diff = abs(v[i] - tree[n]);
            if (diff < 1000.) {
               const size_t i1 = Index2(i, n);
               const size_t i2 = Index2(n, i);
               m[i1] = 1;
               m[i2] = 1;
            }
            // Unused experimental code. This branch is reached only when
            // |v[i] - tree[n]| >= 1000, so v[i] == tree[n] could never hold.
            // The assignment is kept as it was written.
            else if ((v[i] = tree[n]) != 0.0) {
               m[Index2(i, i)] = 1;
            }
            else { // zeros are indeterminant
               m[Index2(i, i)] = -15;
            }
         }

      }
      else { // zeros are indeterminant
         m[Index2(i, i)] = 0;
      }
   }
   //PrintMatD13(m);
   return m;
}


std::pair<double,D13> MeasureD13(const S6& snew, const S6& sendPt, const D13& dendPt) {
   static const std::vector<MatS6> reflectionMatrices = MatS6::GetReflections();
   double minDist = DBL_MAX;
   D13 minD13;

   //D13 revisedEndPt = (dendPt.IsValid()) ? dendPt : D13(sendPt);
   D13 revisedEndPt(sendPt);
   for (size_t i = 0; i < 1; ++i) {
      //std::cout << " in MeasureD31 i = " << i;
      const D13 dnew(reflectionMatrices[i] * snew);
      const double dist = (dnew - revisedEndPt).Norm();
      if (dist < minDist) {
         minDist = dist;
         minD13 = dnew;
      }
      //std::cout << " in MeasureD13 i, dist, minDist " << i << " " << dist << "  " << minDist << std::endl;
   };
   return std::make_pair(minDist, minD13);
}

StoreResults<std::string, std::string > store(5);

void Cycle(const S6& s1, const S6& s2, const size_t steps) {
   const D13 endpt(s2);
   [[maybe_unused]] const double diff = (s1 - s2).Norm();
   for (size_t i = 0; i <= steps; ++i) {
      const S6 snew = (double(steps - i) * s1 + double(i)*s2) / double(steps);
      //if (i % 100 == 0) {
      if (i > 28300 && i < 28500 /*&& inputPoint == 5*/) {
         std::cout << "in Cycle, step i = " << i << "  of " << steps <<std::endl;
         std::cout << "\t s " << s1   << " s1" << std::endl;
         std::cout << "\t s " << s2   << " s2 " <<std::endl;
         std::cout << "\t s " << snew << " snew" << std::endl;
         std::cout << "cycles " << Niggli::GetCycles() << std::endl << std::endl;
      }
      const std::pair<double, D13>  dist1 = MeasureD13(snew, s2, D13()/*endpt*/);

      const D13 start = D13(snew);
      const MatD13 m = Differences_To_Matrix13(start, endpt);
      const std::string s1 = LRL_ToString(start);
      const std::string s2 = LRL_ToString(endpt);
      const std::string s3;
      store.Store(CompressMatD13(m), s1 + "  " + s2);
   }
   //store.ShowResults();
}

void FollowerStyleTest(const S6& s1, const S6& s2, const size_t cycles) {
   if ( (s1-s2).Norm() > 1.0E-2) 
      Cycle(s1, s2, cycles);
   else {
      std::cout << "skipping duplicate cells " << std::endl;
      std::cout << s1 << std::endl;
      std::cout << s2 << std::endl;
   }
}

int main(int argc, char* argv[]) {
   std::cout << "; To DC13" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      CmdToD13Controls controls;
      const BasicProgramInput<CmdToD13Controls> dc_setup(argc, argv, "CmdToD13", controls);

      if (controls.shouldShowHelp()) {
         ShowCmdToD13Help();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         CmdToD13Tests::RunCmdToD13Tests(controls);
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      for (const auto& input : dc_setup.getInputList()) {
         std::cout << "DC13 " << D13(input.getCell()) << std::endl;
      }

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}

// The old main, kept for reference (Dec 2026). It used LRL_ReadLatticeData;
// cell1 was read here only for the FollowerStyleTest loop.
// int main()
// {
//    std::cout << "; To DC13\n";
//    const std::vector<LRL_ReadLatticeData> inputList = LRL_ReadLatticeData().ReadLatticeData();
//    LRL_Cell cell1 = inputList[0].GetCell();
//    //LRL_Cell cell2;
//    //for (inputPoint = 1; inputPoint < inputList.size(); ++inputPoint) {
//    //   std::cout << inputPoint << std::endl;
//    //   cell2 = inputList[inputPoint].GetCell();
//    //   std::cout << "call FollowerStyleTest, inputPoint = " << inputPoint << std::endl;
//    //   FollowerStyleTest(cell1, cell2, 100000);
//    //   cell1 = cell2;
//    //   //const D13 d13(inputList[i].GetStrCell());
//    //   //std::cout << "D13 " << LRL_ToString(d13.GetVector()) << std::endl;
//    //   //std::cout << " " << LRL_ToString(d13.GetStringIndices()) << std::endl;
//    //   //std::cout << "NORM " << d13.Norm() << std::endl;
//    //}
//    //store.ShowResults();
//    //std::cout << "store: unique keys = " << store.size() << std::endl;
//    for (size_t i = 0; i < inputList.size(); ++i) {
//       std::cout << "DC13 " << D13(inputList[i].GetCell()) << std::endl;
//    }
// }
