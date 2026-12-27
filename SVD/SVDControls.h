#ifndef SVD_CONTROLS_H
#define SVD_CONTROLS_H

#include "BaseControlVariables.h"
#include "DC.h"
#include "G6.h"
#include "InputHandler.h"
#include "LatticeCell.h"
#include "LRL_Cell.h"
#include "LRL_StringTools.h"
#include "Niggli.h"
#include "rhrand.h"
#include "S6.h"
#include "Selling.h"
#include "svd.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

class SVDControls : public BaseControlVariables {
public:
   static constexpr int DEFAULT_COUNT = 1000;

   friend std::ostream& operator<< (std::ostream& os, const SVDControls& ctrl) {
      os << "; SVDControls" << std::endl;
      os << ";   type " << ctrl.type << std::endl;
      os << ";   random cell count (DC7, DC13) " << ctrl.count << std::endl;
      os << ";   reduce (TYPE S6) " << ctrl.reduce << std::endl;
      os << ";   center " << ((ctrl.center) ? "true" : "false") << std::endl;
      os << ";   random seed " << ctrl.getRandomSeed() << std::endl;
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

   SVDControls() {
      // HELP or ? -- print the help text (HelpSVD.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // TYPE S6 | DC7 | DC13 -- what the rows of the data matrix are
      InputHandler::registerHandler("TYPE", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const std::string v = LRL_StringTools::strToupper(value);
            if (v == "S6" || v == "DC7" || v == "DC13") {
               type = v;
            }
            else {
               std::cout << "; Warning: TYPE must be S6, DC7 or DC13 -- ignoring \"" << value << "\"" << std::endl;
            }
         });

      // COUNT n -- number of random Niggli-reduced cells for TYPE DC7 and DC13
      InputHandler::registerHandler("COUNT", .35,
         [this](BaseControlVariables&, const std::string& value) {
            try {
               const int n = std::stoi(value);
               if (n > 0) {
                  count = n;
               }
               else {
                  std::cout << "; Warning: COUNT must be positive -- ignored" << std::endl;
               }
            }
            catch (...) {
               std::cout << "; Warning: Invalid COUNT value: " << value << " -- ignored" << std::endl;
            }
         });

      // REDUCE NONE | SELLING | NIGGLI -- reduce each input cell before its
      // S6 vector becomes a row (TYPE S6; DC7 and DC13 cells are always
      // Niggli-reduced)
      InputHandler::registerHandler("REDUCE", .35,
         [this](BaseControlVariables&, const std::string& value) {
            const std::string v = LRL_StringTools::strToupper(value);
            if (v == "NONE" || v == "SELLING" || v == "NIGGLI") {
               reduce = v;
            }
            else {
               std::cout << "; Warning: REDUCE must be NONE, SELLING or NIGGLI -- ignoring \"" << value << "\"" << std::endl;
            }
         });

      // CENTER [on/off] -- subtract the mean row before the decomposition
      // (principal component analysis)
      InputHandler::registerHandler("CENTER", .35,
         [this](BaseControlVariables&, const std::string& value) {
            center = IsSwitchOn(value);
         });

      // TEST -- run the self-tests in MAIN_SVD.cpp before processing any input.
      // Same convention as CmdLMP3:
      //   TEST            run all tests
      //   TEST n          add test n to the list of tests to run
      //   TEST n1 n2 ...  add several tests in one line
      //   TEST may be repeated on separate lines; each occurrence adds to the list.
      //   TEST 0          run all tests (clears any accumulated list)
      //   TEST 999        list the tests
      //   Negative or non-numeric values are ignored with a warning.
      InputHandler::registerHandler("TEST", .35,
         [this](BaseControlVariables&, const std::string& value) {
            testMode = true;
            if (value.empty() || LRL_StringTools::strToupper(value) == "TEST") {
               return; // no numbers on this line -- run all, unless other TEST lines add numbers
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

   bool shouldShowHelp() const { return helpRequested; }
   bool shouldRunTests() const { return testMode; }
   const std::string& getType() const { return type; }
   int getCount() const { return count; }
   const std::string& getReduce() const { return reduce; }
   bool shouldCenter() const { return center; }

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
   bool helpRequested = false;
   bool testMode = false;
   std::string type = "S6";
   int count = DEFAULT_COUNT;
   std::string reduce = "NONE";
   bool center = false;
   std::vector<int> testNumbers;
};

// ---------------------------------------------------------------------------
// The program's computations (used by MAIN_SVD.cpp and SVDTests.h)
// ---------------------------------------------------------------------------

typedef std::vector<std::vector<double> > Matrix;

// singular values, largest first, each with its right singular vector
struct SVDResult {
   std::vector<double> values;
   std::vector<std::vector<double> > vectors;
};

inline bool LargerSingularValue(const std::pair<double, std::vector<double> >& p1,
   const std::pair<double, std::vector<double> >& p2) {
   return p1.first > p2.first;
}

inline SVDResult ComputeSVD(const Matrix& data) {
   Matrix a(data);   // svdcmp overwrites its input
   Matrix v;
   std::vector<double> w(a[0].size());
   svdcmp(a, w, v);

   std::vector<std::pair<double, std::vector<double> > > pairs;
   for (size_t i = 0; i < w.size(); ++i) {
      std::vector<double> column;
      for (size_t k = 0; k < v.size(); ++k) column.push_back(v[k][i]);
      pairs.push_back(std::make_pair(w[i], column));
   }
   std::stable_sort(pairs.begin(), pairs.end(), LargerSingularValue);

   SVDResult result;
   for (size_t i = 0; i < pairs.size(); ++i) {
      result.values.push_back(pairs[i].first);
      result.vectors.push_back(pairs[i].second);
   }
   return result;
}

inline void OutputSVD(const SVDResult& r) {
   std::cout << std::endl;
   for (size_t i = 0; i < r.values.size(); ++i) {
      std::cout << "singular value " << std::setw(12) << std::right << r.values[i] << "    vector  ";
      for (size_t k = 0; k < r.vectors[i].size(); ++k) {
         std::cout << " " << std::setw(10) << r.vectors[i][k];
      }
      std::cout << std::endl;
   }
   std::cout << std::endl;
}

// a copy of the settings, built once from the const controls
struct SVDSettings {
   std::string type;
   int count;
   std::string reduce;
   bool center;

   explicit SVDSettings(const SVDControls& controls)
      : type(controls.getType())
      , count(controls.getCount())
      , reduce(controls.getReduce())
      , center(controls.shouldCenter())
   {
   }
};

// REDUCE NONE | SELLING | NIGGLI applied to a primitive cell
inline S6 ReduceCell(const G6& primitive, const std::string& reduce) {
   if (reduce == "SELLING") {
      S6 out;
      Selling::Reduce(S6(primitive), out);
      return out;
   }
   if (reduce == "NIGGLI") {
      G6 out;
      Niggli::Reduce(primitive, out);
      return S6(out);
   }
   return S6(primitive);
}

inline Matrix RowsFromInputCells(const std::vector<LatticeCell>& inputList, const std::string& reduce,
   const bool echo) {
   Matrix a;
   for (size_t n = 0; n < inputList.size(); ++n) {
      const S6 s = ReduceCell(inputList[n].toPrimitive(), reduce);
      if (echo) std::cout << "S6 from input cell " << s << std::endl;
      a.push_back(s.GetVector());
   }
   return a;
}

inline std::vector<double> ColumnMeans(const Matrix& a) {
   std::vector<double> mean(a[0].size(), 0.0);
   for (size_t i = 0; i < a.size(); ++i) {
      for (size_t j = 0; j < mean.size(); ++j) mean[j] += a[i][j];
   }
   for (size_t j = 0; j < mean.size(); ++j) mean[j] /= static_cast<double>(a.size());
   return mean;
}

// subtract the mean row from every row (CENTER)
inline Matrix CenterRows(const Matrix& a) {
   const std::vector<double> mean = ColumnMeans(a);
   Matrix out(a);
   for (size_t i = 0; i < out.size(); ++i) {
      for (size_t j = 0; j < mean.size(); ++j) out[i][j] -= mean[j];
   }
   return out;
}

inline void OutputMean(const Matrix& a) {
   const std::vector<double> mean = ColumnMeans(a);
   std::cout << "; mean row subtracted (CENTER)";
   for (size_t j = 0; j < mean.size(); ++j) std::cout << " " << mean[j];
   std::cout << std::endl;
}

inline Matrix RowsFromRandomCells(const std::string& type, const int count) {
   Matrix a;
   for (int i = 0; i < count; ++i) {
      G6 gout;
      Niggli::Reduce(G6::rand(), gout);
      std::vector<double> d;
      if (type == "DC7") {
         d = DC(LRL_Cell(gout)).GetDC7Vector();
      }
      else {
         d = DC::G6_to_V13(gout);
         d.resize(13);
      }
      a.push_back(d);
   }
   std::cout << "; " << count << " random Niggli-reduced cells as " << type
      << " vectors of length " << a[0].size() << std::endl;
   return a;
}

#endif // SVD_CONTROLS_H
