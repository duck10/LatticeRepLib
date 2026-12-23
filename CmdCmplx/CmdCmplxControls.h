#ifndef CMD_CMPLX_CONTROLS_H
#define CMD_CMPLX_CONTROLS_H

#include "BaseControlVariables.h"
#include "G6.h"
#include "InputHandler.h"
#include "LRL_Cell.h"
#include "LRL_StringTools.h"
#include "S6.h"

#include <cmath>
#include <complex>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

class CmdCmplxControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const CmdCmplxControls& ctrl) {
      os << "; CmdCmplxControls" << std::endl;
      os << ";   show controls " << ((ctrl.showControls) ? "true" : "false") << std::endl;
      os << ";   webRun " << ((ctrl.webRun) ? "true" : "false") << std::endl;
      os << ";   VECTOR inputs " << ctrl.vectors.size() << std::endl;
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

   CmdCmplxControls() {
      // HELP or ? -- print the help text (HelpCmdCmplx.h) and exit.
      InputHandler::registerHandler("HELP", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", .35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // VECTOR s1 s2 s3 s4 s5 s6 -- an S6 vector kept as given, even when it is
      // not a valid lattice. (Ordinary S6 input is checked by InputHandler and
      // invalid vectors are discarded.)
      InputHandler::registerHandler("VECTOR", .35,
         [this](BaseControlVariables&, const std::string& value) {
            std::istringstream iss(value);
            std::vector<double> numbers;
            std::string token;
            while (iss >> token) {
               try {
                  numbers.push_back(std::stod(token));
               }
               catch (...) {
                  std::cout << "; Warning: VECTOR value is not a number: " << token
                     << " -- line ignored" << std::endl;
                  return;
               }
            }
            if (numbers.size() != 6) {
               std::cout << "; Warning: VECTOR needs 6 numbers, got " << numbers.size()
                  << " -- line ignored" << std::endl;
               return;
            }
            vectors.emplace_back(S6(numbers[0], numbers[1], numbers[2], numbers[3], numbers[4], numbers[5]));
         });

      // TEST -- run the self-tests in CmdCmplx.cpp before processing any input.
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

   // S6 vectors entered with the VECTOR keyword, in input order
   const std::vector<S6>& getVectors() const { return vectors; }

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
   std::vector<S6> vectors;
   std::vector<int> testNumbers;
};

// ---------------------------------------------------------------------------
// The program's computations (used by CmdCmplx.cpp and CmdCmplxTests.h)
// ---------------------------------------------------------------------------

const double pi = 4.0 * std::atan(1.0);

// edges a, b, c and angles alpha, beta, gamma (degrees), all complex
struct ComplexCell {
   std::complex<double> length[3];
   std::complex<double> angle[3];
};

inline ComplexCell MakeComplexCell(const S6& s) {
   const double asq = -(s[3] + s[2] + s[1]);
   const double bsq = -(s[4] + s[2] + s[0]);
   const double csq = -(s[5] + s[1] + s[0]);
   const std::complex<double> a = std::sqrt(std::complex<double>(asq, 0.0));
   const std::complex<double> b = std::sqrt(std::complex<double>(bsq, 0.0));
   const std::complex<double> c = std::sqrt(std::complex<double>(csq, 0.0));

   // convention: an angle involving a zero-length edge is reported as 90 degrees
   std::complex<double> cosal = (b == 0.0 || c == 0.0) ? 0.0 : s[0] / (b * c);
   std::complex<double> cosbe = (a == 0.0 || c == 0.0) ? 0.0 : s[1] / (a * c);
   std::complex<double> cosga = (a == 0.0 || b == 0.0) ? 0.0 : s[2] / (a * b);

   ComplexCell cell;
   cell.length[0] = a;
   cell.length[1] = b;
   cell.length[2] = c;
   cell.angle[0] = std::acos(cosal) * 180.0 / pi;
   cell.angle[1] = std::acos(cosbe) * 180.0 / pi;
   cell.angle[2] = std::acos(cosga) * 180.0 / pi;
   return cell;
}

// values that would print as 0.0000 are written without a sign
inline double CleanForPrint(const double x) {
   return (std::abs(x) < 5.0E-5) ? 0.0 : x;
}

// 14.1421, 14.1421i, or 90.0000-12.3456i
inline std::string FormatComplex(const std::complex<double>& z) {
   const double re = CleanForPrint(z.real());
   const double im = CleanForPrint(z.imag());
   std::ostringstream os;
   os << std::fixed << std::setprecision(4);
   if (im == 0.0) {
      os << re;
   }
   else if (re == 0.0) {
      os << im << "i";
   }
   else {
      os << re << ((im < 0.0) ? "-" : "+") << std::abs(im) << "i";
   }
   return os.str();
}

inline bool IsValidLattice(const S6& s) {
   return LRL_Cell(s).IsValid();
}

inline void OutputComplexCell(const S6& s) {
   const ComplexCell cell = MakeComplexCell(s);
   std::cout << "S6    " << s << ((IsValidLattice(s)) ? "  (valid lattice)" : "  (not a valid lattice)") << std::endl;
   std::cout << "cell ";
   for (size_t i = 0; i < 3; ++i) std::cout << " " << std::setw(12) << FormatComplex(cell.length[i]);
   std::cout << "  ";
   for (size_t i = 0; i < 3; ++i) std::cout << " " << std::setw(12) << FormatComplex(cell.angle[i]);
   std::cout << std::endl;
   std::cout << "G6    " << G6(s) << std::endl << std::endl;
}

#endif // CMD_CMPLX_CONTROLS_H