#ifndef BGAOL_H
#define BGAOL_H

// Bgaol.h -- C++ translation of BGAOL (Bravais General Analysis of Lattices,
// "the program formerly known as ITERATE"), Fortran version of 2026,
// L. C. Andrews and H. J. Bernstein.
//
// This is a faithful, routine-by-routine translation of BGAOL.FOR and the
// files it includes (MKREFL.FOR, near6.for, E3TOG6.FOR, MKGAOL.FOR, NEAR.FOR).
// Routine names follow the Fortran so the two can be compared side by side.
// Arithmetic is written in the same order as the Fortran, and Fortran's
// single precision literals (for example the 0.1 and 0.05 in MKGAOL) are kept
// as float literals, so that results agree with the gfortran build.  Output
// reproduces gfortran's formatted and list-directed output byte for byte.
//
// Indexing convention: a Fortran 1-based subscript k is written [k - 1];
// a column-major element A(i,j) with leading dimension n is written
// [(i - 1) + n * (j - 1)].
//
// Not translated: code reachable only when the hard-wired DEBUGD flag is true
// (BoundaryDistances, FillPrjList, MakePerpList and the debug prints), the
// projector self-checks in BLDPRJ (they test constant data), and routines
// that are never called (INSPHR, NextIndex, v2Cart, INVER, BDCOORD, ...).
//
// Copyright 1996, 2026, L. C. Andrews and H. J. Bernstein.
// You may redistribute this program under the terms of the GPL, or the
// functions and subroutines of this program as an API under the terms of
// the LGPL (see BGAOL/gpl.txt and BGAOL/lgpl.txt).

#include <cfloat>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <istream>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace Bgaol {

const int MAXPRJ = 42;
const int NVMAX = 20000;
const int MXTREE = 11 * NVMAX;

// Thrown for a Fortran STOP statement.
class StopException : public std::runtime_error {
public:
   StopException() : std::runtime_error("STOP") {}
};

// Thrown for a Fortran run-time input error (bad list-directed value,
// end of file on a READ without END=).
class InputError : public std::runtime_error {
public:
   explicit InputError(const std::string& s) : std::runtime_error(s) {}
};

//=============================================================================
// Numeric helpers with gfortran semantics
//=============================================================================

// gfortran MIN/MAX: mvar = a; if (b < mvar || isnan(mvar)) mvar = b
inline double FMin(const double a, const double b) {
   double r = a;
   if (b < r || std::isnan(r)) r = b;
   return r;
}

inline double FMax(const double a, const double b) {
   double r = a;
   if (b > r || std::isnan(r)) r = b;
   return r;
}

// INT() of a real, as done by cvttsd2si: out-of-range and NaN give INT_MIN
inline int FortranInt(const double x) {
   if (std::isnan(x) || x >= 2147483648.0 || x <= -2147483649.0) return INT_MIN;
   return static_cast<int>(x);
}

// real**integer, as libgcc __powidf2 (used by gfortran for x**n)
inline double PowI(double x, const int m) {
   unsigned int n = (m < 0) ? 0u - static_cast<unsigned int>(m) : static_cast<unsigned int>(m);
   double y = (n % 2u != 0u) ? x : 1.0;
   while ((n >>= 1) != 0u) {
      x = x * x;
      if (n % 2u != 0u) y = y * x;
   }
   return (m < 0) ? 1.0 / y : y;
}

// DSIGN(a,b)
inline double Dsign(const double a, const double b) {
   return std::signbit(b) ? -std::fabs(a) : std::fabs(a);
}

//=============================================================================
// Fortran edit descriptors (gfortran output conventions)
//=============================================================================

inline std::string Blanks(const int n) {
   return (n > 0) ? std::string(static_cast<size_t>(n), ' ') : std::string();
}

inline std::string Stars(const int w) {
   return (w > 0) ? std::string(static_cast<size_t>(w), '*') : std::string();
}

inline std::string RightJustify(const std::string& s, const int w) {
   if (static_cast<int>(s.size()) > w) return Stars(w);
   return Blanks(w - static_cast<int>(s.size())) + s;
}

// NaN and Infinity as gfortran writes them in an F, E or G field
inline std::string NonFinite(const double x, const int w) {
   if (std::isnan(x)) return RightJustify("NaN", w);
   if (x > 0.0) {
      if (w >= 8) return RightJustify("Infinity", w);
      return RightJustify("Inf", w);
   }
   if (w >= 9) return RightJustify("-Infinity", w);
   return RightJustify("-Inf", w);
}

// Aw
inline std::string FmtA(const std::string& s, const int w) {
   if (static_cast<int>(s.size()) >= w) return s.substr(0, static_cast<size_t>(w));
   return Blanks(w - static_cast<int>(s.size())) + s;
}

// Iw
inline std::string FmtI(const long long n, const int w) {
   return RightJustify(std::to_string(n), w);
}

// Fw.d
inline std::string FmtF(const double x, const int w, const int d) {
   if (!std::isfinite(x)) return NonFinite(x, w);
   char buf[512];
   if (d == 0) {
      std::snprintf(buf, sizeof buf, "%#.0f", x);
   }
   else {
      std::snprintf(buf, sizeof buf, "%.*f", d, x);
   }
   std::string s(buf);
   if (static_cast<int>(s.size()) > w) {
      if (s.compare(0, 2, "0.") == 0) s = s.substr(1);
      else if (s.compare(0, 3, "-0.") == 0) s = "-" + s.substr(2);
   }
   return RightJustify(s, w);
}

// Exponent field: E+dd for |e| <= 99, otherwise +ddd (Ew.d with no Ee)
inline std::string ExponentField(const int e, const int digits, const bool withLetter) {
   const int ae = (e < 0) ? -e : e;
   std::string num = std::to_string(ae);
   while (static_cast<int>(num.size()) < digits) num = "0" + num;
   const std::string sign = (e < 0) ? "-" : "+";
   if (withLetter) return "E" + sign + num;
   return sign + num;
}

// Ew.d (scale factor 0): 0.dddE+xx
inline std::string FmtE(const double x, const int w, const int d) {
   if (!std::isfinite(x)) return NonFinite(x, w);
   const std::string sign = std::signbit(x) ? "-" : "";
   std::string digits;
   int expo = 0;
   if (x == 0.0) {
      digits = std::string(static_cast<size_t>(d), '0');
      expo = 0;
   }
   else {
      char buf[512];
      std::snprintf(buf, sizeof buf, "%.*e", d - 1, std::fabs(x));
      const std::string s(buf);
      const size_t epos = s.find('e');
      digits = s.substr(0, 1);
      if (d > 1) digits += s.substr(2, epos - 2);
      expo = std::atoi(s.c_str() + epos + 1) + 1;
   }
   std::string ef;
   const int ae = (expo < 0) ? -expo : expo;
   if (ae <= 99) ef = ExponentField(expo, 2, true);
   else if (ae <= 999) ef = ExponentField(expo, 3, false);
   else return Stars(w);
   std::string s = sign + "0." + digits + ef;
   if (static_cast<int>(s.size()) > w) s = sign + "." + digits + ef;
   return RightJustify(s, w);
}

// Exponent (base 10) of |x| rounded to d significant digits
inline int RoundedExponent(const double x, const int d) {
   char buf[512];
   std::snprintf(buf, sizeof buf, "%.*e", d - 1, std::fabs(x));
   const std::string s(buf);
   return std::atoi(s.c_str() + s.find('e') + 1);
}

// Gw.d (exponent width defaults to 2, so 4 trailing blanks in F form)
inline std::string FmtG(const double x, const int w, const int d) {
   if (!std::isfinite(x)) return NonFinite(x, w);
   if (x == 0.0) return FmtF(x, w - 4, d - 1) + Blanks(4);
   const int k = RoundedExponent(x, d) + 1;
   if (k >= 0 && k <= d) return FmtF(x, w - 4, d - k) + Blanks(4);
   return FmtE(x, w, d);
}

// List-directed REAL(8): a G25.17-like field with exponent width 3,
// E form written with scale factor 1 (1PE25.16E3)
inline std::string ListReal(const double x) {
   const int w = 25;
   const int d = 17;
   if (!std::isfinite(x)) return NonFinite(x, w);
   if (x == 0.0) return FmtF(x, w - 5, d - 1) + Blanks(5);
   const int k = RoundedExponent(x, d) + 1;
   if (k >= 0 && k <= d) return FmtF(x, w - 5, d - k) + Blanks(5);
   char buf[512];
   std::snprintf(buf, sizeof buf, "%.*e", d - 1, std::fabs(x));
   const std::string s(buf);
   const size_t epos = s.find('e');
   const int expo = std::atoi(s.c_str() + epos + 1);
   const std::string sign = std::signbit(x) ? "-" : "";
   return RightJustify(sign + s.substr(0, epos) + ExponentField(expo, 3, true), w);
}

// Builder for one list-directed output record (WRITE (*,*) ...)
class ListOut {
public:
   ListOut& Ch(const std::string& s) {
      if (m_first) {
         m_s += ' ';
         m_first = false;
      }
      else if (!m_prevChar) {
         m_s += ' ';
      }
      m_s += s;
      m_prevChar = true;
      return *this;
   }
   ListOut& Ch(const char c) {
      return Ch(std::string(1, c));
   }
   ListOut& In(const long long n) {
      Separator();
      m_s += FmtI(n, 11);
      m_prevChar = false;
      return *this;
   }
   ListOut& Re(const double x) {
      Separator();
      m_s += ListReal(x);
      m_prevChar = false;
      return *this;
   }
   const std::string& Str() const { return m_s; }

private:
   void Separator() {
      m_s += ' ';
      m_first = false;
   }
   std::string m_s;
   bool m_first = true;
   bool m_prevChar = false;
};

// Standard output as a Fortran unit: records, plus text pending from
// non-advancing writes such as WRITE (*,"(a,$)") ...
class FortranOutput {
public:
   explicit FortranOutput(std::ostream& os) : m_os(os) {}

   void Record(const std::string& s) {
      m_os << m_pending << s << std::endl;
      m_pending.clear();
   }
   void Record(const ListOut& lo) {
      Record(lo.Str());
   }
   void NonAdvance(const std::string& s) {
      m_pending += s;
   }
   // At program end, gfortran writes pending text without a newline
   void Finish() {
      if (!m_pending.empty()) {
         m_os << m_pending;
         m_os.flush();
         m_pending.clear();
      }
   }

private:
   std::ostream& m_os;
   std::string m_pending;
};

//=============================================================================
// Fortran input on standard input
//=============================================================================

enum class ReadStatus { Ok, End };

class FortranInput {
public:
   explicit FortranInput(std::istream& is) : m_is(is) {}

   // READ (*,"(Aw)") line : the record, blank padded or truncated to w
   ReadStatus ReadA(const int w, std::string& out) {
      std::string rec;
      if (!NextRecord(rec)) return ReadStatus::End;
      if (static_cast<int>(rec.size()) >= w) out = rec.substr(0, static_cast<size_t>(w));
      else out = rec + Blanks(w - static_cast<int>(rec.size()));
      return ReadStatus::Ok;
   }

   // READ (*,*) with an empty list: skips one record
   ReadStatus Skip() {
      std::string rec;
      if (!NextRecord(rec)) return ReadStatus::End;
      return ReadStatus::Ok;
   }

   // READ (*,*) v(1..n) for REAL(8) items, list-directed
   ReadStatus ReadReals(double* v, const int n) {
      std::string rec;
      if (!NextRecord(rec)) return ReadStatus::End;
      size_t pos = 0;
      int item = 0;
      bool lastWasComma = true;
      while (item < n) {
         while (pos < rec.size() && (rec[pos] == ' ' || rec[pos] == '\t')) ++pos;
         if (pos >= rec.size()) {
            if (!NextRecord(rec)) return ReadStatus::End;
            pos = 0;
            continue;
         }
         const char c = rec[pos];
         if (c == ',') {
            if (lastWasComma) ++item;   // null value: item unchanged
            lastWasComma = true;
            ++pos;
            continue;
         }
         if (c == '/') return ReadStatus::Ok;
         size_t end = pos;
         while (end < rec.size() && rec[end] != ' ' && rec[end] != '\t'
            && rec[end] != ',' && rec[end] != '/') {
            ++end;
         }
         std::string token = rec.substr(pos, end - pos);
         pos = end;
         lastWasComma = false;
         int repeat = 1;
         const size_t star = token.find('*');
         if (star != std::string::npos) {
            const std::string count = token.substr(0, star);
            if (count.empty() || count.find_first_not_of("0123456789") != std::string::npos) {
               throw InputError("Bad real number in item " + std::to_string(item + 1) + " of list input");
            }
            repeat = std::atoi(count.c_str());
            token = token.substr(star + 1);
            if (repeat <= 0) {
               throw InputError("Zero repeat count in item " + std::to_string(item + 1) + " of list input");
            }
         }
         if (token.empty()) {   // r* : r null values
            item += repeat;
            continue;
         }
         double value = 0.0;
         if (!ParseReal(token, value)) {
            throw InputError("Bad real number in item " + std::to_string(item + 1) + " of list input");
         }
         for (int r = 0; r < repeat && item < n; ++r) {
            v[item] = value;
            ++item;
         }
      }
      return ReadStatus::Ok;
   }

private:
   bool NextRecord(std::string& rec) {
      if (!std::getline(m_is, rec)) return false;
      if (!rec.empty() && rec[rec.size() - 1] == '\r') rec.erase(rec.size() - 1);
      return true;
   }

   static bool IsDigit(const char c) { return c >= '0' && c <= '9'; }

   static std::string Upper(const std::string& s) {
      std::string u(s);
      for (size_t i = 0; i < u.size(); ++i) {
         if (u[i] >= 'a' && u[i] <= 'z') u[i] = static_cast<char>(u[i] - 'a' + 'A');
      }
      return u;
   }

   // Fortran real constant syntax: [s] (d[.[d]] | .d) [(E|D|Q)[s]d | s d]
   static bool ParseReal(const std::string& token, double& value) {
      const std::string u = Upper(token);
      size_t p = 0;
      std::string sign;
      if (p < u.size() && (u[p] == '+' || u[p] == '-')) {
         sign = u.substr(p, 1);
         ++p;
      }
      const std::string rest = u.substr(p);
      if (rest == "INF" || rest == "INFINITY") {
         value = (sign == "-") ? -HUGE_VAL : HUGE_VAL;
         return true;
      }
      if (rest.compare(0, 3, "NAN") == 0 && (rest.size() == 3 || rest[3] == '(')) {
         value = std::nan("");
         return true;
      }
      std::string mant;
      bool anyDigit = false;
      while (p < u.size() && IsDigit(u[p])) {
         mant += u[p];
         ++p;
         anyDigit = true;
      }
      if (p < u.size() && u[p] == '.') {
         mant += '.';
         ++p;
         while (p < u.size() && IsDigit(u[p])) {
            mant += u[p];
            ++p;
            anyDigit = true;
         }
      }
      if (!anyDigit) return false;
      std::string expo;
      if (p < u.size()) {
         if (u[p] == 'E' || u[p] == 'D' || u[p] == 'Q') ++p;
         else if (u[p] != '+' && u[p] != '-') return false;
         if (p < u.size() && (u[p] == '+' || u[p] == '-')) {
            expo += u[p];
            ++p;
         }
         bool anyExpDigit = false;
         while (p < u.size() && IsDigit(u[p])) {
            expo += u[p];
            ++p;
            anyExpDigit = true;
         }
         if (!anyExpDigit || p != u.size()) return false;
      }
      std::string text = sign + mant;
      if (!expo.empty()) text += "e" + expo;
      value = std::strtod(text.c_str(), nullptr);
      return true;
   }

   std::istream& m_is;
};

//=============================================================================
// Data tables, extracted mechanically from the Fortran DATA statements
//=============================================================================

struct ProjectorTables {
   const int* projct;           // projct(36,42), integer projectors
   const int* ngtype;           // International Tables number, sign = +++/---
   const char* const* lattyp;   // Bravais lattice symbol
   const double* pjnorm;        // normalizing divisor of each projector
};

// BLDPRJ
inline ProjectorTables GetProjectorTables() {
   static const int projct[1512] = {
      // 1
      1, 1, 1, 0, 0, 0,
      1, 1, 1, 0, 0, 0,
      1, 1, 1, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      // 2
      9, 9, 9, -6, -6, -6,
      9, 9, 9, -6, -6, -6,
      9, 9, 9, -6, -6, -6,
      -6, -6, -6, 4, 4, 4,
      -6, -6, -6, 4, 4, 4,
      -6, -6, -6, 4, 4, 4,
      // 3
      1, 1, 1, 1, 1, 1,
      1, 1, 1, 1, 1, 1,
      1, 1, 1, 1, 1, 1,
      1, 1, 1, 1, 1, 1,
      1, 1, 1, 1, 1, 1,
      1, 1, 1, 1, 1, 1,
      // 4
      1, 1, 0, 0, 0, 0,
      1, 1, 0, 0, 0, 0,
      0, 0, 2, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      // 5
      2, 0, 0, 0, 0, 0,
      0, 1, 1, 0, 0, 0,
      0, 1, 1, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      // 6
      1, 1, 0, -1, -1, 0,
      1, 1, 0, -1, -1, 0,
      0, 0, 4, 0, 0, 0,
      -1, -1, 0, 1, 1, 0,
      -1, -1, 0, 1, 1, 0,
      0, 0, 0, 0, 0, 0,
      // 7
      6, 6, 6, -4, -4, -4,
      6, 6, 6, -4, -4, -4,
      6, 6, 6, -4, -4, -4,
      -4, -4, -4, 7, 7, -6,
      -4, -4, -4, 7, 7, -6,
      -4, -4, -4, -6, -6, 20,
      // 8
      6, 6, 6, -4, -4, -4,
      6, 6, 6, -4, -4, -4,
      6, 6, 6, -4, -4, -4,
      -4, -4, -4, 20, -6, -6,
      -4, -4, -4, -6, 7, 7,
      -4, -4, -4, -6, 7, 7,
      // 9
      8, 0, 0, 4, 8, 8,
      0, 13, 13, 0, 0, 0,
      0, 13, 13, 0, 0, 0,
      4, 0, 0, 2, 4, 4,
      8, 0, 0, 4, 8, 8,
      8, 0, 0, 4, 8, 8,
      // 10
      1, 1, 0, 0, 0, -1,
      1, 1, 0, 0, 0, -1,
      0, 0, 3, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      -1, -1, 0, 0, 0, 1,
      // 11
      3, 0, 0, 0, 0, 0,
      0, 1, 1, -1, 0, 0,
      0, 1, 1, -1, 0, 0,
      0, -1, -1, 1, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      // 12
      1, 1, 0, 1, 1, 1,
      1, 1, 0, 1, 1, 1,
      0, 0, 5, 0, 0, 0,
      1, 1, 0, 1, 1, 1,
      1, 1, 0, 1, 1, 1,
      1, 1, 0, 1, 1, 1,
      // 13
      1, 1, 1, 0, 0, 0,
      1, 1, 1, 0, 0, 0,
      1, 1, 1, 0, 0, 0,
      0, 0, 0, 1, 1, 1,
      0, 0, 0, 1, 1, 1,
      0, 0, 0, 1, 1, 1,
      // 14
      1, 1, 1, 0, 0, 0,
      1, 1, 1, 0, 0, 0,
      1, 1, 1, 0, 0, 0,
      0, 0, 0, 1, 1, 1,
      0, 0, 0, 1, 1, 1,
      0, 0, 0, 1, 1, 1,
      // 15
      27, 3, 3, 6, -18, -18,
      3, 18, 18, -17, -2, -2,
      3, 18, 18, -17, -2, -2,
      6, -17, -17, 19, -4, -4,
      -18, -2, -2, -4, 12, 12,
      -18, -2, -2, -4, 12, 12,
      // 16
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      // 17
      1, 0, 0, 0, -1, 0,
      0, 2, 0, 0, 0, 0,
      0, 0, 2, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      -1, 0, 0, 0, 1, 0,
      0, 0, 0, 0, 0, 0,
      // 18
      1, 0, 0, 0, 0, -1,
      0, 2, 0, 0, 0, 0,
      0, 0, 2, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      -1, 0, 0, 0, 0, 1,
      // 19
      1, 1, 0, 0, 0, 0,
      1, 1, 0, 0, 0, 0,
      0, 0, 2, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 2,
      // 20
      2, 0, 0, 0, 0, 0,
      0, 1, 1, 0, 0, 0,
      0, 1, 1, 0, 0, 0,
      0, 0, 0, 2, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      // 21
      2, 0, 0, 0, 0, 0,
      0, 1, 0, -1, 0, 0,
      0, 0, 2, 0, 0, 0,
      0, -1, 0, 1, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      // 22
      3, 3, 0, -2, -2, -2,
      3, 3, 0, -2, -2, -2,
      0, 0, 10, 0, 0, 0,
      -2, -2, 0, 3, 3, -2,
      -2, -2, 0, 3, 3, -2,
      -2, -2, 0, -2, -2, 8,
      // 23
      4, 0, 0, 2, 4, 4,
      0, 13, 0, 0, 0, 0,
      0, 0, 13, 0, 0, 0,
      2, 0, 0, 1, 2, 2,
      4, 0, 0, 2, 4, 4,
      4, 0, 0, 2, 4, 4,
      // 24
      3, 3, 3, -2, -2, -2,
      3, 3, 3, -2, -2, -2,
      3, 3, 3, -2, -2, -2,
      -2, -2, -2, 10, -3, -3,
      -2, -2, -2, -3, 10, -3,
      -2, -2, -2, -3, -3, 10,
      // 25
      2, 0, 0, 0, 2, 2,
      0, 3, 3, 0, 0, 0,
      0, 3, 3, 0, 0, 0,
      0, 0, 0, 6, 0, 0,
      2, 0, 0, 0, 2, 2,
      2, 0, 0, 0, 2, 2,
      // 26
      1, 0, 0, 0, -1, 0,
      0, 1, 0, -1, 0, 0,
      0, 0, 2, 0, 0, 0,
      0, -1, 0, 1, 0, 0,
      -1, 0, 0, 0, 1, 0,
      0, 0, 0, 0, 0, 0,
      // 27
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 1, 0,
      0, 0, 0, 0, 0, 0,
      // 28
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, 1, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      // 29
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 1,
      // 30
      1, 0, 0, 0, 0, -1,
      0, 2, 0, 0, 0, 0,
      0, 0, 2, 0, 0, 0,
      0, 0, 0, 2, 0, 0,
      0, 0, 0, 0, 0, 0,
      -1, 0, 0, 0, 0, 1,
      // 31
      2, 0, 0, 0, 0, 0,
      0, 1, 0, -1, 0, 0,
      0, 0, 2, 0, 0, 0,
      0, -1, 0, 1, 0, 0,
      0, 0, 0, 0, 2, 0,
      0, 0, 0, 0, 0, 0,
      // 32
      1, 0, 0, 0, -1, 0,
      0, 2, 0, 0, 0, 0,
      0, 0, 2, 0, 0, 0,
      0, 0, 0, 2, 0, 0,
      -1, 0, 0, 0, 1, 0,
      0, 0, 0, 0, 0, 0,
      // 33
      1, 1, 0, 0, 0, 0,
      1, 1, 0, 0, 0, 0,
      0, 0, 2, 0, 0, 0,
      0, 0, 0, 1, 1, 0,
      0, 0, 0, 1, 1, 0,
      0, 0, 0, 0, 0, 2,
      // 34
      1, 1, 0, 0, 0, 0,
      1, 1, 0, 0, 0, 0,
      0, 0, 2, 0, 0, 0,
      0, 0, 0, 1, 1, 0,
      0, 0, 0, 1, 1, 0,
      0, 0, 0, 0, 0, 2,
      // 35
      2, 0, 0, 0, 0, 0,
      0, 1, 1, 0, 0, 0,
      0, 1, 1, 0, 0, 0,
      0, 0, 0, 2, 0, 0,
      0, 0, 0, 0, 1, 1,
      0, 0, 0, 0, 1, 1,
      // 36
      2, 0, 0, 0, 0, 0,
      0, 1, 1, 0, 0, 0,
      0, 1, 1, 0, 0, 0,
      0, 0, 0, 2, 0, 0,
      0, 0, 0, 0, 1, 1,
      0, 0, 0, 0, 1, 1,
      // 37
      5, 0, 0, 0, 5, 0,
      0, 10, 0, 0, 0, 0,
      0, 0, 10, 0, 0, 0,
      0, 0, 0, 2, 0, 4,
      5, 0, 0, 0, 5, 0,
      0, 0, 0, 4, 0, 8,
      // 38
      10, 0, 0, 0, 0, 0,
      0, 5, 0, 5, 0, 0,
      0, 0, 10, 0, 0, 0,
      0, 5, 0, 5, 0, 0,
      0, 0, 0, 0, 2, 4,
      0, 0, 0, 0, 4, 8,
      // 39
      5, 0, 0, 0, 0, 5,
      0, 10, 0, 0, 0, 0,
      0, 0, 10, 0, 0, 0,
      0, 0, 0, 2, 4, 0,
      0, 0, 0, 4, 8, 0,
      5, 0, 0, 0, 0, 5,
      // 40
      11, 1, 0, 1, -9, -4,
      1, 11, 0, -9, 1, -4,
      0, 0, 20, 0, 0, 0,
      1, -9, 0, 11, 1, -4,
      -9, 1, 0, 1, 11, -4,
      -4, -4, 0, -4, -4, 16,
      // 41
      3, 3, 0, -2, -2, -2,
      3, 3, 0, -2, -2, -2,
      0, 0, 10, 0, 0, 0,
      -2, -2, 0, 8, -2, -2,
      -2, -2, 0, -2, 8, -2,
      -2, -2, 0, -2, -2, 8,
      // 42
      1, 0, 0, 0, 1, 1,
      0, 3, 0, 0, 0, 0,
      0, 0, 3, 0, 0, 0,
      0, 0, 0, 3, 0, 0,
      1, 0, 0, 0, 1, 1,
      1, 0, 0, 0, 1, 1,
   };
   static const int ngtype[42] = { -3, -5, 1, -11, -21, -15, -6, -7, 18, -12, -22, 9, 2, -4, -24, -32, -36, -38, -13, -23, -40, -16, 26, -8, 19, -42, -33, -35, -34, -39, -41, -37, 10, -14, 20, -25, 28, 30, 29, -43, -17, 27 };
   static const char* const lattyp[42] = { "cP", "cI", "cF", "tP", "tP", "tI", "tI", "tI", "tI", "hP", "hP", "hR", "hR", "hR", "hR", "oP", "oC", "oC", "oC", "oC", "oC", "oF", "oF", "oI", "oI", "oI", "mP", "mP", "mP", "mC", "mC", "mC", "mC", "mC", "mC", "mC", "mC", "mC", "mC", "mI", "mI", "mI" };
   static const double pjnorm[42] = { 3, 39, 6, 2, 2, 4, 26, 26, 26, 3, 3, 5, 3, 3, 53, 1, 2, 2, 2, 2, 2, 10, 13, 13, 6, 2, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 10, 10, 10, 20, 10, 3 };
   const ProjectorTables t = { projct, ngtype, lattyp, pjnorm };
   return t;
}

// UncenterVector: matrices(36,44)
inline const double* UncenterMatrices() {
   static const double matrices[1584] = {
      // 1
      1.00, 1.00, 1.00, -1.00, 1.00, -1.00,
      1.00, 1.00, 1.00, -1.00, -1.00, 1.00,
      1.00, 1.00, 1.00, 1.00, -1.00, -1.00,
      -2.00, 2.00, -2.00, 0.00, 2.00, 0.00,
      -2.00, -2.00, 2.00, 0.00, 0.00, 2.00,
      2.00, -2.00, -2.00, 2.00, 0.00, 0.00,
      // 2
      1.00, 1.00, 0.00, -0.00, 0.00, -1.00,
      1.00, 0.00, 1.00, 0.00, -1.00, -0.00,
      1.00, 1.00, 1.00, 1.00, 1.00, 1.00,
      2.00, -0.00, -2.00, -1.00, 0.00, 1.00,
      -2.00, 2.00, -0.00, 1.00, -1.00, 0.00,
      -2.00, -0.00, 0.00, -1.00, 1.00, 1.00,
      // 3
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 1.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      // 4
      1.00, 1.00, 0.00, -0.00, 0.00, -1.00,
      1.00, 0.00, 1.00, 0.00, -1.00, -0.00,
      1.00, 1.00, 1.00, 1.00, 1.00, 1.00,
      2.00, -0.00, -2.00, -1.00, 0.00, 1.00,
      -2.00, 2.00, -0.00, 1.00, -1.00, 0.00,
      -2.00, -0.00, 0.00, -1.00, 1.00, 1.00,
      // 5
      1.00, 0.00, 1.00, 0.00, 1.00, 0.00,
      1.00, 1.00, 0.00, 0.00, 0.00, 1.00,
      0.00, 1.00, 1.00, 1.00, 0.00, 0.00,
      0.00, 2.00, 0.00, 1.00, 1.00, 1.00,
      0.00, 0.00, 2.00, 1.00, 1.00, 1.00,
      2.00, 0.00, 0.00, 1.00, 1.00, 1.00,
      // 6
      1.00, 0.00, 1.00, 0.00, 1.00, 0.00,
      0.00, 1.00, 1.00, 1.00, 0.00, 0.00,
      1.00, 1.00, 0.00, 0.00, 0.00, 1.00,
      0.00, 2.00, 0.00, 1.00, 1.00, 1.00,
      2.00, 0.00, 0.00, 1.00, 1.00, 1.00,
      0.00, 0.00, 2.00, 1.00, 1.00, 1.00,
      // 7
      1.00, 0.00, 1.00, 0.00, 1.00, 0.00,
      0.00, 1.00, 1.00, 1.00, 0.00, 0.00,
      1.00, 1.00, 0.00, 0.00, 0.00, 1.00,
      0.00, 2.00, 0.00, 1.00, 1.00, 1.00,
      2.00, 0.00, 0.00, 1.00, 1.00, 1.00,
      0.00, 0.00, 2.00, 1.00, 1.00, 1.00,
      // 8
      1.00, 0.00, 1.00, 0.00, 1.00, 0.00,
      1.00, 1.00, 0.00, 0.00, 0.00, 1.00,
      0.00, 1.00, 1.00, 1.00, 0.00, 0.00,
      0.00, 2.00, 0.00, 1.00, 1.00, 1.00,
      0.00, 0.00, 2.00, 1.00, 1.00, 1.00,
      2.00, 0.00, 0.00, 1.00, 1.00, 1.00,
      // 9
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      1.00, 1.00, 0.00, 0.00, -0.00, -1.00,
      1.00, 1.00, 9.00, -3.00, -3.00, 1.00,
      2.00, -2.00, 0.00, 3.00, -3.00, 0.00,
      -2.00, -0.00, 0.00, 0.00, 3.00, -1.00,
      -2.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      // 10
      1.00, 1.00, 0.00, 0.00, 0.00, 1.00,
      1.00, 1.00, 0.00, -0.00, 0.00, -1.00,
      0.00, 0.00, 1.00, -0.00, -0.00, 0.00,
      0.00, -0.00, -0.00, 1.00, -1.00, 0.00,
      0.00, 0.00, -0.00, -1.00, -1.00, 0.00,
      2.00, -2.00, 0.00, 0.00, 0.00, 0.00,
      // 11
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 1.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      // 12
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 1.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      // 13
      1.00, 1.00, 0.00, 0.00, 0.00, 1.00,
      1.00, 1.00, 0.00, 0.00, -0.00, -1.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      -0.00, 0.00, 0.00, 1.00, -1.00, 0.00,
      0.00, 0.00, 0.00, 1.00, 1.00, 0.00,
      -2.00, 2.00, 0.00, 0.00, 0.00, 0.00,
      // 14
      1.00, 1.00, 0.00, 0.00, 0.00, 1.00,
      1.00, 1.00, 0.00, 0.00, -0.00, -1.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      -0.00, 0.00, 0.00, 1.00, -1.00, 0.00,
      0.00, 0.00, 0.00, 1.00, 1.00, 0.00,
      -2.00, 2.00, 0.00, 0.00, 0.00, 0.00,
      // 15
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      1.00, 1.00, 4.00, 2.00, 2.00, 1.00,
      0.00, 2.00, 0.00, 2.00, 0.00, 1.00,
      2.00, 0.00, 0.00, 0.00, 2.00, 1.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      // 16
      1.00, 1.00, 0.00, -0.00, 0.00, -1.00,
      1.00, 1.00, 4.00, 2.00, 2.00, 1.00,
      1.00, 1.00, 0.00, -0.00, -0.00, 1.00,
      -2.00, -2.00, 0.00, -2.00, -2.00, -2.00,
      -2.00, 2.00, 0.00, -0.00, 0.00, 0.00,
      2.00, -2.00, 0.00, -2.00, 2.00, 0.00,
      // 17
      1.00, 0.00, 1.00, 0.00, 1.00, 0.00,
      1.00, 1.00, 0.00, 0.00, 0.00, 1.00,
      0.00, 1.00, 1.00, 1.00, 0.00, 0.00,
      0.00, -2.00, 0.00, -1.00, -1.00, -1.00,
      0.00, 0.00, -2.00, -1.00, -1.00, -1.00,
      2.00, 0.00, 0.00, 1.00, 1.00, 1.00,
      // 18
      0.00, 1.00, 1.00, -1.00, 0.00, -0.00,
      1.00, 1.00, 1.00, 1.00, -1.00, -1.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      2.00, -0.00, -0.00, -0.00, -1.00, -1.00,
      0.00, -0.00, 0.00, 0.00, 1.00, -1.00,
      0.00, 2.00, -2.00, 0.00, 1.00, -1.00,
      // 19
      1.00, 0.00, 0.00, 0.00, -0.00, -0.00,
      1.00, 1.00, 1.00, 1.00, -1.00, -1.00,
      0.00, 1.00, 1.00, -1.00, 0.00, -0.00,
      -0.00, -2.00, 2.00, 0.00, -1.00, 1.00,
      -0.00, -0.00, 0.00, 0.00, -1.00, 1.00,
      2.00, 0.00, 0.00, 0.00, -1.00, -1.00,
      // 20
      0.00, 1.00, 1.00, 1.00, 0.00, 0.00,
      0.00, 1.00, 1.00, -1.00, -0.00, 0.00,
      1.00, 0.00, 0.00, 0.00, -0.00, -0.00,
      -0.00, 0.00, -0.00, 0.00, 1.00, -1.00,
      -0.00, 0.00, 0.00, 0.00, -1.00, -1.00,
      0.00, 2.00, -2.00, 0.00, 0.00, 0.00,
      // 21
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      0.00, 0.00, 0.00, 1.00, 0.00, 0.00,
      // 22
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      0.00, 0.00, 0.00, 1.00, 0.00, 0.00,
      // 23
      0.00, 1.00, 1.00, 1.00, 0.00, 0.00,
      0.00, 1.00, 1.00, -1.00, 0.00, -0.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, -0.00, 0.00, 0.00, 1.00, -1.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 1.00,
      0.00, -2.00, 2.00, 0.00, 0.00, 0.00,
      // 24
      1.00, 4.00, 1.00, 2.00, 1.00, 2.00,
      0.00, 1.00, 1.00, -1.00, 0.00, -0.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, -0.00, 0.00, 0.00, 1.00, -1.00,
      2.00, 0.00, 0.00, 0.00, 1.00, 2.00,
      0.00, -4.00, 2.00, 1.00, 1.00, -1.00,
      // 25
      0.00, 1.00, 1.00, 1.00, 0.00, 0.00,
      0.00, 1.00, 1.00, -1.00, 0.00, -0.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, -0.00, 0.00, 0.00, 1.00, -1.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 1.00,
      0.00, -2.00, 2.00, 0.00, 0.00, 0.00,
      // 26
      1.00, 4.00, 0.00, 0.00, -0.00, -2.00,
      1.00, 0.00, 4.00, 0.00, -2.00, -0.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      -2.00, 0.00, 0.00, 0.00, 2.00, 0.00,
      -2.00, 0.00, 0.00, 0.00, 0.00, 2.00,
      2.00, 0.00, 0.00, 4.00, -2.00, -2.00,
      // 27
      0.00, 1.00, 1.00, -1.00, -0.00, 0.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      1.00, 1.00, 1.00, 1.00, -1.00, -1.00,
      -2.00, 0.00, 0.00, 0.00, 1.00, 1.00,
      -0.00, 2.00, -2.00, 0.00, 1.00, -1.00,
      0.00, 0.00, -0.00, 0.00, -1.00, 1.00,
      // 28
      1.00, 0.00, 0.00, 0.00, -0.00, -0.00,
      1.00, 0.00, 4.00, 0.00, -2.00, -0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      -0.00, 0.00, 0.00, 2.00, 0.00, -1.00,
      -0.00, 0.00, 0.00, 0.00, 0.00, -1.00,
      2.00, 0.00, 0.00, 0.00, -2.00, -0.00,
      // 29
      1.00, 0.00, 0.00, 0.00, -0.00, -0.00,
      1.00, 4.00, 0.00, 0.00, -0.00, -2.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      -0.00, 0.00, 0.00, 2.00, -1.00, 0.00,
      -0.00, 0.00, 0.00, 0.00, -1.00, 0.00,
      2.00, 0.00, 0.00, 0.00, -0.00, -2.00,
      // 30
      0.00, 1.00, 0.00, -0.00, 0.00, -0.00,
      0.00, 1.00, 4.00, -2.00, 0.00, -0.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, -0.00, 0.00, 0.00, 2.00, -1.00,
      0.00, -0.00, 0.00, 0.00, 0.00, -1.00,
      0.00, 2.00, 0.00, -2.00, 0.00, -0.00,
      // 31
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 1.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      // 32
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 1.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      // 33
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 1.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      // 34
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 1.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 0.00,
      // 35
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 0.00,
      0.00, 0.00, 0.00, 1.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      // 36
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      1.00, 0.00, 4.00, -0.00, 2.00, -0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      -0.00, 0.00, -0.00, -2.00, -0.00, -1.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      -2.00, 0.00, -0.00, 0.00, -2.00, 0.00,
      // 37
      1.00, 0.00, 4.00, 0.00, 2.00, 0.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      0.00, 0.00, 0.00, 2.00, 0.00, 1.00,
      2.00, 0.00, 0.00, 0.00, 2.00, 0.00,
      // 38
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      1.00, 4.00, 0.00, -0.00, -0.00, 2.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      -0.00, -0.00, 0.00, -2.00, -1.00, -0.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 0.00,
      -2.00, -0.00, 0.00, 0.00, 0.00, -2.00,
      // 39
      1.00, 4.00, 0.00, 0.00, 0.00, 2.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 0.00,
      0.00, 0.00, 0.00, 2.00, 1.00, 0.00,
      2.00, 0.00, 0.00, 0.00, 0.00, 2.00,
      // 40
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 1.00, 4.00, 2.00, -0.00, -0.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, -0.00, -0.00, -0.00, -2.00, -1.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      0.00, -2.00, -0.00, -2.00, 0.00, 0.00,
      // 41
      0.00, 1.00, 4.00, 2.00, 0.00, 0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      0.00, 0.00, 0.00, 0.00, 2.00, 1.00,
      0.00, 2.00, 0.00, 2.00, 0.00, 0.00,
      // 42
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      1.00, 1.00, 4.00, 2.00, 2.00, 1.00,
      -0.00, -2.00, -0.00, -2.00, -0.00, -1.00,
      -2.00, -0.00, -0.00, -0.00, -2.00, -1.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      // 43
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      1.00, 1.00, 4.00, 2.00, 2.00, 1.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 2.00, 0.00, 2.00, 0.00, 1.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
      2.00, 0.00, 0.00, 0.00, 2.00, 1.00,
      // 44
      1.00, 0.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 1.00, 0.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 1.00, 0.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 1.00, 0.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 1.00, 0.00,
      0.00, 0.00, 0.00, 0.00, 0.00, 1.00,
   };
   return matrices;
}

// Primitive2CenteredMatrix: matrix3D(9,44)
inline const double* PrimitiveToCenteredMatrices() {
   static const double matrix3D[396] = {
      // 1
      1.0, -1.0, 1.0, 1.0, 1.0, -1.0, -1.0, 1.0, 1.0,
      // 2
      1.0, -1.0, 0.0, -1.0, 0.0, 1.0, -1.0, -1.0, -1.0,
      // 3
      1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0,
      // 4
      1.0, -1.0, 0.0, -1.0, 0.0, 1.0, -1.0, -1.0, -1.0,
      // 5
      1.0, 0.0, 1.0, 1.0, 1.0, 0.0, 0.0, 1.0, 1.0,
      // 6
      1.0, 0.0, 1.0, 0.0, 1.0, 1.0, 1.0, 1.0, 0.0,
      // 7
      1.0, 0.0, 1.0, 0.0, 1.0, 1.0, 1.0, 1.0, 0.0,
      // 8
      1.0, 0.0, 1.0, 1.0, 1.0, 0.0, 0.0, 1.0, 1.0,
      // 9
      1.0, 0.0, 0.0, -1.0, 1.0, 0.0, -1.0, -1.0, 3.0,
      // 10
      1.0, 1.0, 0.0, 1.0, -1.0, 0.0, 0.0, 0.0, -1.0,
      // 11
      1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0,
      // 12
      1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0,
      // 13
      1.0, 1.0, 0.0, -1.0, 1.0, 0.0, 0.0, 0.0, 1.0,
      // 14
      1.0, 1.0, 0.0, -1.0, 1.0, 0.0, 0.0, 0.0, 1.0,
      // 15
      1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 2.0,
      // 16
      1.0, -1.0, 0.0, 1.0, 1.0, 2.0, -1.0, -1.0, 0.0,
      // 17
      -1.0, 0.0, -1.0, -1.0, -1.0, 0.0, 0.0, 1.0, 1.0,
      // 18
      0.0, -1.0, 1.0, 1.0, -1.0, -1.0, 1.0, 0.0, 0.0,
      // 19
      -1.0, 0.0, 0.0, -1.0, 1.0, 1.0, 0.0, -1.0, 1.0,
      // 20
      0.0, 1.0, 1.0, 0.0, 1.0, -1.0, -1.0, 0.0, 0.0,
      // 21
      0.0, 1.0, 0.0, 0.0, 0.0, 1.0, 1.0, 0.0, 0.0,
      // 22
      0.0, 1.0, 0.0, 0.0, 0.0, 1.0, 1.0, 0.0, 0.0,
      // 23
      0.0, 1.0, 1.0, 0.0, -1.0, 1.0, 1.0, 0.0, 0.0,
      // 24
      1.0, 2.0, 1.0, 0.0, -1.0, 1.0, 1.0, 0.0, 0.0,
      // 25
      0.0, 1.0, 1.0, 0.0, -1.0, 1.0, 1.0, 0.0, 0.0,
      // 26
      -1.0, 2.0, 0.0, -1.0, 0.0, 2.0, 1.0, 0.0, 0.0,
      // 27
      0.0, 1.0, -1.0, 1.0, 0.0, 0.0, -1.0, 1.0, 1.0,
      // 28
      -1.0, 0.0, 0.0, -1.0, 0.0, 2.0, 0.0, 1.0, 0.0,
      // 29
      -1.0, 0.0, 0.0, -1.0, 2.0, 0.0, 0.0, 0.0, 1.0,
      // 30
      0.0, -1.0, 0.0, 0.0, -1.0, 2.0, 1.0, 0.0, 0.0,
      // 31
      1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0,
      // 32
      1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0,
      // 33
      1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0,
      // 34
      1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 1.0, 0.0,
      // 35
      0.0, 1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0,
      // 36
      1.0, 0.0, 0.0, -1.0, 0.0, -2.0, 0.0, 1.0, 0.0,
      // 37
      1.0, 0.0, 2.0, 1.0, 0.0, 0.0, 0.0, 1.0, 0.0,
      // 38
      -1.0, 0.0, 0.0, 1.0, 2.0, 0.0, 0.0, 0.0, -1.0,
      // 39
      1.0, 2.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0,
      // 40
      0.0, -1.0, 0.0, 0.0, 1.0, 2.0, -1.0, 0.0, 0.0,
      // 41
      0.0, 1.0, 2.0, 0.0, 1.0, 0.0, 1.0, 0.0, 0.0,
      // 42
      1.0, 0.0, 0.0, 0.0, 1.0, 0.0, -1.0, -1.0, -2.0,
      // 43
      1.0, 0.0, 0.0, 1.0, 1.0, 2.0, 0.0, 1.0, 0.0,
      // 44
      1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0,
   };
   return matrix3D;
}

struct ReflectionTables {
   const int* swtch;   // SWTCH(36,2)
   const int* refl;    // REFL(36,24)
};

// MKREFL
inline ReflectionTables GetReflectionTables() {
   static const int SWTCH[72] = {
      // 1
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 1, 1, -1, 0, 0,
      0, -2, 0, 1, 0, 0,
      0, 0, 0, 0, -1, 1,
      0, 0, 0, 0, 0, -1,
      // 2
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      1, 1, 1, 1, 1, 1,
      0, -2, 0, -1, 0, -1,
      -2, 0, 0, 0, -1, -1,
      0, 0, 0, 0, 0, 1,
   };
   static const int REFL[864] = {
      // 1
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, 1, 0, 0,
      0, 0, 0, 0, 1, 0,
      0, 0, 0, 0, 0, 1,
      // 2
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, -1, 0, 0,
      0, 0, 0, 0, -1, 0,
      0, 0, 0, 0, 0, 1,
      // 3
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, 1, 0, 0,
      0, 0, 0, 0, -1, 0,
      0, 0, 0, 0, 0, -1,
      // 4
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, -1, 0, 0,
      0, 0, 0, 0, 1, 0,
      0, 0, 0, 0, 0, -1,
      // 5
      0, 1, 0, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, 0, 1, 0,
      0, 0, 0, 1, 0, 0,
      0, 0, 0, 0, 0, 1,
      // 6
      0, 1, 0, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, 0, -1, 0,
      0, 0, 0, -1, 0, 0,
      0, 0, 0, 0, 0, 1,
      // 7
      0, 1, 0, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, 0, -1, 0,
      0, 0, 0, 1, 0, 0,
      0, 0, 0, 0, 0, -1,
      // 8
      0, 1, 0, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, 0, 1, 0,
      0, 0, 0, -1, 0, 0,
      0, 0, 0, 0, 0, -1,
      // 9
      1, 0, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 0, 1, 0, 0,
      0, 0, 0, 0, 0, 1,
      0, 0, 0, 0, 1, 0,
      // 10
      1, 0, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 0, -1, 0, 0,
      0, 0, 0, 0, 0, -1,
      0, 0, 0, 0, 1, 0,
      // 11
      1, 0, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 0, -1, 0, 0,
      0, 0, 0, 0, 0, 1,
      0, 0, 0, 0, -1, 0,
      // 12
      1, 0, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 0, 1, 0, 0,
      0, 0, 0, 0, 0, -1,
      0, 0, 0, 0, -1, 0,
      // 13
      0, 0, 1, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 1,
      0, 0, 0, 0, 1, 0,
      0, 0, 0, 1, 0, 0,
      // 14
      0, 0, 1, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, -1,
      0, 0, 0, 0, -1, 0,
      0, 0, 0, 1, 0, 0,
      // 15
      0, 0, 1, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, -1,
      0, 0, 0, 0, 1, 0,
      0, 0, 0, -1, 0, 0,
      // 16
      0, 0, 1, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 1,
      0, 0, 0, 0, -1, 0,
      0, 0, 0, -1, 0, 0,
      // 17
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 1, 0,
      0, 0, 0, 0, 0, 1,
      0, 0, 0, 1, 0, 0,
      // 18
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 0, 0, -1, 0,
      0, 0, 0, 0, 0, -1,
      0, 0, 0, 1, 0, 0,
      // 19
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 0, 0, -1, 0,
      0, 0, 0, 0, 0, 1,
      0, 0, 0, -1, 0, 0,
      // 20
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 1, 0,
      0, 0, 0, 0, 0, -1,
      0, 0, 0, -1, 0, 0,
      // 21
      0, 0, 1, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 1,
      0, 0, 0, 1, 0, 0,
      0, 0, 0, 0, 1, 0,
      // 22
      0, 0, 1, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 0, 0, 0, -1,
      0, 0, 0, -1, 0, 0,
      0, 0, 0, 0, 1, 0,
      // 23
      0, 0, 1, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 0, 0, 0, -1,
      0, 0, 0, 1, 0, 0,
      0, 0, 0, 0, -1, 0,
      // 24
      0, 0, 1, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 1,
      0, 0, 0, -1, 0, 0,
      0, 0, 0, 0, -1, 0,
   };
   const ReflectionTables t = { SWTCH, REFL };
   return t;
}

struct BoundaryTables {
   const double* prj;       // prj(36,25)     projectors onto the boundaries
   const double* prjperp;   // prjperp(36,25) projectors perpendicular to them
   const int* ms;           // MS(36,18)      boundary transformation matrices
};

// BLOCK DATA PRJS (common /projectors/; prjhat is never used)
inline BoundaryTables GetBoundaryTables() {
   static const double prj[900] = {
      // 1
      0.5, 0.5, 0., 0., 0., 0.,
      0.5, 0.5, 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0., 0., 0., 0., 0., 1.,
      // 2
      1., 0., 0., 0., 0., 0.,
      0., 0.5, 0.5, 0., 0., 0.,
      0., 0.5, 0.5, 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0., 0., 0., 0., 0., 1.,
      // 3
      1., 0., 0., 0., 0., 0.,
      0., 1., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0., 0., 0., 0., 0., 1.,
      // 4
      1., 0., 0., 0., 0., 0.,
      0., 1., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 1.,
      // 5
      1., 0., 0., 0., 0., 0.,
      0., 1., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0., 0., 0., 0., 0., 0.,
      // 6
      1., 0., 0., 0., 0., 0.,
      0., 0.5, 0., 0.5, 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0.5, 0., 0.5, 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0., 0., 0., 0., 0., 1.,
      // 7
      1., 0., 0., 0., 0., 0.,
      0., 0.5, 0., 0.5, 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0.5, 0., 0.5, 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0., 0., 0., 0., 0., 1.,
      // 8
      1., 0., 0., 0., 0., 0.,
      0., 0.5, 0., -0.5, 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., -0.5, 0., 0.5, 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0., 0., 0., 0., 0., 1.,
      // 9
      0.5, 0., 0., 0., 0.5, 0.,
      0., 1., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0.5, 0., 0., 0., 0.5, 0.,
      0., 0., 0., 0., 0., 1.,
      // 10
      0.5, 0., 0., 0., 0.5, 0.,
      0., 1., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0.5, 0., 0., 0., 0.5, 0.,
      0., 0., 0., 0., 0., 1.,
      // 11
      0.5, 0., 0., 0., -0.5, 0.,
      0., 1., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      -0.5, 0., 0., 0., 0.5, 0.,
      0., 0., 0., 0., 0., 1.,
      // 12
      0.5, 0., 0., 0., 0., 0.5,
      0., 1., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0.5, 0., 0., 0., 0., 0.5,
      // 13
      0.5, 0., 0., 0., 0., 0.5,
      0., 1., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0.5, 0., 0., 0., 0., 0.5,
      // 14
      0.5, 0., 0., 0., 0., -0.5,
      0., 1., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0., 0., 0., 0., 1., 0.,
      -0.5, 0., 0., 0., 0., 0.5,
      // 15
      0.8, -0.2, 0., -0.2, -0.2, -0.2,
      -0.2, 0.8, 0., -0.2, -0.2, -0.2,
      0., 0., 1., 0., 0., 0.,
      -0.2, -0.2, 0., 0.8, -0.2, -0.2,
      -0.2, -0.2, 0., -0.2, 0.8, -0.2,
      -0.2, -0.2, 0., -0.2, -0.2, 0.8,
      // 16
      1., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      // 17
      0., 0., 0., 0., 0., 0.,
      0., 1., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      // 18
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      // 19
      1., 0., 0., 0., 0., 0.,
      0., 0.5, 0., 0.5, 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0.5, 0., 0.5, 0., 0.,
      0., 0., 0., 0., 0.5, 0.5,
      0., 0., 0., 0., 0.5, 0.5,
      // 20
      0.5, 0., 0., 0., 0.5, 0.,
      0., 1., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 0.5, 0., 0.5,
      0.5, 0., 0., 0., 0.5, 0.,
      0., 0., 0., 0.5, 0., 0.5,
      // 21
      0.5, 0., 0., 0., 0., 0.5,
      0., 1., 0., 0., 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., 0., 0., 0.5, 0.5, 0.,
      0., 0., 0., 0.5, 0.5, 0.,
      0.5, 0., 0., 0., 0., 0.5,
      // 22
      0.3333333333, 0.3333333333, 0.3333333333, 0., 0., 0.,
      0.3333333333, 0.3333333333, 0.3333333333, 0., 0., 0.,
      0.3333333333, 0.3333333333, 0.3333333333, 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0., 0., 0., 0., 0., 1.,
      // 23
      0.6666666667, 0., 0., 0., -0.3333333333, -0.3333333333,
      0., 0.5, 0., -0.5, 0., 0.,
      0., 0., 1., 0., 0., 0.,
      0., -0.5, 0., 0.5, 0., 0.,
      -0.3333333333, 0., 0., 0., 0.6666666667, -0.3333333333,
      -0.3333333333, 0., 0., 0., -0.3333333333, 0.6666666667,
      // 24
      0.5, 0., 0., 0., -0.5, 0.,
      0., 0.6666666667, 0., -0.3333333333, 0., -0.3333333333,
      0., 0., 1., 0., 0., 0.,
      0., -0.3333333333, 0., 0.6666666667, 0., -0.3333333333,
      -0.5, 0., 0., 0., 0.5, 0.,
      0., -0.3333333333, 0., -0.3333333333, 0., 0.6666666667,
      // 25
      0.5, 0., 0., 0., 0., -0.5,
      0., 0.6666666667, 0., -0.3333333333, -0.3333333333, 0.,
      0., 0., 1., 0., 0., 0.,
      0., -0.3333333333, 0., 0.6666666667, -0.3333333333, 0.,
      0., -0.3333333333, 0., -0.3333333333, 0.6666666667, 0.,
      -0.5, 0., 0., 0., 0., 0.5,
   };
   static const double prjperp[900] = {
      // 1
      0.5, -0.5, 0., 0., 0., 0.,
      -0.5, 0.5, 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      // 2
      0., 0., 0., 0., 0., 0.,
      0., 0.5, -0.5, 0., 0., 0.,
      0., -0.5, 0.5, 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      // 3
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      // 4
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0., 0., 0., 0., 0., 0.,
      // 5
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 1.,
      // 6
      0., 0., 0., 0., 0., 0.,
      0., 0.5, 0., -0.5, 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., -0.5, 0., 0.5, 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      // 7
      0., 0., 0., 0., 0., 0.,
      0., 0.5, 0., -0.5, 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., -0.5, 0., 0.5, 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      // 8
      0., 0., 0., 0., 0., 0.,
      0., 0.5, 0., 0.5, 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0.5, 0., 0.5, 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      // 9
      0.5, 0., 0., 0., -0.5, 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      -0.5, 0., 0., 0., 0.5, 0.,
      0., 0., 0., 0., 0., 0.,
      // 10
      0.5, 0., 0., 0., -0.5, 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      -0.5, 0., 0., 0., 0.5, 0.,
      0., 0., 0., 0., 0., 0.,
      // 11
      0.5, 0., 0., 0., 0.5, 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0.5, 0., 0., 0., 0.5, 0.,
      0., 0., 0., 0., 0., 0.,
      // 12
      0.5, 0., 0., 0., 0., -0.5,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      -0.5, 0., 0., 0., 0., 0.5,
      // 13
      0.5, 0., 0., 0., 0., -0.5,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      -0.5, 0., 0., 0., 0., 0.5,
      // 14
      0.5, 0., 0., 0., 0., 0.5,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0.5, 0., 0., 0., 0., 0.5,
      // 15
      0.2, 0.2, 0., 0.2, 0.2, 0.2,
      0.2, 0.2, 0., 0.2, 0.2, 0.2,
      0., 0., 0., 0., 0., 0.,
      0.2, 0.2, 0., 0.2, 0.2, 0.2,
      0.2, 0.2, 0., 0.2, 0.2, 0.2,
      0.2, 0.2, 0., 0.2, 0.2, 0.2,
      // 16
      0., 0., 0., 0., 0., 0.,
      0., 1., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0., 0., 0., 0., 0., 1.,
      // 17
      1., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0., 0., 0., 0., 0., 1.,
      // 18
      1., 0., 0., 0., 0., 0.,
      0., 1., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 1., 0., 0.,
      0., 0., 0., 0., 1., 0.,
      0., 0., 0., 0., 0., 1.,
      // 19
      0., 0., 0., 0., 0., 0.,
      0., 0.5, 0., -0.5, 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., -0.5, 0., 0.5, 0., 0.,
      0., 0., 0., 0., 0.5, -0.5,
      0., 0., 0., 0., -0.5, 0.5,
      // 20
      0.5, 0., 0., 0., -0.5, 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0.5, 0., -0.5,
      -0.5, 0., 0., 0., -0.5, 0.,
      0., 0., 0., -0.5, 0., 0.5,
      // 21
      0.5, 0., 0., 0., 0., -0.5,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0.5, -0.5, 0.,
      0., 0., 0., -0.5, 0.5, 0.,
      -0.5, 0., 0., 0., 0., 0.5,
      // 22
      0.6666666667, -0.3333333333, -0.3333333333, 0., 0., 0.,
      -0.3333333333, 0.6666666667, -0.3333333333, 0., 0., 0.,
      -0.3333333333, -0.3333333333, 0.6666666667, 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0., 0., 0., 0., 0.,
      // 23
      0.3333333333, 0., 0., 0., 0.3333333333, 0.3333333333,
      0., 0.5, 0., 0.5, 0., 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0.5, 0., 0.5, 0., 0.,
      0.3333333333, 0., 0., 0., 0.3333333333, 0.3333333333,
      0.3333333333, 0., 0., 0., 0.3333333333, 0.3333333333,
      // 24
      0.5, 0., 0., 0., 0.5, 0.,
      0., 0.3333333333, 0., 0.3333333333, 0., 0.3333333333,
      0., 0., 0., 0., 0., 0.,
      0., 0.3333333333, 0., 0.3333333333, 0., 0.3333333333,
      0.5, 0., 0., 0., 0.5, 0.,
      0., 0.3333333333, 0., 0.3333333333, 0., 0.3333333333,
      // 25
      0.5, 0., 0., 0., 0., 0.5,
      0., 0.3333333333, 0., 0.3333333333, 0.3333333333, 0.,
      0., 0., 0., 0., 0., 0.,
      0., 0.3333333333, 0., 0.3333333333, 0.3333333333, 0.,
      0., 0.3333333333, 0., 0.3333333333, 0.3333333333, 0.,
      0.5, 0., 0., 0., 0., 0.5,
   };
   static const int MS[648] = {
      // 1
      0, 1, 0, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, 0, 1, 0,
      0, 0, 0, 1, 0, 0,
      0, 0, 0, 0, 0, 1,
      // 2
      1, 0, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 0, 1, 0, 0,
      0, 0, 0, 0, 0, 1,
      0, 0, 0, 0, 1, 0,
      // 3
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, 1, 0, 0,
      0, 0, 0, 0, -1, 0,
      0, 0, 0, 0, 0, -1,
      // 4
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, -1, 0, 0,
      0, 0, 0, 0, 1, 0,
      0, 0, 0, 0, 0, -1,
      // 5
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, -1, 0, 0,
      0, 0, 0, 0, -1, 0,
      0, 0, 0, 0, 0, 1,
      // 6
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 1, 1, -1, 0, 0,
      0, -2, 0, 1, 0, 0,
      0, 0, 0, 0, -1, 1,
      0, 0, 0, 0, 0, -1,
      // 7
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 1, 1, -1, 0, 0,
      0, 2, 0, -1, 0, 0,
      0, 0, 0, 0, -1, 1,
      0, 0, 0, 0, 0, 1,
      // 8
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 1, 1, 1, 0, 0,
      0, 2, 0, 1, 0, 0,
      0, 0, 0, 0, -1, -1,
      0, 0, 0, 0, 0, -1,
      // 9
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      1, 0, 1, 0, -1, 0,
      0, 0, 0, -1, 0, 1,
      -2, 0, 0, 0, 1, 0,
      0, 0, 0, 0, 0, -1,
      // 10
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      1, 0, 1, 0, -1, 0,
      0, 0, 0, -1, 0, 1,
      2, 0, 0, 0, -1, 0,
      0, 0, 0, 0, 0, 1,
      // 11
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      1, 0, 1, 0, 1, 0,
      0, 0, 0, -1, 0, -1,
      2, 0, 0, 0, 1, 0,
      0, 0, 0, 0, 0, -1,
      // 12
      1, 0, 0, 0, 0, 0,
      1, 1, 0, 0, 0, -1,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, -1, 1, 0,
      0, 0, 0, 0, -1, 0,
      -2, 0, 0, 0, 0, 1,
      // 13
      1, 0, 0, 0, 0, 0,
      1, 1, 0, 0, 0, -1,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, -1, 1, 0,
      0, 0, 0, 0, 1, 0,
      2, 0, 0, 0, 0, -1,
      // 14
      1, 0, 0, 0, 0, 0,
      1, 1, 0, 0, 0, 1,
      0, 0, 1, 0, 0, 0,
      0, 0, 0, -1, -1, 0,
      0, 0, 0, 0, -1, 0,
      2, 0, 0, 0, 0, 1,
      // 15
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      1, 1, 1, 1, 1, 1,
      0, -2, 0, -1, 0, -1,
      -2, 0, 0, 0, -1, -1,
      0, 0, 0, 0, 0, 1,
      // 16
      0, 0, 1, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 1,
      0, 0, 0, 1, 0, 0,
      0, 0, 0, 0, 1, 0,
      // 17
      0, 1, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 1, 0,
      0, 0, 0, 0, 0, 1,
      0, 0, 0, 1, 0, 0,
      // 18
      0, 0, 1, 0, 0, 0,
      0, 1, 0, 0, 0, 0,
      1, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 1,
      0, 0, 0, 0, 1, 0,
      0, 0, 0, 1, 0, 0,
   };
   const BoundaryTables t = { prj, prjperp, MS };
   return t;
}

//=============================================================================
// Vector and matrix utilities
//=============================================================================

// XDOTVN
inline double Xdotvn(const int n, const double* v1, const double* v2) {
   double x = 0.0;
   for (int i = 0; i < n; ++i) x = x + v1[i] * v2[i];
   return x;
}

// DISTVN
inline double Distvn(const int n, const double* v1, const double* v2) {
   double d = 0.0;
   for (int i = 0; i < n; ++i) d = d + (v1[i] - v2[i]) * (v1[i] - v2[i]);
   return std::sqrt(d);
}

// IMV6: v2 = m * v1, integer matrix stored by rows
inline void Imv6(const double* v1, const int* m, double* v2) {
   for (int i = 1; i <= 6; ++i) {
      double sum = 0.0;
      for (int j = 1; j <= 6; ++j) sum = sum + m[6 * (i - 1) + j - 1] * v1[j - 1];
      v2[i - 1] = sum;
   }
}

// RMV6: v2 = m * v1, real matrix stored by rows
inline void Rmv6(const double* v1, const double* m, double* v2) {
   for (int i = 1; i <= 6; ++i) {
      double sum = 0.0;
      for (int j = 1; j <= 6; ++j) sum = sum + m[6 * (i - 1) + j - 1] * v1[j - 1];
      v2[i - 1] = sum;
   }
}

// anorm
inline double Anorm(const int n, const double* v) {
   double sum = 0.0;
   for (int i = 0; i < n; ++i) sum = sum + v[i] * v[i];
   return std::sqrt(sum);
}

// CPYVN
inline void Cpyvn(const int n, const double* v1, double* v2) {
   for (int i = 0; i < n; ++i) v2[i] = v1[i];
}

// ICPYVN
inline void Icpyvn(const int n, const int* m1, int* m2) {
   for (int i = 0; i < n; ++i) m2[i] = m1[i];
}

// IUNTMN: integer unit matrix (n x n)
inline void Iuntmn(const int n, int* m) {
   for (int i = 0; i < n * n; ++i) m[i] = 0;
   for (int i = 1; i <= n; ++i) m[(i - 1) + n * (i - 1)] = 1;
}

// RUNTMN: real unit matrix (n x n)
inline void Runtmn(const int n, double* m) {
   for (int i = 0; i < n * n; ++i) m[i] = 0.0;
   for (int i = 1; i <= n; ++i) m[(i - 1) + n * (i - 1)] = 1.0;
}

// IZEROS
inline void Izeros(const int n, int* a) {
   for (int i = 0; i < n; ++i) a[i] = 0;
}

// ZEROS
inline void Zeros(const int n, double* v) {
   for (int i = 0; i < n; ++i) v[i] = 0.0;
}

// IMIM6: M3(I,J) = sum_k M1(I,K)*M2(K,J), column-major 6x6
inline void Imim6(const int* m1, const int* m2, int* m3) {
   for (int i = 1; i <= 6; ++i) {
      for (int j = 1; j <= 6; ++j) {
         int sum = 0;
         for (int k = 1; k <= 6; ++k) {
            sum = sum + m1[(i - 1) + 6 * (k - 1)] * m2[(k - 1) + 6 * (j - 1)];
         }
         m3[(i - 1) + 6 * (j - 1)] = sum;
      }
   }
}

// CROSS: z = x cross y
inline void Cross(const double* x, const double* y, double* z) {
   z[0] = x[1] * y[2] - y[1] * x[2];
   z[1] = -x[0] * y[2] + y[0] * x[2];
   z[2] = x[0] * y[1] - y[0] * x[1];
}

// DOT
inline double Dot(const double* x, const double* y) {
   double d = 0.0;
   for (int i = 0; i < 3; ++i) d = d + x[i] * y[i];
   return d;
}

// DET of a 3x3 matrix stored as 9 values
inline double Det(const double* a) {
   double x[3];
   Cross(&a[0], &a[3], x);
   return Dot(x, &a[6]);
}

//=============================================================================
// E3TOG6.FOR: recover an E3 matrix from a G6 matrix
//=============================================================================

// m3det
inline double M3det(const double* m) {
   return m[0] * m[4] * m[8]
      + m[3] * m[7] * m[2]
      + m[6] * m[1] * m[5]
      - m[0] * m[7] * m[5]
      - m[3] * m[1] * m[8]
      - m[6] * m[4] * m[2];
}

// btos: bits -> signs (+1/-1)
inline void Btos(const int n, const int bits, int* s) {
   int twotoi = 1;
   for (int i = 1; i <= n; ++i) {
      if ((bits / twotoi) % 2 == 1) s[i - 1] = -1;
      else s[i - 1] = 1;
      twotoi = 2 * twotoi;
   }
}

// VVTOG6: row n3 of a G6 matrix from rows n1, n2 of 3x3 matrices
inline void Vvtog6(const double m, const int n1, const int n2,
   const double* v1, const double* v2, const int n3, double* g) {
   g[(n3 - 1) + 6 * 0] = m * v1[(n1 - 1) + 3 * 0] * v2[(n2 - 1) + 3 * 0];
   g[(n3 - 1) + 6 * 1] = m * v1[(n1 - 1) + 3 * 1] * v2[(n2 - 1) + 3 * 1];
   g[(n3 - 1) + 6 * 2] = m * v1[(n1 - 1) + 3 * 2] * v2[(n2 - 1) + 3 * 2];
   g[(n3 - 1) + 6 * 3] = (m * v1[(n1 - 1) + 3 * 1] * v2[(n2 - 1) + 3 * 2]
      + m * v1[(n1 - 1) + 3 * 2] * v2[(n2 - 1) + 3 * 1]) / 2.0;
   g[(n3 - 1) + 6 * 4] = (m * v1[(n1 - 1) + 3 * 0] * v2[(n2 - 1) + 3 * 2]
      + m * v1[(n1 - 1) + 3 * 2] * v2[(n2 - 1) + 3 * 0]) / 2.0;
   g[(n3 - 1) + 6 * 5] = (m * v1[(n1 - 1) + 3 * 0] * v2[(n2 - 1) + 3 * 1]
      + m * v1[(n1 - 1) + 3 * 1] * v2[(n2 - 1) + 3 * 0]) / 2.0;
}

// M3TOM6
inline void M3tom6(const double* m3, double* m6) {
   Vvtog6(1.0, 1, 1, m3, m3, 1, m6);
   Vvtog6(1.0, 2, 2, m3, m3, 2, m6);
   Vvtog6(1.0, 3, 3, m3, m3, 3, m6);
   Vvtog6(2.0, 2, 3, m3, m3, 4, m6);
   Vvtog6(2.0, 1, 3, m3, m3, 5, m6);
   Vvtog6(2.0, 1, 2, m3, m3, 6, m6);
}

// MDIF
inline double Mdif(const int n, const double* m1, const double* m2) {
   double temp = 0.0;
   for (int i = 0; i < n * n; ++i) temp = temp + (m1[i] - m2[i]) * (m1[i] - m2[i]);
   return std::sqrt(temp);
}

// dg6toe3 (real G6 matrix); g6toe3 converts an integer matrix and calls this
inline void Dg6toe3(const double* m6, double* m) {
   double m3[9];
   double m6t[36];
   int signs[9];
   for (int i = 1; i <= 3; ++i) {
      for (int j = 1; j <= 3; ++j) {
         m3[(i - 1) + 3 * (j - 1)] = std::sqrt(m6[(i - 1) + 6 * (j - 1)]);
      }
   }
   double t1 = 0.0;
   double t1min = 0.0;
   int bitmin = 0;
   for (int bits = 511; bits >= 0; --bits) {
      Btos(9, bits, signs);
      for (int l = 1; l <= 9; ++l) {
         const int i = (l - 1) / 3 + 1;
         const int j = l - 3 * (i - 1);
         m[(i - 1) + 3 * (j - 1)] = signs[l - 1] * m3[(i - 1) + 3 * (j - 1)];
      }
      M3tom6(m, m6t);
      t1 = Mdif(6, m6, m6t);
      if (bits == 511) t1min = t1;
      if (t1 <= t1min) {
         t1min = t1;
         bitmin = bits;
      }
      if (t1 == 0.0) break;
   }
   if (t1 != 0.0) {
      Btos(9, bitmin, signs);
      for (int l = 1; l <= 9; ++l) {
         const int i = (l - 1) / 3 + 1;
         const int j = l - 3 * (i - 1);
         m[(i - 1) + 3 * (j - 1)] = signs[l - 1] * m3[(i - 1) + 3 * (j - 1)];
      }
   }
   if (M3det(m) < 0.0) {
      for (int l = 0; l < 9; ++l) m[l] = -m[l];
   }
   for (int l = 0; l < 9; ++l) {
      if (std::fabs(m[l]) < 1.0e-8) m[l] = 0.0;
   }
}

// g6toe3
inline void G6toe3(const int* m6in, double* m) {
   double m6[36];
   for (int i = 0; i < 36; ++i) m6[i] = static_cast<double>(m6in[i]);
   Dg6toe3(m6, m);
}

//=============================================================================
// Lattice-type bookkeeping
//=============================================================================

// DegreesofFreedom
inline int DegreesofFreedom(const int itdesg) {
   static const int idf[44] = {
      1, 2, 1, 2, 1, 2, 2, 3, 2, 4,
      2, 2, 3, 4, 2, 3, 4, 2, 3, 4,
      2, 2, 3, 2, 4, 3, 4, 4, 4, 4,
      6, 3, 4, 4, 4, 3, 4, 3, 4, 3,
      4, 3, 4, 6 };
   const int a = (itdesg < 0) ? -itdesg : itdesg;
   const int k = (a < 1) ? 1 : ((a > 44) ? 44 : a);
   return idf[k - 1];
}

// CalculateCenteredCell: G6 -> a, b, c, alpha, beta, gamma (degrees)
inline void CalculateCenteredCell(const double* newCell, double* centeredCell) {
   centeredCell[0] = std::sqrt(newCell[0]);
   centeredCell[1] = std::sqrt(newCell[1]);
   centeredCell[2] = std::sqrt(newCell[2]);
   centeredCell[3] = std::acos(0.5 * newCell[3] / centeredCell[1] / centeredCell[2])
      * 180.0 / std::atan(1.0) / 4.0;
   centeredCell[4] = std::acos(0.5 * newCell[4] / centeredCell[0] / centeredCell[2])
      * 180.0 / std::atan(1.0) / 4.0;
   centeredCell[5] = std::acos(0.5 * newCell[5] / centeredCell[0] / centeredCell[1])
      * 180.0 / std::atan(1.0) / 4.0;
}

// UncenterVector: primitive G6 -> centered G6 for each IT case
inline void UncenterVector(const double* vbest, const int itdesg, double* newCell) {
   const int iCellType = (itdesg < 0) ? -itdesg : itdesg;
   if (iCellType <= 43) {
      Rmv6(vbest, &UncenterMatrices()[36 * (iCellType - 1)], newCell);
   }
   else {
      for (int i = 0; i < 6; ++i) newCell[i] = vbest[i];
   }
}

// Primitive2CenteredMatrix
inline void Primitive2CenteredMatrix(const int nMat, double* matrix) {
   const int n = (nMat < 1) ? 1 : ((nMat > 44) ? 44 : nMat);
   const double* m = &PrimitiveToCenteredMatrices()[9 * (n - 1)];
   double factor = 1.0;
   if (Det(m) < 0.0) factor = -1.0;
   for (int i = 0; i < 9; ++i) matrix[i] = factor * m[i];
}

// SortDists: iord is a permutation of 1..ndist
inline void SortDists(const int ndist, const double* dist, const int* itdesg,
   int* iord, const double errsiz) {
   for (int ii = 1; ii <= ndist; ++ii) iord[ii - 1] = ii;
   if (ndist == 1) return;

   // bring all elements .le. ERRSIZ to the front
   bool inord = false;
   do {
      inord = true;
      for (int ii = 1; ii <= ndist - 1; ++ii) {
         const double dfcorr = std::sqrt(static_cast<double>(DegreesofFreedom(itdesg[iord[ii - 1] - 1])));
         const double dfcorr1 = std::sqrt(static_cast<double>(DegreesofFreedom(itdesg[iord[ii] - 1])));
         if (dist[iord[ii - 1] - 1] * dfcorr > errsiz
            && dist[iord[ii] - 1] * dfcorr1 <= errsiz) {
            const int itemp = iord[ii - 1];
            iord[ii - 1] = iord[ii];
            iord[ii] = itemp;
            inord = false;
         }
      }
   } while (!inord);

   // sort all elements .gt. ERRSIZ
   int igap = ndist + 1;
   for (;;) {
      igap = igap / 2;
      if (igap <= 0) return;
      int npass = 0;
      do {
         inord = true;
         for (int ii = 1; ii <= ndist - igap; ii += igap) {
            const double dfcorr = std::sqrt(static_cast<double>(DegreesofFreedom(itdesg[iord[ii - 1] - 1])));
            const double dfcorr1 = std::sqrt(static_cast<double>(DegreesofFreedom(itdesg[iord[ii + igap - 1] - 1])));
            if (dist[iord[ii - 1] - 1] * dfcorr > dist[iord[ii + igap - 1] - 1] * dfcorr1 + 1.0e-8
               && dist[iord[ii - 1] - 1] * dfcorr > errsiz + 1.0e-8) {
               const int itemp = iord[ii - 1];
               iord[ii - 1] = iord[ii + igap - 1];
               iord[ii + igap - 1] = itemp;
               inord = false;
            }
         }
         npass = npass + 1;
      } while (!inord && npass < ndist * ndist);
   }
}

//=============================================================================
// Niggli reduction and near-reduction tests (no output)
//=============================================================================

// NEARRED: true if gvec is Niggli reduced within delta
inline bool NearRed(const double* gvec, const double delta) {
   if (gvec[0] < -delta
      || gvec[1] < -delta
      || gvec[2] < -delta
      || gvec[0] > gvec[1] + delta
      || gvec[1] > gvec[2] + delta) return false;

   if (gvec[3] <= delta || gvec[4] <= delta || gvec[5] <= delta) {
      if (gvec[3] > delta || gvec[4] > delta || gvec[5] > delta) return false;
   }

   if (std::fabs(gvec[3]) > std::fabs(gvec[1]) + delta
      || std::fabs(gvec[4]) > std::fabs(gvec[0]) + delta
      || std::fabs(gvec[5]) > std::fabs(gvec[0]) + delta) return false;

   if (gvec[3] + gvec[4] + gvec[5] + std::fabs(gvec[0]) + std::fabs(gvec[1]) + delta < 0.0) return false;

   if (delta > 0.0) return true;

   if ((gvec[3] == gvec[1] && 2.0 * gvec[4] < gvec[5])
      || (gvec[3] + gvec[1] == 0.0 && gvec[5] <= 0.0)
      || (gvec[4] == gvec[0] && 2.0 * gvec[3] < gvec[5])
      || (gvec[4] + gvec[0] == 0.0 && gvec[5] <= 0.0)
      || (gvec[5] == gvec[0] && 2.0 * gvec[3] < gvec[4])
      || (gvec[5] + gvec[0] == 0.0 && gvec[4] <= 0.0)) return false;

   if (std::fabs(gvec[3] + gvec[4] + gvec[5] + gvec[0] + gvec[1]) <= delta
      && 2.0 * (gvec[0] + gvec[4]) + gvec[5] > 0.0) return false;

   return true;
}

// g456dist: distance allowing cell-preserving sign changes in g4, g5, g6
inline double G456dist(const double* v1, const double* v2) {
   double xdot = 0.0;
   for (int ii = 0; ii < 6; ++ii) {
      const double vtemp = v1[ii] - v2[ii];
      xdot = xdot + vtemp * vtemp;
   }
   double mn = FMin(0.0, v1[3] * v2[3] + v1[4] * v2[4]);
   mn = FMin(mn, v1[3] * v2[3] + v1[5] * v2[5]);
   mn = FMin(mn, v1[4] * v2[4] + v1[5] * v2[5]);
   // The argument is mathematically >= 0 but can round to a tiny negative
   // number for nearly equal vectors.  The Fortran takes the square root
   // without the clamp, and the resulting NaN can make NCDIST NaN and
   // silently drop an exact fit; this is the one deliberate change from it.
   return std::sqrt(FMax(0.0, xdot + 4.0 * mn));
}

// g123dist: also allowing permutations of g1, g2, g3
inline double G123dist(const double* v1, const double* v2) {
   double vtemp[6];
   for (int i = 0; i < 6; ++i) vtemp[i] = v2[i];
   // 123
   double d = G456dist(v1, vtemp);
   // 213
   vtemp[0] = v2[1];
   vtemp[1] = v2[0];
   vtemp[3] = v2[4];
   vtemp[4] = v2[3];
   d = FMin(d, G456dist(v1, vtemp));
   // 231
   vtemp[1] = v2[2];
   vtemp[2] = v2[0];
   vtemp[4] = v2[5];
   vtemp[5] = v2[3];
   d = FMin(d, G456dist(v1, vtemp));
   // 321
   vtemp[0] = v2[2];
   vtemp[1] = v2[1];
   vtemp[3] = v2[5];
   vtemp[4] = v2[4];
   d = FMin(d, G456dist(v1, vtemp));
   // 312
   vtemp[2] = v2[1];
   vtemp[1] = v2[0];
   vtemp[5] = v2[4];
   vtemp[4] = v2[3];
   d = FMin(d, G456dist(v1, vtemp));
   // 132
   vtemp[0] = v2[0];
   vtemp[1] = v2[2];
   vtemp[3] = v2[3];
   vtemp[4] = v2[5];
   d = FMin(d, G456dist(v1, vtemp));
   return d;
}

// NEAR2RED: like NEARRED, but also produces vout, a nearby reduced vector,
// and dist, the distance from gvec to vout
inline bool Near2Red(const double* gvec, const double delta, double* vout, double& dist) {
   bool near2red = true;
   const double xdelta = delta * 1.0e-6;

   for (int ii = 0; ii < 6; ++ii) vout[ii] = gvec[ii];

   if (gvec[0] < -xdelta
      || gvec[1] < -xdelta
      || gvec[2] < -xdelta
      || gvec[0] > gvec[1] + xdelta
      || gvec[1] > gvec[2] + xdelta) {
      if (gvec[0] < 0.0) vout[0] = 0.0;
      if (gvec[1] < 0.0) vout[1] = 0.0;
      if (gvec[2] < 0.0) vout[2] = 0.0;
      if (vout[2] > FMax(vout[0], vout[1])) {
         if (vout[1] < vout[0]) {
            vout[1] = (vout[0] + vout[1]) / 2.0;
            vout[0] = vout[1];
         }
      }
      else if (vout[0] < FMin(vout[1], vout[2])) {
         if (vout[2] < vout[1]) {
            vout[2] = (vout[1] + vout[2]) / 2.0;
            vout[1] = vout[2];
         }
      }
      else {
         vout[0] = (vout[0] + vout[1] + vout[2]) / 3.0;
         vout[1] = vout[0];
         vout[2] = vout[0];
      }
   }

   double s456 = 1.0;
   if (gvec[3] <= xdelta || gvec[4] <= xdelta || gvec[5] <= xdelta) {
      s456 = -1.0;
      if (gvec[3] > 0.0) vout[3] = 0.0;
      if (gvec[4] > 0.0) vout[4] = 0.0;
      if (gvec[5] > 0.0) vout[5] = 0.0;
   }

   if (std::fabs(gvec[3]) > std::fabs(gvec[1]) + xdelta
      || std::fabs(gvec[4]) > std::fabs(gvec[0]) + xdelta
      || std::fabs(gvec[5]) > std::fabs(gvec[0]) + xdelta) {
      vout[3] = s456 * (FMin(std::fabs(gvec[1]), std::fabs(vout[3])));
      vout[4] = s456 * (FMin(std::fabs(gvec[0]), std::fabs(vout[4])));
      vout[5] = s456 * (FMin(std::fabs(gvec[0]), std::fabs(vout[5])));
   }

   if (gvec[3] + gvec[4] + gvec[5] + std::fabs(gvec[0]) + std::fabs(gvec[1]) + xdelta < 0.0) {
      vout[5] = -vout[0] - vout[1] - vout[3] - vout[4];
   }

   if (!(delta > 0.0)) {
      if ((gvec[3] == gvec[1] && 2.0 * gvec[4] < gvec[5])
         || (gvec[3] + gvec[1] == 0.0 && gvec[5] <= 0.0)
         || (gvec[4] == gvec[0] && 2.0 * gvec[3] < gvec[5])
         || (gvec[4] + gvec[0] == 0.0 && gvec[5] <= 0.0)
         || (gvec[5] == gvec[0] && 2.0 * gvec[3] < gvec[4])
         || (gvec[5] + gvec[0] == 0.0 && gvec[4] <= 0.0)) near2red = false;

      if (std::fabs(gvec[3] + gvec[4] + gvec[5] + gvec[0] + gvec[1]) <= xdelta
         && 2.0 * (gvec[0] + gvec[4]) + gvec[5] > 0.0) near2red = false;
   }

   dist = G456dist(gvec, vout);
   if (dist > delta) near2red = false;
   return near2red;
}

// MKNORM: put a G6 vector into standard presentation; m is the matrix used
inline void MkNorm(const double* vi, int* m, double* vout, const double delta) {
   double vin[6];
   int mat[36];
   int m1[36];
   for (int i = 0; i < 6; ++i) vin[i] = vi[i];
   Iuntmn(6, m);
   int ncycle = 0;
   bool again = false;
   do {
      ncycle = ncycle + 1;
      again = false;
      Izeros(36, mat);
      if ((std::fabs(vin[0]) > std::fabs(vin[1]) + delta)
         || (vin[0] == vin[1] && delta < 1.0e-6
            && std::fabs(vin[3]) > std::fabs(vin[4]) + delta)) {
         mat[2 - 1] = 1;
         mat[7 - 1] = 1;
         mat[15 - 1] = 1;
         mat[23 - 1] = 1;
         mat[28 - 1] = 1;
         mat[36 - 1] = 1;
         again = true;
      }
      else if ((std::fabs(vin[1]) > std::fabs(vin[2]) + delta)
         || (vin[1] == vin[2] && delta < 1.0e-6
            && std::fabs(vin[4]) > std::fabs(vin[5]) + delta)) {
         mat[1 - 1] = 1;
         mat[14 - 1] = 1;
         mat[9 - 1] = 1;
         mat[22 - 1] = 1;
         mat[35 - 1] = 1;
         mat[30 - 1] = 1;
         again = true;
      }

      if (again) {
         Imim6(mat, m, m1);
         Icpyvn(36, m1, m);
         Imv6(vin, mat, vout);
         Cpyvn(6, vout, vin);
      }
   } while (again && ncycle < 4);

   int numneg = 0;
   int nzero = 0;
   bool pppmmm = true;
   for (int i = 4; i <= 6; ++i) {
      if (vin[i - 1] < 1.0e-10) {
         pppmmm = !pppmmm;
         numneg = numneg + 1;
      }
      if (std::fabs(vin[i - 1]) < 1.0e-10) nzero = nzero + 1;
   }
   if (nzero > 0) pppmmm = false;
   Iuntmn(6, mat);
   if (pppmmm && numneg != 0) {
      for (int i = 4; i <= 6; ++i) {
         if (vin[i - 1] < 1.0e-10) mat[6 * (i - 1) + i - 1] = -1;
      }
   }
   if ((!pppmmm) && numneg != 3) {
      for (int i = 4; i <= 6; ++i) {
         if (vin[i - 1] >= 1.0e-10) mat[6 * (i - 1) + i - 1] = -1;
      }
   }
   Imim6(mat, m, m1);
   Icpyvn(36, m1, m);
   Imv6(vin, mat, vout);
   Cpyvn(6, vout, vin);
}

//=============================================================================
// Binary trees for nearest-neighbor search (near6.for and NEAR.FOR)
// tree is indexed exactly as the Fortran TREE(1..MXTREE); element 0 is unused
//=============================================================================

// TRELEN / TREELN_N
inline double Trelen(const double* a, const double* b) {
   double sum = 0.0;
   for (int i = 0; i < 6; ++i) sum = sum + (a[i] - b[i]) * (a[i] - b[i]);
   return std::sqrt(sum);
}

// BLDTRE (near6.for)
inline void Bldtre(double* tree, const double* x, const int idin) {
   const int kLink = 1;
   const int kRmax = 2;
   const int kId = 3;
   const int kChild = 4;
   const int nodsiz = 4 + 6;
   int ipoint = 2;
   int ifree = 0;
   if (tree[1] > 0.0) ifree = FortranInt(tree[1]);
   else ifree = 2;
   for (;;) {
      if (tree[ipoint] == 0.0) {
         ipoint = ifree;
         tree[ipoint] = -1.0;
         tree[ipoint + kLink] = -1.0;
         tree[ipoint + kId] = idin;
         Cpyvn(6, x, &tree[ipoint + kChild]);
         tree[1] = ifree + nodsiz;
         return;
      }
      else if (tree[ipoint] == -1.0) {
         tree[ipoint] = ifree;
         tree[ifree + kLink] = -1.0;
         tree[ifree + kRmax] = -1.0;
         tree[ifree + kId] = idin;
         Cpyvn(6, x, &tree[ifree + kChild]);
         ifree = ifree + nodsiz;
         tree[1] = ifree;
         return;
      }
      else {
         const int iright = FortranInt(tree[ipoint]);
         const double dl = Trelen(x, &tree[ipoint + kChild]);
         const double dr = Trelen(x, &tree[iright + kChild]);
         if (dr > dl) {
            if (tree[ipoint + kLink] <= 0.0) {
               tree[ipoint + kRmax] = dl;
               tree[ipoint + kLink] = ifree;
               ipoint = ifree;
            }
            else {
               tree[ipoint + kRmax] = FMax(dl, tree[ipoint + kRmax]);
               ipoint = FortranInt(tree[ipoint + kLink]);
            }
         }
         else {
            if (tree[iright + kLink] <= 0.0) {
               tree[iright + kRmax] = dr;
               tree[iright + kLink] = ifree;
               ipoint = ifree;
            }
            else {
               tree[iright + kRmax] = FMax(dr, tree[iright + kRmax]);
               ipoint = FortranInt(tree[iright + kLink]);
            }
         }
      }
   }
}

// NEARST (near6.for): index of the nearest stored vector within radmax, or 0
inline int Nearst(const double* tree, const double* x, const double radmax) {
   const int kLink = 1;
   const int kRmax = 2;
   const int kChild = 4;
   const int kRight = 111;
   const int kLeft = 112;
   const int kEnd = 113;
   std::vector<int> istak(1001, 0);
   int istkp = 0;
   int ip = 0;
   int ipoint = 2;
   double curmin = radmax;
   int dir = kLeft;
   for (;;) {
      if (tree[ipoint] == 0.0) {
         dir = kEnd;
      }
      else if (dir == kRight) {
         const int iright = FortranInt(tree[ipoint]);
         const double dr = Trelen(&tree[iright + kChild], x);
         if (dr < curmin) {
            curmin = dr;
            ip = iright + kChild;
         }
         if (tree[iright + kLink] <= 0.0) {
            dir = kEnd;
         }
         else if (tree[iright + kRmax] + curmin > dr) {
            ipoint = FortranInt(tree[iright + kLink]);
            dir = kLeft;
         }
         else {
            dir = kEnd;
         }
      }
      else {
         dir = kLeft;
         if (tree[ipoint] > 0.0) {
            istkp = istkp + 1;   // STACK
            if (static_cast<size_t>(istkp) >= istak.size()) istak.resize(2 * istak.size());
            istak[static_cast<size_t>(istkp)] = ipoint;
         }
         const double dl = Trelen(&tree[ipoint + kChild], x);
         if (dl < curmin) {
            curmin = dl;
            ip = ipoint + kChild;
         }
         if (tree[ipoint + kLink] <= 0.0) {
            dir = kEnd;
         }
         else if (tree[ipoint + kRmax] < 0.0) {
            dir = kEnd;
         }
         else if (tree[ipoint + kRmax] + curmin > dl) {
            ipoint = FortranInt(tree[ipoint + kLink]);
         }
         else {
            dir = kEnd;
         }
      }
      if (dir == kEnd) {
         if (istkp > 0) {   // IUNSTK
            ipoint = istak[static_cast<size_t>(istkp)];
            istkp = istkp - 1;
         }
         else {
            ipoint = 0;
         }
         if (ipoint <= 0) break;
         dir = kRight;
      }
   }
   return ip;
}

// BLDTRE_N (NEAR.FOR)
inline void BldtreN(double* tree, const double* x, const int idin) {
   const int kLink = 1;
   const int kRmax = 2;
   const int kId = 3;
   const int kChild = 4;
   const int nodsiz = 4 + 6;
   int ipoint = 2;
   int ifree = 0;
   if (tree[1] > 0.0) ifree = FortranInt(tree[1]);
   else ifree = 2;
   tree[ifree] = 0.0;
   for (;;) {
      if (tree[ipoint] == 0.0) {
         ipoint = ifree;
         tree[ipoint] = -1.0;
         tree[ipoint + kLink] = -1.0;
         tree[ipoint + kId] = idin;
         Cpyvn(6, x, &tree[ipoint + kChild]);
         tree[1] = ifree + nodsiz;
         return;
      }
      else if (tree[ipoint] == -1.0) {
         tree[ipoint] = ifree;
         tree[ifree + kLink] = -1.0;
         tree[ifree + kRmax] = -1.0;
         tree[ifree + kId] = idin;
         Cpyvn(6, x, &tree[ifree + kChild]);
         ifree = ifree + nodsiz;
         tree[1] = ifree;
         return;
      }
      else {
         const int iright = FortranInt(tree[ipoint]);
         const double dl = Trelen(x, &tree[ipoint + kChild]);
         const double dr = Trelen(x, &tree[iright + kChild]);
         if (dr > dl) {
            if (tree[ipoint + kLink] <= 1.0e-20) {
               tree[ipoint + kRmax] = dl;
               tree[ipoint + kLink] = ifree;
               ipoint = ifree;
            }
            else {
               tree[ipoint + kRmax] = FMax(dl, tree[ipoint + kRmax]);
               ipoint = FortranInt(tree[ipoint + kLink]);
            }
         }
         else {
            if (tree[iright + kLink] <= 1.0e-20) {
               tree[iright + kRmax] = dr;
               tree[iright + kLink] = ifree;
               ipoint = ifree;
            }
            else {
               tree[iright + kRmax] = FMax(dr, tree[iright + kRmax]);
               ipoint = FortranInt(tree[iright + kLink]);
            }
         }
      }
   }
}

// NEARST_N (NEAR.FOR)
inline int NearstN(const double* tree, const double* x, const double radmax) {
   const int kLink = 1;
   const int kRmax = 2;
   const int kChild = 4;
   const int kRight = 111;
   const int kLeft = 112;
   const int kEnd = 113;
   std::vector<int> istak(1001, 0);
   int istkp = 0;
   int ip = 0;
   int ipoint = 2;
   double curmin = radmax;
   int dir = kLeft;
   if (tree[1] <= 0.0) return ip;
   for (;;) {
      if (tree[ipoint] == 0.0) {
         dir = kEnd;
      }
      else if (dir == kRight) {
         const int iright = FortranInt(tree[ipoint]);
         const double dr = Trelen(&tree[iright + kChild], x);
         if (dr < curmin) {
            curmin = dr;
            ip = iright + kChild;
         }
         if (tree[iright + kLink] <= 1.0e-20) {
            dir = kEnd;
         }
         else if (tree[iright + kRmax] + curmin > dr) {
            ipoint = FortranInt(tree[iright + kLink]);
            dir = kLeft;
         }
         else {
            dir = kEnd;
         }
      }
      else {
         dir = kLeft;
         if (tree[ipoint] > 0.0) {
            istkp = istkp + 1;   // TRSTCK_N
            if (static_cast<size_t>(istkp) >= istak.size()) istak.resize(2 * istak.size());
            istak[static_cast<size_t>(istkp)] = ipoint;
         }
         const double dl = Trelen(&tree[ipoint + kChild], x);
         if (dl < curmin) {
            curmin = dl;
            ip = ipoint + kChild;
         }
         if (tree[ipoint + kLink] <= 1.0e-20) {
            dir = kEnd;
         }
         else if (tree[ipoint + kRmax] < 0.0) {
            dir = kEnd;
         }
         else if (tree[ipoint + kRmax] + curmin > dl) {
            ipoint = FortranInt(tree[ipoint + kLink]);
         }
         else {
            dir = kEnd;
         }
      }
      if (dir == kEnd) {
         if (istkp > 0) {   // IUNSTK_N
            ipoint = istak[static_cast<size_t>(istkp)];
            istkp = istkp - 1;
         }
         else {
            ipoint = 0;
         }
         if (ipoint <= 0) break;
         dir = kRight;
      }
   }
   return ip;
}

//=============================================================================
// MKGAOL.FOR: distances in the Niggli cone
//=============================================================================

// Work arrays for bdmaps/bdfmaps of one vector
struct BoundaryMaps {
   double vecs[6 * 24];       // vecs(6,24)
   double dists[24 * 15];     // dists(24,15)
   double pgs[6 * 24 * 15];   // pgs(6,24,15)
   double mpgs[6 * 24 * 15];  // mpgs(6,24,15)
   double fdists[24 * 5];     // fdists(24,5)
   double fpgs[6 * 24 * 5];   // fpgs(6,24,5)
   double fmpgs[6 * 24 * 6];  // fmpgs(6,24,6)
};

// bdmaps: map a G6 vector onto the boundaries after the 24-way unfolding
inline void Bdmaps(const double* gvec, BoundaryMaps& b) {
   const BoundaryTables t = GetBoundaryTables();
   for (int ii = 1; ii <= 24; ++ii) {
      double* v = &b.vecs[6 * (ii - 1)];
      Cpyvn(6, gvec, v);
      if (ii >= 7 && ii <= 18) v[5] = -v[5];
      if ((ii >= 7 && ii <= 12) || (ii >= 19)) v[4] = -v[4];
      if (ii >= 13) v[3] = -v[3];
      int jj = (ii - 1) % 6;
      double xtemp = 0.0;
      if (jj == 2 || jj == 3) {
         xtemp = v[0];
         v[0] = v[1];
         v[1] = xtemp;
         xtemp = v[3];
         v[3] = v[4];
         v[4] = xtemp;
      }
      if (jj == 1 || jj >= 4) {
         xtemp = v[1];
         v[1] = v[2];
         v[2] = xtemp;
         xtemp = v[4];
         v[4] = v[5];
         v[5] = xtemp;
      }
      if (jj == 4) {
         xtemp = v[0];
         v[0] = v[1];
         v[1] = xtemp;
         xtemp = v[3];
         v[3] = v[4];
         v[4] = xtemp;
      }
      if (jj == 3 || jj == 5) {
         xtemp = v[1];
         v[1] = v[2];
         v[2] = xtemp;
         xtemp = v[4];
         v[4] = v[5];
         v[5] = xtemp;
      }
      double* d = &b.dists[ii - 1];   // d[24 * (k - 1)] is dists(ii,k)
      d[24 * 0] = std::fabs(v[1] - v[0]) / std::sqrt(2.0);
      d[24 * 1] = std::fabs(v[2] - v[1]) / std::sqrt(2.0);
      d[24 * 2] = std::fabs(v[3]);
      d[24 * 3] = std::fabs(v[4]);
      d[24 * 4] = std::fabs(v[5]);
      d[24 * 5] = std::fabs(v[1] - v[3]) / std::sqrt(2.0);
      d[24 * 6] = std::fabs(v[1] - v[3]) / std::sqrt(2.0);
      d[24 * 7] = std::fabs(v[1] + v[3]) / std::sqrt(2.0);
      d[24 * 8] = std::fabs(v[0] - v[4]) / std::sqrt(2.0);
      d[24 * 9] = std::fabs(v[0] - v[4]) / std::sqrt(2.0);
      d[24 * 10] = std::fabs(v[0] + v[4]) / std::sqrt(2.0);
      d[24 * 11] = std::fabs(v[0] - v[5]) / std::sqrt(2.0);
      d[24 * 12] = std::fabs(v[0] - v[5]) / std::sqrt(2.0);
      d[24 * 13] = std::fabs(v[0] + v[5]) / std::sqrt(2.0);
      d[24 * 14] = std::fabs(v[0] + v[1] + v[3] + v[4] + v[5]) / std::sqrt(5.0);
      for (jj = 1; jj <= 15; ++jj) {
         double* pg = &b.pgs[6 * (ii - 1) + 144 * (jj - 1)];
         Rmv6(v, &t.prj[36 * (jj - 1)], pg);
         Imv6(pg, &t.ms[36 * (jj - 1)], &b.mpgs[6 * (ii - 1) + 144 * (jj - 1)]);
      }
   }
}

inline double Square(const double x) {
   return x * x;
}

// bdfmaps: map onto the face-diagonal/body-diagonal intersections
// (bdmaps must be called first, to generate vecs)
inline void Bdfmaps(BoundaryMaps& b) {
   const BoundaryTables t = GetBoundaryTables();
   double pgtemp[6];
   for (int ii = 1; ii <= 24; ++ii) {
      const double* v = &b.vecs[6 * (ii - 1)];
      double* d = &b.fdists[ii - 1];   // d[24 * (k - 1)] is fdists(ii,k)
      d[24 * 3] = std::sqrt(Square(v[0] - v[5]) + Square(v[1] - v[3])) / std::sqrt(2.0);
      d[24 * 4] = std::sqrt(Square(v[0] - v[4]) + Square(v[1] - v[3])) / std::sqrt(2.0);
      d[24 * 0] = std::sqrt(2.0 * Square(v[5] + v[4] + v[0]) + 3.0 * Square(v[3] + v[1])) / std::sqrt(6.0);
      d[24 * 1] = std::sqrt(2.0 * Square(v[5] + v[3] + v[1]) + 3.0 * Square(v[4] + v[0])) / std::sqrt(6.0);
      d[24 * 2] = std::sqrt(2.0 * Square(v[4] + v[3] + v[1]) + 3.0 * Square(v[5] + v[0])) / std::sqrt(6.0);
      for (int jj = 1; jj <= 3; ++jj) {
         double* pg = &b.fpgs[6 * (ii - 1) + 144 * (jj - 1)];
         Rmv6(v, &t.prj[36 * (22 + jj - 1)], pg);
         Imv6(pg, &t.ms[36 * (jj * 3 + 5 - 1)], &b.fmpgs[6 * (ii - 1) + 144 * (jj - 1)]);
      }
      Rmv6(v, &t.prj[36 * (6 - 1)], pgtemp);
      Rmv6(pgtemp, &t.prj[36 * (12 - 1)], &b.fpgs[6 * (ii - 1) + 144 * 3]);
      Rmv6(pgtemp, &t.prj[36 * (9 - 1)], &b.fpgs[6 * (ii - 1) + 144 * 4]);
      Imv6(&b.fpgs[6 * (ii - 1) + 144 * 3], &t.ms[36 * (12 - 1)], &b.fmpgs[6 * (ii - 1) + 144 * 3]);
      Imv6(&b.fpgs[6 * (ii - 1) + 144 * 4], &t.ms[36 * (6 - 1)], &b.fmpgs[6 * (ii - 1) + 144 * 4]);
      Imv6(&b.fpgs[6 * (ii - 1) + 144 * 4], &t.ms[36 * (9 - 1)], &b.fmpgs[6 * (ii - 1) + 144 * 5]);
   }
}

// One NCEDIST shortcut through a pair of boundary points
inline double ShortcutDist(const double ncedist, const double d1, const double d2,
   const double* p1, const double* p2) {
   return FMin(ncedist, std::sqrt(Square(d1 + d2) + Square(G456dist(p1, p2))));
}

// NCEDIST: distance between two points in the Niggli cone following the
// embedding paths to the 15 boundaries
inline double Ncedist(const double* gvec1, const double* gvec2) {
   static const int jord[15] = { 1, 2, 9, 10, 11, 6, 7, 8, 12, 13, 14, 3, 4, 5, 15 };
   static const int jord2[15] = { 1, 2, 11, 10, 9, 8, 7, 6, 14, 13, 12, 3, 4, 5, 15 };
   std::vector<BoundaryMaps> maps(2);
   BoundaryMaps& b1 = maps[0];
   BoundaryMaps& b2 = maps[1];
   Bdmaps(gvec1, b1);
   Bdfmaps(b1);
   Bdmaps(gvec2, b2);
   Bdfmaps(b2);

   double ncedist = G123dist(gvec1, gvec2);

   for (int i1 = 1; i1 <= 24; ++i1) {
      for (int ix2 = 1; ix2 <= 24; ++ix2) {
         const int i2 = (i1 + ix2 - 2) % 24 + 1;
         for (int jx1 = 1; jx1 <= 15; ++jx1) {
            const int j1 = jord[jx1 - 1];
            const double d1 = b1.dists[(i1 - 1) + 24 * (j1 - 1)];
            if (d1 < ncedist) {
               const int jx2 = jx1;
               const int j2 = jord2[jx2 - 1];
               const double* pg1 = &b1.pgs[6 * (i1 - 1) + 144 * (j1 - 1)];
               const double* mpg1 = &b1.mpgs[6 * (i1 - 1) + 144 * (j1 - 1)];
               const double d2 = b2.dists[(i2 - 1) + 24 * (j2 - 1)];
               const double* pg2 = &b2.pgs[6 * (i2 - 1) + 144 * (j2 - 1)];
               const double* mpg2 = &b2.mpgs[6 * (i2 - 1) + 144 * (j2 - 1)];
               if (j1 == j2) {
                  if (d1 + d2 < ncedist) {
                     double dpg1pg2 = G456dist(pg1, pg2);
                     dpg1pg2 = FMin(dpg1pg2, G456dist(pg1, mpg2));
                     dpg1pg2 = FMin(dpg1pg2, G456dist(mpg1, pg2));
                     dpg1pg2 = FMin(dpg1pg2, G456dist(mpg1, mpg2));
                     ncedist = FMin(ncedist, std::sqrt(Square(d1 + d2) + Square(dpg1pg2)));
                  }
               }
               else {
                  const double d2j1 = b2.dists[(i2 - 1) + 24 * (j1 - 1)];
                  const double* pg2j1 = &b2.pgs[6 * (i2 - 1) + 144 * (j1 - 1)];
                  if (d1 + d2j1 < ncedist) {
                     const double dpg1pg2 = G456dist(pg1, pg2j1);
                     ncedist = FMin(ncedist, std::sqrt(Square(d1 + d2j1) + Square(dpg1pg2)));
                  }
                  if (d1 + d2 < ncedist) {
                     const double dpg1pg2 = G456dist(pg1, mpg2);
                     ncedist = FMin(ncedist, std::sqrt(Square(d1 + d2) + Square(dpg1pg2)));
                  }
               }
            }
         }

         const double* f1 = &b1.fdists[i1 - 1];   // f1[24 * (k - 1)] is fdists1(i1,k)
         const double* f2 = &b2.fdists[i2 - 1];
         const int o1 = 6 * (i1 - 1);
         const int o2 = 6 * (i2 - 1);
         // fpgs(1,i,k) is &fpgs[o + 144 * (k - 1)], likewise fmpgs
         // 69
         if (f1[24 * 4] + f2[24 * 4] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 4], f2[24 * 4], &b1.fpgs[o1 + 144 * 4], &b2.fpgs[o2 + 144 * 4]);
         if (f1[24 * 4] + f2[24 * 0] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 4], f2[24 * 0], &b1.fpgs[o1 + 144 * 4], &b2.fmpgs[o2 + 144 * 0]);
         if (f1[24 * 4] + f2[24 * 1] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 4], f2[24 * 1], &b1.fpgs[o1 + 144 * 4], &b2.fmpgs[o2 + 144 * 1]);
         if (f1[24 * 0] + f2[24 * 4] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 0], f2[24 * 4], &b1.fmpgs[o1 + 144 * 0], &b2.fpgs[o2 + 144 * 4]);
         if (f1[24 * 1] + f2[24 * 4] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 1], f2[24 * 4], &b1.fmpgs[o1 + 144 * 1], &b2.fpgs[o2 + 144 * 4]);
         // 6C
         if (f1[24 * 3] + f2[24 * 3] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 3], f2[24 * 3], &b1.fpgs[o1 + 144 * 3], &b2.fpgs[o2 + 144 * 3]);
         if (f1[24 * 3] + f2[24 * 2] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 3], f2[24 * 2], &b1.fpgs[o1 + 144 * 3], &b2.fmpgs[o2 + 144 * 2]);
         if (f1[24 * 2] + f2[24 * 3] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 2], f2[24 * 3], &b1.fmpgs[o1 + 144 * 2], &b2.fpgs[o2 + 144 * 3]);
         // 8F
         if (f1[24 * 0] + f2[24 * 0] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 0], f2[24 * 0], &b1.fpgs[o1 + 144 * 0], &b2.fpgs[o2 + 144 * 0]);
         if (f1[24 * 0] + f2[24 * 4] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 0], f2[24 * 4], &b1.fpgs[o1 + 144 * 0], &b2.fmpgs[o2 + 144 * 4]);
         if (f1[24 * 4] + f2[24 * 0] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 4], f2[24 * 0], &b1.fmpgs[o1 + 144 * 4], &b2.fpgs[o2 + 144 * 0]);
         // BF
         if (f1[24 * 1] + f2[24 * 1] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 1], f2[24 * 1], &b1.fpgs[o1 + 144 * 1], &b2.fpgs[o2 + 144 * 1]);
         if (f1[24 * 1] + f2[24 * 4] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 1], f2[24 * 4], &b1.fpgs[o1 + 144 * 1], &b2.fmpgs[o2 + 144 * 5]);
         if (f1[24 * 4] + f2[24 * 1] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 4], f2[24 * 1], &b1.fmpgs[o1 + 144 * 5], &b2.fpgs[o2 + 144 * 1]);
         // EF
         if (f1[24 * 2] + f2[24 * 2] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 2], f2[24 * 2], &b1.fpgs[o1 + 144 * 2], &b2.fpgs[o2 + 144 * 2]);
         if (f1[24 * 2] + f2[24 * 3] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 2], f2[24 * 3], &b1.fpgs[o1 + 144 * 2], &b2.fmpgs[o2 + 144 * 3]);
         if (f1[24 * 3] + f2[24 * 2] < ncedist)
            ncedist = ShortcutDist(ncedist, f1[24 * 3], f2[24 * 2], &b1.fmpgs[o1 + 144 * 3], &b2.fpgs[o2 + 144 * 2]);
      }
   }
   return ncedist;
}

// NCDIST
inline double Ncdist(const double* gv1, const double* gv2) {
   return Ncedist(gv1, gv2);
}

// GENSEEDS: project gvec onto each of the 15 boundaries.  A projection is a
// good seed if it is nearly reduced and within 3.5 times the error box ge.
inline void GenSeeds(const double* gvec, const double* ge, double* seeds,
   double* seeddist, bool* goodseed) {
   const BoundaryTables t = GetBoundaryTables();
   double vtemp[6];
   double dred = 0.0;
   const double gerr = Anorm(6, ge);

   Rmv6(gvec, &t.prjperp[36 * (19 - 1)], vtemp);
   const double boundary67 = Anorm(6, vtemp);
   Rmv6(gvec, &t.prjperp[36 * (20 - 1)], vtemp);
   const double boundary9A = Anorm(6, vtemp);
   Rmv6(gvec, &t.prjperp[36 * (21 - 1)], vtemp);
   const double boundaryCD = Anorm(6, vtemp);

   for (int ip = 1; ip <= 15; ++ip) {
      double* seed = &seeds[6 * (ip - 1)];
      Rmv6(gvec, &t.prj[36 * (ip - 1)], seed);
      Rmv6(gvec, &t.prjperp[36 * (ip - 1)], vtemp);
      double a = Anorm(6, vtemp);
      if (((gvec[3] - 1.0e-6 * std::sqrt(gvec[1] * gvec[2]))
         * (gvec[4] - 1.0e-6 * std::sqrt(gvec[0] * gvec[1]))
         * (gvec[5] - 1.0e-6 * std::sqrt(gvec[0] * gvec[2]))
         <= 0.0
         && (ip == 6 || ip == 7 || ip == 9 || ip == 10 || ip == 12 || ip == 13))
         || ((gvec[3] - 1.0e-6 * std::sqrt(gvec[1] * gvec[2]))
            * (gvec[4] - 1.0e-6 * std::sqrt(gvec[0] * gvec[2]))
            * (gvec[5] - 1.0e-6 * std::sqrt(gvec[0] * gvec[2]))
            > 0.0
            && (ip == 8 || ip == 11 || ip == 14 || ip == 15))) {
         if (ip == 6 || ip == 7 || ip == 8) {
            Rmv6(gvec, &t.prj[36 * (16 - 1)], seed);
            Rmv6(gvec, &t.prjperp[36 * (16 - 1)], vtemp);
         }
         if (ip >= 9 && ip <= 14) {
            Rmv6(gvec, &t.prj[36 * (17 - 1)], seed);
            Rmv6(gvec, &t.prjperp[36 * (17 - 1)], vtemp);
         }
         if (ip == 15) {
            Rmv6(gvec, &t.prj[36 * (18 - 1)], seed);
            Rmv6(gvec, &t.prjperp[36 * (18 - 1)], vtemp);
         }
         a = Anorm(6, vtemp);
      }
      if (ip == 6 && gvec[4] <= gvec[5] && gvec[4] > 0.0) {
         a = boundary67;
      }
      else if (ip == 7 && gvec[4] >= gvec[5] && gvec[5] > 0.0) {
         a = boundary67;
      }
      else if (ip == 9 && gvec[3] <= gvec[5] && gvec[3] > 0.0) {
         a = boundary9A;
      }
      else if (ip == 10 && gvec[3] >= gvec[5] && gvec[5] > 0.0) {
         a = boundary9A;
      }
      else if (ip == 12 && gvec[3] <= gvec[4] && gvec[3] > 0.0) {
         a = boundaryCD;
      }
      else if (ip == 13 && gvec[3] >= gvec[4] && gvec[4] > 0.0) {
         a = boundaryCD;
      }

      seeddist[ip - 1] = a;
      goodseed[ip - 1] = NearRed(seed, 1.0e-6);
      // A seed on g4=0, g5=0 or g6=0 projected from a +++ vector has mixed
      // signs.  Its reduced (---) form is M_ip applied to it, and MKGAOL adds
      // that image, so keep the seed unchanged.
      if (!goodseed[ip - 1] && ip >= 3 && ip <= 5) {
         Imv6(seed, &t.ms[36 * (ip - 1)], vtemp);
         goodseed[ip - 1] = NearRed(vtemp, 1.0e-6);
      }
      if (!goodseed[ip - 1]) {
         goodseed[ip - 1] = Near2Red(seed, gerr, vtemp, dred);
         Cpyvn(6, vtemp, seed);
      }

      for (int i = 0; i < 6; ++i) {
         if (std::fabs(gvec[i] - seed[i]) > 3.5 * ge[i]) goodseed[ip - 1] = false;
      }
   }
}

//=============================================================================
// The program: input, reduction, searches and reports
//=============================================================================

// Options normally set by INPCEL
struct RunOptions {
   char modec = ' ';            // ' ', 'I', 'B' (or '-', '.' before prompting)
   bool embdist = false;        // report embedding distance
   bool combmode = false;       // unconstrained iterative (MKREFL) search
   bool ncbmode = true;         // Niggli cone boundary (MKGAOL) search
   bool htmlout = false;        // HTML markup
   bool quitflg = false;        // quit after this pass
   bool compact = false;        // limit the output to the input and results
   std::string title = std::string(100, ' ');   // CHARACTER*100 TITLE
};

class Program {
public:
   Program(std::ostream& os, std::istream* is)
      : m_out(os)
      , m_tree(static_cast<size_t>(MXTREE) + 1, 0.0)
      , m_v(6 * static_cast<size_t>(NVMAX), 0.0)
      , m_vdist(static_cast<size_t>(NVMAX) + 1, 0.0)
      , m_ivb(static_cast<size_t>(NVMAX) + 1, 0)
   {
      if (is != nullptr) m_in.reset(new FortranInput(*is));
      BuildProjectors();
   }

   FortranOutput& Out() { return m_out; }

   // PROGRAM RED: the whole BGAOL program, reading its usual input.
   // Returns 0, or 2 after a Fortran run-time input error.
   int Run() {
      int status = 0;
      try {
         ListOut banner;
         banner.Ch(";   ");    // 2H; is written as a 4 character Hollerith item
         for (int i = 1; i <= 35; ++i) banner.Ch("*+");
         m_out.Record(banner);
         m_out.Record(ListOut().Ch(";   ").Ch("nproj = ").In(m_nproj));

         for (;;) {
            if (m_opt.quitflg) break;
            char latsym = ' ';
            double cv[6] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
            double ce[6] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
            if (!InpCel(latsym, cv, ce)) break;
            if (latsym == 'Q') break;
            AnalyzeCell(latsym, cv, ce);
         }
      }
      catch (const StopException&) {
      }
      catch (const InputError& e) {
         m_out.Finish();
         std::cerr << "Fortran runtime error: " << e.what() << std::endl;
         status = 2;
      }
      m_out.Finish();
      return status;
   }

   // Check and echo one cell supplied directly (not read from the input),
   // as INPCEL would, then analyze it.  cv is a, b, c, alpha, beta, gamma
   // in degrees (or a G6 vector when latsym is 'V'); ce holds their errors.
   // Returns false if the cell was rejected or the analysis stopped.
   bool AnalyzeSuppliedCell(char latsym, const double* cvIn, const double* ceIn,
      const RunOptions& options) {
      double cv[6];
      double ce[6];
      Cpyvn(6, cvIn, cv);
      Cpyvn(6, ceIn, ce);
      m_opt = options;
      if (latsym >= 'a' && latsym <= 'z') latsym = static_cast<char>(latsym - 'a' + 'A');
      try {
         m_out.Record(ListOut().Ch("; Lattice symbol ").Ch(latsym));
         if (!OkCell(latsym, cv)) return false;
         Wlabv6("; CELL a,b,c,alpha,beta,gamma  ", cv);
         Wlabv6("; CELL errors ", ce);
         CheckRhombohedral(latsym, cv);
         AnalyzeCell(latsym, cv, ce);
      }
      catch (const StopException&) {
         return false;
      }
      catch (const InputError&) {
         return false;
      }
      return true;
   }

private:
   //--------------------------------------------------------------------------
   // BLDPRJ
   //--------------------------------------------------------------------------
   void BuildProjectors() {
      const ProjectorTables t = GetProjectorTables();
      m_nproj = 0;
      for (int i = 1; i <= MAXPRJ; ++i) {
         if (t.ngtype[i - 1] != 0) {
            m_nproj = m_nproj + 1;
            m_itdesg[m_nproj - 1] = t.ngtype[i - 1];
            m_chrlat[m_nproj - 1] = t.lattyp[i - 1];
            m_pjnorm[m_nproj - 1] = t.pjnorm[i - 1];
            for (int ii = 0; ii < 36; ++ii) {
               m_prj[36 * (m_nproj - 1) + ii] = t.projct[36 * (i - 1) + ii];
            }
         }
      }
   }

   //--------------------------------------------------------------------------
   // Output routines
   //--------------------------------------------------------------------------

   // WLABV6: a label and a 6-vector, trailing blanks removed
   void Wlabv6(const std::string& label, const double* vec) {
      double xvec[6];
      for (int i = 0; i < 6; ++i) {
         xvec[i] = vec[i];
         if (std::fabs(xvec[i]) < 5.0e-5) xvec[i] = 0.0;
      }
      bool big = false;
      for (int i = 0; i < 6; ++i) {
         if (vec[i] > 9999.9989) big = true;
         if (vec[i] < -999.9989) big = true;
      }
      std::string buffer = label;
      for (int i = 0; i < 6; ++i) {
         if (i == 3) buffer += "  ";
         buffer += " ";
         buffer += big ? FmtG(xvec[i], 12, 3) : FmtF(xvec[i], 8, 3);
      }
      size_t len = buffer.size();
      while (len > 1 && (buffer[len - 1] == ' ' || buffer[len - 1] == '\t')) --len;
      m_out.Record(buffer.substr(0, len));
   }

   // WRCELL
   void Wrcell(const double* c, const double* ce) {
      double cx[6];
      double cxe[6];
      double sum = 0.0;
      bool bigc = false;
      bool bigcerr = false;
      for (int i = 0; i < 6; ++i) {
         if (c[i] > 999999.9989) bigc = true;
         if (c[i] < -99999.9989) bigc = true;
         if (ce[i] > 999.9989) bigcerr = true;
         if (ce[i] < -99.9989) bigcerr = true;
         cx[i] = c[i];
         cxe[i] = std::fabs(ce[i]);
         if (std::fabs(cx[i]) < 1.0e-11) cx[i] = 0.0;
         if (std::fabs(cxe[i]) < 1.0e-11) cxe[i] = 0.0;
         sum = sum + std::fabs(ce[i]);
      }

      if (sum == 0.0) {
         std::string s = "; ";
         if (bigc) {
            for (int i = 0; i < 6; ++i) s += " " + FmtG(cx[i], 12, 3);
         }
         else {
            s += " ";
            for (int i = 0; i < 6; ++i) s += FmtF(cx[i], 12, 3);
         }
         m_out.Record(s);
      }
      else {
         for (int i = 0; i < 6; ++i) {
            if (bigc) {
               if (bigcerr) {
                  if (cxe[i] > 0.0) m_out.Record(";  " + FmtG(cx[i], 12, 3) + "  " + FmtG(cxe[i], 10, 3));
                  else m_out.Record(";  " + FmtG(cx[i], 12, 3));
               }
               else {
                  if (cxe[i] > 0.0) m_out.Record(";  " + FmtG(cx[i], 12, 3) + "  " + FmtF(cxe[i], 9, 3));
                  else m_out.Record(";  " + FmtG(cx[i], 12, 3));
               }
            }
            else {
               if (bigcerr) {
                  // the Fortran format here really is (2H: ,1X,F12.3,2X,G10.3)
                  if (cxe[i] > 0.0) m_out.Record(":  " + FmtF(cx[i], 12, 3) + "  " + FmtG(cxe[i], 10, 3));
                  else m_out.Record(";  " + FmtF(cx[i], 12, 3));
               }
               else {
                  if (ce[i] > 0.0) m_out.Record(";  " + FmtF(cx[i], 12, 3) + "  " + FmtF(cxe[i], 9, 3));
                  else m_out.Record(";  " + FmtF(cx[i], 12, 3));
               }
            }
         }
      }
      m_out.Record("");
   }

   // WRVEC6
   void Wrvec6(const double* v, const double* ve) {
      double sum = 0.0;
      bool bigv = false;
      bool bigverr = false;
      for (int i = 0; i < 6; ++i) {
         if (v[i] > 999999999.9989) bigv = true;
         if (v[i] < -99999999.9989) bigv = true;
         if (ve[i] > 9999999.9989) bigverr = true;
         if (ve[i] < -9999999.9989) bigverr = true;
         sum = sum + std::fabs(ve[i]);
      }

      if (sum == 0.0) {
         std::string s = ";  ";
         for (int i = 0; i < 6; ++i) s += bigv ? FmtG(v[i], 13, 3) : FmtF(v[i], 13, 3);
         m_out.Record(s);
      }
      else {
         for (int i = 0; i < 6; ++i) {
            const std::string a = bigv ? FmtG(v[i], 13, 3) : FmtF(v[i], 13, 3);
            const std::string b = bigverr ? FmtG(ve[i], 11, 3) : FmtF(ve[i], 11, 3);
            m_out.Record(";  " + a + "   " + b);
         }
      }
      m_out.Record("");
   }

   // WRSIZE
   void Wrsize(const double size, const double errsiz, const double ratio) {
      m_out.Record("; INPUT VECTOR SIZE AND ERROR AND RATIO "
         + std::string(" ") + FmtG(size, 12, 2)
         + std::string(" ") + FmtG(errsiz, 12, 2)
         + std::string(" ") + FmtG(ratio, 12, 2));
   }

   // E3 matrix, written by columns as ((M(I,J),I=1,3),J=1,3) with 3F10.3 per line
   void WriteE3Matrix(const double* m3) {
      for (int j = 0; j < 3; ++j) {
         m_out.Record("; " + Blanks(12) + FmtF(m3[3 * j], 10, 3)
            + FmtF(m3[3 * j + 1], 10, 3) + FmtF(m3[3 * j + 2], 10, 3));
      }
   }

   //--------------------------------------------------------------------------
   // Routines that can write messages or stop
   //--------------------------------------------------------------------------

   // CHKVEC
   void Chkvec(const double* v) {
      int nbad = 0;
      for (int i = 1; i <= 3; ++i) {
         if (v[i - 1] <= 0.0) {
            m_out.Record(ListOut().Ch(" BAD VECTOR, I=").In(i).Ch(" ").Re(v[i - 1]));
            nbad = nbad + 1;
         }
      }
      if (nbad > 0) throw StopException();
   }

   // G6TOC: G6 vector -> cell (degrees)
   void G6toc(const double* g, double* c) {
      const double rad = 180.0 / 4.0 / std::atan(1.0);
      for (int i = 1; i <= 3; ++i) {
         if (g[i - 1] <= 0.0) {
            m_out.Record(ListOut().Ch(" G(I)<=0, I=").In(i).Ch("  ").Re(g[i - 1]));
         }
      }
      for (int i = 0; i < 3; ++i) c[i] = std::sqrt(g[i]);
      double ac = 0.5 * g[3] / c[1] / c[2];
      if (std::fabs(ac) <= 1.0) {
         c[3] = rad * std::acos(ac);
      }
      else {
         c[3] = 0.0;
         m_out.Record(ListOut().Ch(" ARG>1.0 C(4) ").Re(ac).Re(1.0 - std::fabs(ac)));
      }
      ac = 0.5 * g[4] / c[0] / c[2];
      if (std::fabs(ac) <= 1.0) {
         c[4] = rad * std::acos(ac);
      }
      else {
         c[4] = 0.0;
         m_out.Record(ListOut().Ch(" ARG>1.0 C(5) ").Re(ac).Re(1.0 - std::fabs(ac)));
      }
      ac = 0.5 * g[5] / c[0] / c[1];
      if (std::fabs(ac) <= 1.0) {
         c[5] = rad * std::acos(ac);
      }
      else {
         c[5] = 0.0;
         m_out.Record(ListOut().Ch(" ARG>1.0 C(6) ").Re(ac).Re(1.0 - std::fabs(ac)));
      }
   }

   // CTOG6: cell and errors -> G6 vector and errors
   static void Ctog6(const double* cv, const double* cve, double* g, double* ge,
      double& size, double& errsiz, double& ratio) {
      const double rad = std::atan2(0.0, -1.0) / 180.0;
      double cosi[3];
      double c[6];
      double ce[6];
      for (int i = 0; i < 6; ++i) {
         c[i] = cv[i];
         ce[i] = cve[i];
      }
      for (int i = 3; i < 6; ++i) {
         c[i] = c[i] * rad;
         ce[i] = ce[i] * rad;
      }
      for (int i = 1; i <= 3; ++i) {
         const int j = i + 3;
         g[i - 1] = c[i - 1] * c[i - 1];
         cosi[j - 4] = std::cos(c[j - 1]);
         if (c[i - 1] != 0.0) g[j - 1] = 2.0 * c[0] * c[1] * c[2] * cosi[j - 4] / c[i - 1];
         else g[j - 1] = 0.0;
         ge[i - 1] = 2.0 * std::fabs(c[i - 1] * ce[i - 1]);
      }
      for (int i = 1; i <= 3; ++i) {
         const int j = i + 3;
         int i1 = 0;
         int i2 = 0;
         if (j == 4) {
            i1 = 2;
            i2 = 3;
         }
         else if (j == 5) {
            i1 = 1;
            i2 = 3;
         }
         else {
            i1 = 1;
            i2 = 2;
         }
         ge[j - 1] = 2.0 * std::sqrt(g[i1 - 1] * Square(cosi[j - 4] * ce[i2 - 1])
            + g[i2 - 1] * Square(cosi[j - 4] * ce[i1 - 1])
            + g[i1 - 1] * g[i2 - 1] * Square(std::sin(c[j - 1]) * ce[j - 1]));
      }
      size = 0.0;
      errsiz = 0.0;
      for (int i = 0; i < 6; ++i) {
         size = size + g[i] * g[i];
         errsiz = errsiz + ge[i] * ge[i];
      }
      size = std::sqrt(size);
      errsiz = std::sqrt(errsiz);
      ratio = errsiz / size;
   }

   // MKPRIM: matrix taking the centered G6 vector to a primitive one
   void MkPrim(const char latsym, const double* gin, double* m1, double* gout) {
      double m[36];
      const double gsize = Anorm(6, gin);
      const double gerr = gsize * 5.0e-2;
      Zeros(36, m);
      bool primitiveR = false;

      if (latsym == 'P' || latsym == 'V') {
         Runtmn(6, m);
      }
      else if (latsym == 'I') {
         m[1 - 1] = 1.0;
         m[8 - 1] = 1.0;
         for (int i = 13; i <= 18; ++i) m[i - 1] = 0.25;
         m[20 - 1] = 1.0;
         m[22 - 1] = 0.5;
         m[24 - 1] = 0.5;
         m[25 - 1] = 1.0;
         m[29 - 1] = 0.5;
         m[30 - 1] = 0.5;
         m[36 - 1] = 1.0;
      }
      else if (latsym == 'F') {
         m[1 - 1] = 0.25;
         m[2 - 1] = 0.25;
         m[6 - 1] = 0.25;
         m[7 - 1] = 0.25;
         m[9 - 1] = 0.25;
         m[11 - 1] = 0.25;
         m[14 - 1] = 0.25;
         m[15 - 1] = 0.25;
         m[16 - 1] = 0.25;
         m[21 - 1] = 0.5;
         for (int i = 22; i <= 24; ++i) m[i - 1] = 0.25;
         m[26 - 1] = 0.5;
         for (int i = 28; i <= 30; ++i) m[i - 1] = 0.25;
         m[31 - 1] = 0.5;
         for (int i = 34; i <= 36; ++i) m[i - 1] = 0.25;
      }
      else if (latsym == 'A') {
         m[1 - 1] = 1.0;
         m[8 - 1] = 1.0;
         m[14 - 1] = 0.25;
         m[15 - 1] = 0.25;
         m[16 - 1] = 0.25;
         m[20 - 1] = 1.0;
         m[22 - 1] = 0.5;
         m[29 - 1] = 0.5;
         m[30 - 1] = 0.5;
         m[36 - 1] = 1.0;
      }
      else if (latsym == 'B') {
         m[1 - 1] = 1.0;
         m[8 - 1] = 1.0;
         m[13 - 1] = 0.25;
         m[15 - 1] = 0.25;
         m[17 - 1] = 0.25;
         m[22 - 1] = 0.5;
         m[24 - 1] = 0.5;
         m[25 - 1] = 1.0;
         m[29 - 1] = 0.5;
         m[36 - 1] = 1.0;
      }
      else if (latsym == 'C') {
         m[1 - 1] = 1.0;
         m[7 - 1] = 0.25;
         m[8 - 1] = 0.25;
         m[12 - 1] = 0.25;
         m[15 - 1] = 1.0;
         m[22 - 1] = 0.5;
         m[23 - 1] = 0.5;
         m[29 - 1] = 1.0;
         m[31 - 1] = 1.0;
         m[36 - 1] = 0.5;
      }
      else if (latsym == 'R' || latsym == 'H') {
         if (latsym == 'R') {
            // For R, as distinct from H, detect primitive R cases
            if (std::fabs(gin[0] - gin[1]) < gerr) {
               // (r,r,?,?,?,?)
               if (std::fabs(gin[3] - gin[4]) < gerr
                  && std::fabs(gin[4] - gin[5]) < gerr) {
                  // (r,r,?,s,s,s), (r,r,?,-s,-s,-s)
                  if (std::fabs(gin[3] - gin[0]) < gerr
                     || std::fabs(gin[1] - gin[2]) < gerr) {
                     // (r,r,s,r,r,r), (r,r,r,s,s,s), (r,r,r,-s,-s,-s)
                     Runtmn(6, m);
                     m_out.Record(ListOut().Ch("Treated non-hexagonal R as P"));
                     primitiveR = true;
                  }
               }
            }
            if (!primitiveR && std::fabs(gin[1] - gin[2]) < gerr) {
               if (std::fabs(3.0 * gin[4] / 2.0 + gin[0]) < gerr
                  && std::fabs(3.0 * gin[5] / 2.0 + gin[0]) < gerr
                  && std::fabs(3.0 * (gin[3] + gin[1]) - gin[0]) < gerr) {
                  Runtmn(6, m);
                  m_out.Record(ListOut().Ch("Treated non-hexagonal R as P"));
                  primitiveR = true;
               }
            }
         }
         if (!primitiveR) {
            // from Andrews and Bernstein, 1988
            m[1 - 1] = 1.0 / 9.0;
            m[2 - 1] = 1.0 / 9.0;
            m[3 - 1] = 1.0 / 9.0;
            m[4 - 1] = 1.0 / 9.0;
            m[5 - 1] = -1.0 / 9.0;
            m[6 - 1] = -1.0 / 9.0;

            m[7 - 1] = 4.0 / 9.0;
            m[8 - 1] = 1.0 / 9.0;
            m[9 - 1] = 1.0 / 9.0;
            m[10 - 1] = 1.0 / 9.0;
            m[11 - 1] = 2.0 / 9.0;
            m[12 - 1] = 2.0 / 9.0;

            m[13 - 1] = 1.0 / 9.0;
            m[14 - 1] = 4.0 / 9.0;
            m[15 - 1] = 1.0 / 9.0;
            m[16 - 1] = -2.0 / 9.0;
            m[17 - 1] = -1.0 / 9.0;
            m[18 - 1] = 2.0 / 9.0;

            m[19 - 1] = -4.0 / 9.0;
            m[20 - 1] = -4.0 / 9.0;
            m[21 - 1] = 2.0 / 9.0;
            m[22 - 1] = -1.0 / 9.0;
            m[23 - 1] = 1.0 / 9.0;
            m[24 - 1] = -5.0 / 9.0;

            m[25 - 1] = 2.0 / 9.0;
            m[26 - 1] = -4.0 / 9.0;
            m[27 - 1] = 2.0 / 9.0;
            m[28 - 1] = -1.0 / 9.0;
            m[29 - 1] = -2.0 / 9.0;
            m[30 - 1] = 1.0 / 9.0;

            m[31 - 1] = -4.0 / 9.0;
            m[32 - 1] = 2.0 / 9.0;
            m[33 - 1] = 2.0 / 9.0;
            m[34 - 1] = 2.0 / 9.0;
            m[35 - 1] = 1.0 / 9.0;
            m[36 - 1] = 1.0 / 9.0;
         }
      }
      else {
         m_out.Record(ListOut().Ch(" DIDN-T FIND LATTICE SYMBOL ").Ch(latsym));
         throw StopException();
      }
      Cpyvn(36, m, m1);
      Rmv6(gin, m1, gout);
   }

   // REDUCE: Niggli reduction of vi (vout), with the matrix m
   void Reduce(const double* vi, int* m, double* vout, const double delta) {
      double vin[6];
      int m1[36];
      int m2[36];
      static const double zeros[6] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
      Cpyvn(6, vi, vin);
      int ncycle = 0;
      Iuntmn(6, m);
      bool again = false;

      do {
         // Convert to standard presentation, M is the matrix
         MkNorm(vin, m1, vout, delta);
         Cpyvn(6, vout, vin);
         Imim6(m1, m, m2);
         Icpyvn(36, m2, m);
         Iuntmn(6, m1);
         if (std::fabs(vin[3]) > std::fabs(vin[1]) + delta) {
            m1[14 - 1] = 1;
            m1[16 - 1] = FortranInt(-Dsign(1.0, vin[3]));
            m1[20 - 1] = FortranInt(-2.0 * Dsign(1.0, vin[3]));
            m1[30 - 1] = m1[16 - 1];
            again = true;
            Imim6(m1, m, m2);
            Icpyvn(36, m2, m);
            Imv6(vin, m1, vout);
         }
         else if (std::fabs(vin[4]) > std::fabs(vin[0]) + delta) {
            m1[13 - 1] = 1;
            m1[17 - 1] = FortranInt(-Dsign(1.0, vin[4]));
            m1[24 - 1] = m1[17 - 1];
            m1[25 - 1] = 2 * m1[17 - 1];
            again = true;
            Imim6(m1, m, m2);
            Icpyvn(36, m2, m);
            Imv6(vin, m1, vout);
         }
         else if (std::fabs(vin[5]) > std::fabs(vin[0]) + delta) {
            m1[7 - 1] = 1;
            m1[12 - 1] = FortranInt(-Dsign(1.0, vin[5]));
            m1[23 - 1] = m1[12 - 1];
            m1[31 - 1] = 2 * m1[12 - 1];
            again = true;
            Imim6(m1, m, m2);
            Icpyvn(36, m2, m);
            Imv6(vin, m1, vout);
         }
         else if (vin[3] + vin[4] + vin[5] + std::fabs(vin[0]) + std::fabs(vin[1]) + delta < 0.0) {
            for (int i = 13; i <= 18; ++i) m1[i - 1] = 1;
            m1[20 - 1] = -2;
            m1[22 - 1] = -1;
            m1[24 - 1] = -1;
            m1[25 - 1] = -2;
            m1[29 - 1] = -1;
            m1[30 - 1] = -1;
            again = true;
            Imim6(m1, m, m2);
            Icpyvn(36, m2, m);
            Imv6(vin, m1, vout);
         }
         else if ((std::fabs(vin[3] - vin[1]) <= delta
            && 2.0 * vin[4] - delta < vin[5])
            || (std::fabs(vin[3] + vin[1]) <= delta
               && vin[5] - delta <= 0.0)) {
            m1[14 - 1] = 1;
            m1[20 - 1] = 2;
            m1[29 - 1] = -1;
            if (vin[3] <= delta) {
               m1[16 - 1] = 1;
               m1[30 - 1] = -1;
               m1[36 - 1] = -1;
            }
            else {
               m1[16 - 1] = -1;
               m1[22 - 1] = -1;
               m1[30 - 1] = 1;
            }
            again = true;
            Imim6(m1, m, m2);
            Icpyvn(36, m2, m);
            Imv6(vin, m1, vout);
         }
         else if ((std::fabs(vin[4] - vin[0]) <= delta
            && 2.0 * vin[3] - delta < vin[5])
            || (std::fabs(vin[4] + vin[0]) <= delta
               && vin[5] - delta <= 0.0)) {
            m1[13 - 1] = 1;
            m1[22 - 1] = -1;
            m1[25 - 1] = 2;
            if (vin[4] <= delta) {
               m1[17 - 1] = 1;
               m1[24 - 1] = -1;
               m1[36 - 1] = -1;
            }
            else {
               m1[17 - 1] = -1;
               m1[29 - 1] = -1;
               m1[24 - 1] = 1;
            }
            again = true;
            Imim6(m1, m, m2);
            Icpyvn(36, m2, m);
            Imv6(vin, m1, vout);
         }
         else if ((std::fabs(vin[5] - vin[0]) <= delta
            && 2.0 * vin[3] - delta < vin[4])
            || (std::fabs(vin[5] + vin[0]) <= delta
               && vin[4] - delta <= 0.0)) {
            m1[7 - 1] = 1;
            m1[31 - 1] = 2;
            m1[22 - 1] = -1;
            if (vin[5] <= delta) {
               m1[12 - 1] = 1;
               m1[23 - 1] = -1;
               m1[29 - 1] = -1;
            }
            else {
               m1[12 - 1] = -1;
               m1[23 - 1] = 1;
               m1[36 - 1] = -1;
            }
            again = true;
            Imim6(m1, m, m2);
            Icpyvn(36, m2, m);
            Imv6(vin, m1, vout);
         }
         else if (std::fabs((vin[3] + vin[4] + vin[5]
            + std::fabs(vin[0]) + std::fabs(vin[1]))) <= delta
            && (2.0 * (std::fabs(vin[0]) + vin[4]) + vin[5] > delta)) {
            for (int i = 13; i <= 18; ++i) m1[i - 1] = 1;
            m1[20 - 1] = 2;
            m1[24 - 1] = 1;
            m1[25 - 1] = 2;
            m1[30 - 1] = 1;
            again = true;
            Imim6(m1, m, m2);
            Icpyvn(36, m2, m);
            Imv6(vin, m1, vout);
         }
         else {
            again = false;
            Cpyvn(6, vin, vout);
         }

         MkNorm(vout, m1, vin, delta);
         Imim6(m1, m, m2);
         Icpyvn(36, m2, m);
         Cpyvn(6, vin, vout);

         if (vin[0] < 0.0 || vin[1] < 0.0 || vin[2] < 0.0) {
            m_out.Record(ListOut().Ch(" NEG. SQ. AXIS ").In(ncycle));
            Wrvec6(vin, zeros);
            Wrvec6(vout, zeros);
            ReadPause();
         }

         ncycle = ncycle + 1;
      } while (ncycle < 25 && again);
   }

   // The READ (*,*) in REDUCE that pauses after a negative squared axis
   void ReadPause() {
      if (!m_in || m_in->Skip() == ReadStatus::End) {
         throw InputError("End of file");
      }
   }

   // OKCELL
   bool OkCell(const char latsym, double* cv) {
      static const char symlst[18] = { 'P', 'A', 'B', 'C', 'I', 'F', 'R', 'H', 'V',
         'p', 'a', 'b', 'c', 'i', 'f', 'r', 'h', 'v' };
      bool okcell = true;

      // input lattice type was "V", expect that it's a vector
      if (latsym == 'V') {
         double v[6];
         Cpyvn(6, cv, v);
         G6toc(v, cv);
      }

      if (cv[3] > 175.0 || cv[4] > 175.0 || cv[5] > 175.0) {
         m_out.Record(ListOut().Ch(" SOME LATTICE ANGLES ARE GREATER THAN 175.0 DEGREES"));
         m_out.Record(ListOut().Ch(" THIS IS PROBABLY INCORRECT"));
         if (cv[3] > 179.9 || cv[4] > 179.9 || cv[5] > 179.9) okcell = false;
      }

      if (cv[3] < 5.0 || cv[4] < 5.0 || cv[5] < 5.0) {
         m_out.Record(ListOut().Ch(" SOME LATTICE ANGLES ARE LESS THAN 5.0 DEGREES"));
         m_out.Record(ListOut().Ch(" THIS IS PROBABLY INCORRECT"));
         if (cv[3] < 1.0e-1 || cv[4] < 1.0e-1 || cv[5] < 1.0e-1) okcell = false;
      }

      bool found = false;
      for (int i = 0; i < 18; ++i) {
         if (latsym == symlst[i]) {
            found = true;
            break;
         }
      }
      if (!found) {
         m_out.Record(ListOut().Ch(" XTAL CLASS SYMBOL ").Ch(latsym).Ch(" IS NOT IMPLEMENTED"));
         okcell = false;
      }

      if (cv[3] >= cv[4] + cv[5]) {
         m_out.Record(ListOut().Ch(" ERROR, ALPHA EXCEEDS BETA PLUS GAMMA"));
         okcell = false;
      }
      if (cv[4] >= cv[3] + cv[5]) {
         m_out.Record(ListOut().Ch(" ERROR, BETA EXCEEDS ALPHA PLUS GAMMA"));
         okcell = false;
      }
      if (cv[5] >= cv[3] + cv[4]) {
         m_out.Record(ListOut().Ch(" ERROR, GAMMA EXCEEDS ALPHA PLUS GAMMA"));
         okcell = false;
      }

      if (cv[3] + cv[4] + cv[5] > 355.0) {
         m_out.Record(ListOut().Ch(" THE SUM OF THE ANGLES EXCEEDS 355 DEGREES "));
         m_out.Record(ListOut().Ch(" THIS IS PROBABLY INCORRECT"));
         if (cv[3] + cv[4] + cv[5] > 360.0 - 1.0e-4) okcell = false;
      }

      for (int i = 0; i < 3; ++i) {
         if (cv[i] < 1.0e-4) {
            m_out.Record(ListOut().Ch(" THE AXIAL LENGTHS MUST EXCEED 1.0D-4)"));
            okcell = false;
         }
      }
      return okcell;
   }

   // The end of INPCEL: an R cell with nearly equal angles is treated as P
   void CheckRhombohedral(char& latsym, const double* cv) {
      if (latsym == 'R'
         && std::fabs(FMax(FMax(cv[3], cv[4]), cv[5]) - FMin(FMin(cv[3], cv[4]), cv[5])) < 20.0) {
         latsym = 'P';
         m_out.Record(ListOut().Ch("Treated non-hexagonal R as P"));
      }
   }

   // Read a Y/N answer: READ (*,'(A1)',END=2000) YN
   bool ReadYesNo(char& yn) {
      std::string line;
      if (m_in->ReadA(1, line) == ReadStatus::End) return false;
      yn = line[0];
      m_out.Record(ListOut().Ch(yn));
      return true;
   }

   // INPCEL: read the parameters for a run.  Returns false at end of input.
   bool InpCel(char& latsym, double* cv, double* ce) {
      RunOptions& o = m_opt;
      bool inpcel = true;
      o.embdist = false;
      o.combmode = false;
      o.ncbmode = true;
      o.htmlout = false;
      o.quitflg = false;
      o.compact = false;
      o.modec = ' ';
      o.title = std::string(100, ' ');
      std::string inputline;

      for (;;) {
         m_out.Record(ListOut().Ch("; BGAOL"));
         m_out.NonAdvance("");
         if (m_in->ReadA(102, inputline) == ReadStatus::End) break;
         latsym = inputline[0];

         if (latsym == ';') {
            m_out.Record(inputline);
            continue;
         }

         if (inputline.compare(0, 5, "MODEC") == 0 || inputline.compare(0, 5, "modec") == 0) {
            o.modec = inputline[6];
            if (o.modec == 'b') o.modec = 'B';
            if (o.modec == 'i') o.modec = 'I';
            m_out.Record(ListOut().Ch("; MODEC ").Ch(o.modec));
            continue;
         }

         if (inputline.compare(0, 5, "TITLE") == 0 || inputline.compare(0, 5, "title") == 0) {
            o.title = inputline.substr(6, 96) + Blanks(4);
            m_out.Record(ListOut().Ch("; TITLE ").Ch(o.title));
            continue;
         }

         if (inputline.compare(0, 4, "HELP") == 0 || inputline.compare(0, 4, "help") == 0) {
            WriteHelp(inputline[4] == '+');
            continue;
         }

         if (inputline.compare(0, 7, "COMPACT") == 0 || inputline.compare(0, 7, "compact") == 0) {
            o.compact = true;
            m_out.Record(ListOut().Ch("; COMPACT "));
            continue;
         }

         if (o.modec == 'I' || o.modec == 'i') {
            o.modec = 'I';
            o.combmode = true;
            o.ncbmode = false;
         }
         if (o.modec == 'B' || o.modec == 'b') {
            o.modec = 'B';
            o.combmode = false;
            o.ncbmode = true;
         }
         if (latsym >= 'a' && latsym <= 'z') latsym = static_cast<char>(latsym - 'a' + 'A');
         if (latsym == 'X' || latsym == 'Q') break;
         m_out.Record(ListOut().Ch("; Lattice symbol ").Ch(latsym));
         m_out.NonAdvance("");
         if (m_in->ReadReals(cv, 6) == ReadStatus::End) break;
         inpcel = OkCell(latsym, cv);
         if (!inpcel) continue;
         Wlabv6("; CELL a,b,c,alpha,beta,gamma  ", cv);

         m_out.NonAdvance(" ");
         if (m_in->ReadReals(ce, 6) == ReadStatus::End) break;
         Wlabv6("; CELL errors ", ce);

         if (o.modec != 'I' && o.modec != 'i' && o.modec != 'B' && o.modec != 'b' && o.modec != ' ') {
            if (o.modec == '.') o.quitflg = true;
            char yn = ' ';
            bool more = true;
            m_out.NonAdvance(" Print embedding distances (Y/N): ");
            more = ReadYesNo(yn);
            if (more) {
               o.embdist = (yn == 'y' || yn == 'Y');
               m_out.NonAdvance(" Combinatorial Search (Y/N): ");
               more = ReadYesNo(yn);
            }
            if (more) {
               o.combmode = (yn == 'y' || yn == 'Y');
               m_out.NonAdvance(" Niggli Cone Boundary Search (Y/N): ");
               more = ReadYesNo(yn);
            }
            if (more) {
               o.ncbmode = (yn == 'y' || yn == 'Y');
               m_out.NonAdvance(" HTML output (Y/N): ");
               more = ReadYesNo(yn);
            }
            if (more) {
               o.htmlout = (yn == 'y' || yn == 'Y');
            }
            o.modec = ' ';
            if (o.combmode && !o.ncbmode) o.modec = 'I';
            if (!o.combmode) o.modec = 'B';
         }

         CheckRhombohedral(latsym, cv);
         return inpcel;
      }
      latsym = 'Q';
      return false;
   }

   void WriteHelp(const bool more) {
      static const char* const brief[] = {
         "bgaol\\\\n",
         "[{\\\\n[;comment]}|",
         "{\\\\n[help]}|",
         "{\\\\n[help+]|",
         "{\\\\n[modec [' '|'I'|'i'|'B'|'b']*]|",
         "{\\\\n[compact]]*",
         "{\\\\n['X'|'x'|'Q'|'q'|'.']}",
         "<centering symbol>\\\\n",
         "<cell parameters a,b,c,alpha,beta,gamma>\\\\n",
         "<cell parameter errors>\\\\n" };
      static const char* const longer[] = {
         " ",
         "In simple terms, what this program does is to find",
         "the cells which are 'close' to the cell given, in",
         "order to help find the Bravais lattice of highest",
         "symmetry consistent with the cell.",
         " ",
         "A central problem in the solution of every crystal",
         "structure is to determine the correct Bravais",
         "lattice of the crystal. The Bravais lattices as",
         "they are usually listed are:",
         " ",
         " aP  triclinic (anorthic) primitive",
         " mP  monoclinic primitive",
         " mS  monoclinic side-centered (C-centered)",
         " oP  orthorhombic primitive",
         " oC  orthorhombic side-centered (C-centered)",
         " oF  orthorhombic face-centered",
         " oI  orthorhombic body-centered",
         " hP  hexagonal primitive",
         " hR  hexagonal rhombohedrally-centered",
         " tP  tetragonal primitive",
         " tI  tetragonal body-centered",
         " cP  cubic primitive",
         " cF  cubic face-centered",
         " cI  cubic body-centered" };
      for (size_t i = 0; i < sizeof brief / sizeof brief[0]; ++i) {
         m_out.Record(ListOut().Ch(brief[i]));
      }
      if (more) {
         for (size_t i = 0; i < sizeof longer / sizeof longer[0]; ++i) {
            m_out.Record(ListOut().Ch(longer[i]));
         }
      }
   }

   //--------------------------------------------------------------------------
   // MKREFL: candidate vectors from reflections and switches of GRED
   //--------------------------------------------------------------------------
   void MkRefl(const double ratio, int& nv, const double* gred) {
      const ReflectionTables t = GetReflectionTables();
      const int MXSWTC = 2;
      double vt[6];
      double vtt[6];
      for (size_t i = 1; i < m_tree.size(); ++i) m_tree[i] = 0.0;
      nv = 0;
      const double dmin = static_cast<double>(0.1f) * std::sqrt(Xdotvn(6, gred, gred)) * ratio;
      const double grmin = gred[0] * gred[0] + gred[1] * gred[1] + gred[2] * gred[2];
      m_out.Record(ListOut().Ch("; DMIN IN MKREFL ").Re(dmin));
      for (int icycle = 1; icycle <= MXSWTC + 1; ++icycle) {
         for (int irefl = 1; irefl <= 24; ++irefl) {
            Imv6(gred, &t.refl[36 * (irefl - 1)], vt);
            if (vt[0] * vt[0] + vt[1] * vt[1] + vt[2] * vt[2] < 20.0 * grmin) {
               int mxinnr = 1;
               if (icycle == 1) {
                  mxinnr = 1;
               }
               else {
                  mxinnr = 24;
                  Imv6(vt, &t.swtch[36 * (icycle - 2)], vtt);
                  Cpyvn(6, vtt, vt);
               }
               for (int jcycle = 1; jcycle <= MXSWTC + 1; ++jcycle) {
                  for (int inner = 1; inner <= mxinnr; ++inner) {
                     if (icycle > 1) {
                        Imv6(vt, &t.refl[36 * (inner - 1)], vtt);
                        Cpyvn(6, vtt, vt);
                        if (jcycle > 1) {
                           Imv6(vt, &t.swtch[36 * (jcycle - 2)], vtt);
                           Cpyvn(6, vtt, vt);
                        }
                     }
                     if (Nearst(m_tree.data(), vt, dmin) == 0) {
                        nv = nv + 1;
                        Bldtre(m_tree.data(), vt, nv);
                        Cpyvn(6, vt, V(nv));
                     }
                  }
               }
            }
         }
      }
      m_out.Record(ListOut().Ch("; NV IN MKREFL ").In(nv));
   }

   //--------------------------------------------------------------------------
   // MKGAOL: candidate vectors from walks across the Niggli cone boundaries
   //--------------------------------------------------------------------------
   void AddMappedSeed(const double* seed, const int i, const double* gred,
      const double gerr, const double radius, const int ivbNew, int& nv) {
      const BoundaryTables t = GetBoundaryTables();
      double vt[6];
      double vtred[6];
      double dred = 0.0;
      Imv6(seed, &t.ms[36 * (i - 1)], vt);
      const int nv1 = nv + 1;
      if (NearRed(vt, 1.0e-6)) {
         m_vdist[static_cast<size_t>(nv1)] = Ncdist(vt, gred);
         if (m_vdist[static_cast<size_t>(nv1)] < gerr
            && NearstN(m_tree.data(), vt, radius) == 0) {
            nv = nv + 1;
            BldtreN(m_tree.data(), vt, nv * 16 + i);
            Cpyvn(6, vt, V(nv));
            m_ivb[static_cast<size_t>(nv)] = ivbNew;
            if (m_vdist[static_cast<size_t>(nv)] < 1.0e-4) m_vdist[static_cast<size_t>(nv)] = 0.0;
         }
      }
      else {
         Near2Red(vt, gerr, vtred, dred);
         m_vdist[static_cast<size_t>(nv1)] = Ncdist(vtred, gred);
         if (m_vdist[static_cast<size_t>(nv1)] < gerr
            && NearstN(m_tree.data(), vtred, radius) == 0) {
            nv = nv + 1;
            BldtreN(m_tree.data(), vtred, nv * 16 + i);
            Cpyvn(6, vtred, V(nv));
            m_ivb[static_cast<size_t>(nv)] = 1;
            if (m_vdist[static_cast<size_t>(nv)] < 1.0e-4) m_vdist[static_cast<size_t>(nv)] = 0.0;
         }
      }
   }

   void MkGaol(int& nv, const double* gred, const double* ge, const double ratio) {
      double seeds[6 * 15];
      double seeddist[15];
      bool goodseed[15];
      double newge[6];

      // Generate seed points on each of the 15 boundaries
      GenSeeds(gred, ge, seeds, seeddist, goodseed);

      for (size_t i = 1; i < m_tree.size(); ++i) m_tree[i] = 0.0;

      nv = 0;
      double gerr = std::sqrt(Xdotvn(6, gred, gred)) * ratio;
      const double dmin = FMin(static_cast<double>(0.05f),
         static_cast<double>(0.1f) * std::sqrt(Xdotvn(6, gred, gred)) * ratio);
      const double grmin = gred[0] * gred[0] + gred[1] * gred[1] + gred[2] * gred[2];
      if (dmin > 999999999.9989) m_out.Record("; DMIN IN MKGOAL " + FmtG(dmin, 13, 3));
      else m_out.Record("; DMIN IN MKGOAL " + FmtF(dmin, 13, 3));

      // Populate the tree with the original cell and the nearby
      // neighbors on the boundary
      nv = nv + 1;
      BldtreN(m_tree.data(), gred, nv * 16);
      Cpyvn(6, gred, V(nv));
      int nexamined = nv;
      m_ivb[static_cast<size_t>(nv)] = 0;
      m_vdist[static_cast<size_t>(nv)] = 0.0;

      // Add the good seeds that are not duplicates to the tree, and for each
      // one apply the matrix for that boundary and if the image is nearly
      // reduced, add that as well.
      for (int i = 1; i <= 15; ++i) {
         if (goodseed[i - 1]) {
            const double* seed = &seeds[6 * (i - 1)];
            if (NearstN(m_tree.data(), seed, dmin) == 0) {
               nv = nv + 1;
               BldtreN(m_tree.data(), seed, nv * 16 + i);
               Cpyvn(6, seed, V(nv));
               m_ivb[static_cast<size_t>(nv)] = 1;
               m_vdist[static_cast<size_t>(nv)] = seeddist[i - 1];
               if (m_vdist[static_cast<size_t>(nv)] < 1.0e-4) m_vdist[static_cast<size_t>(nv)] = 0.0;
            }
            AddMappedSeed(seed, i, gred, gerr, dmin, 1, nv);
         }
      }

      for (int i = 0; i < 6; ++i) newge[i] = FMax(ge[i], dmin);

      // Now we have seeds to examine from nexamined+1 through NV.  In the
      // course of doing so, NV may increase.
      for (;;) {
         nexamined = nexamined + 1;
         if (nexamined > nv || nv > NVMAX - 31) {
            m_out.Record(ListOut().Ch(";  NV IN MKREFL ").In(nv));
            return;
         }
         const int ivbx = m_ivb[static_cast<size_t>(nexamined)];
         if (ivbx > 10) continue;

         for (int i = 0; i < 6; ++i) newge[i] = FMax(ge[i] / (PowI(1.414, ivbx)), dmin);

         gerr = std::sqrt(Xdotvn(6, newge, newge));

         GenSeeds(V(nexamined), newge, seeds, seeddist, goodseed);

         // Differs from the prior loop only in the distance calculation
         const double radius = dmin * (PowI(1.85, ivbx));
         for (int i = 1; i <= 15; ++i) {
            const double* seed = &seeds[6 * (i - 1)];
            if (goodseed[i - 1]
               && seed[0] * seed[0] + seed[1] * seed[1] + seed[2] * seed[2] < 10.0 * grmin) {
               if (NearstN(m_tree.data(), seed, radius) == 0) {
                  nv = nv + 1;
                  BldtreN(m_tree.data(), seed, nv * 16 + i);
                  Cpyvn(6, seed, V(nv));
                  m_ivb[static_cast<size_t>(nv)] = ivbx + 1;
                  m_vdist[static_cast<size_t>(nv)] = std::sqrt(seeddist[i - 1] * seeddist[i - 1]
                     + m_vdist[static_cast<size_t>(nexamined)] * m_vdist[static_cast<size_t>(nexamined)]);
                  if (m_vdist[static_cast<size_t>(nv)] < 1.0e-4) m_vdist[static_cast<size_t>(nv)] = 0.0;
               }
               AddMappedSeed(seed, i, gred, gerr, radius, ivbx + 1, nv);
            }
         }
      }
   }

   //--------------------------------------------------------------------------
   // The body of PROGRAM RED for one cell
   //--------------------------------------------------------------------------

   static std::string ItLabel(const int n) {
      return FmtI(n, 3);
   }

   void AnalyzeCell(const char latsym, const double* cv, const double* ce) {
      const RunOptions& o = m_opt;
      double g[6];
      double ge[6];
      double size = 0.0;
      double errsiz = 0.0;
      double ratio = 0.0;
      double mprim[36];
      double gout[6];
      double gred[6];
      double cred[6];
      double m3red[9];
      int mred[36];

      Ctog6(cv, ce, g, ge, size, errsiz, ratio);
      if (o.htmlout) {
         m_out.NonAdvance("</pre><table border=2><tr><td valign=top><pre>");
         m_out.NonAdvance("<span class=\"inner-pre\" style=\"font-size: 11px\">");
      }

      if (!o.compact) m_out.Record("; Input lattice type  " + std::string(1, latsym));
      if (o.htmlout) {
         m_out.Record(ListOut().Ch(" <a href=\"#results\">GO TO RESULTS</a>"));
         m_out.NonAdvance("</span></pre></td><td valign=top><pre>");
         m_out.NonAdvance("<span class=\"inner-pre\" style=\"font-size: 11px\">");
      }
      if (!o.compact) m_out.Record("; INPUT CELL AND ERRORS ");
      if (!o.compact) Wrcell(cv, ce);
      if (o.htmlout) {
         m_out.NonAdvance("</span></pre></td><td valign=top><pre>");
         m_out.NonAdvance("<span class=\"inner-pre\" style=\"font-size: 11px\">");
      }
      else {
         m_out.Record("");
      }
      if (!o.compact) m_out.Record(ListOut().Ch("; INPUT VECTOR AND ERRORS"));
      if (!o.compact) Wrvec6(g, ge);
      if (o.htmlout) {
         m_out.NonAdvance("</span></pre></td></tr><tr><td valign=top colspan=3><pre>");
         m_out.NonAdvance("<span class=\"inner-pre\" style=\"font-size: 11px\">");
      }
      else {
         if (!o.compact) m_out.Record("");
      }
      if (!o.compact) Wrsize(size, errsiz, ratio);
      MkPrim(latsym, g, mprim, gout);
      Dg6toe3(mprim, m3red);
      if (o.htmlout) {
         m_out.NonAdvance("</span></pre></td></tr><tr><td valign=top colspan=3><pre>");
         m_out.Record(ListOut().Ch("<span class=\"inner-pre\" style=\"font-size: 11px\">"));
      }
      else {
         if (!o.compact) m_out.Record("");
      }
      if (!o.compact) m_out.Record(ListOut().Ch("; E3 Centering Matrix:"));
      if (!o.compact) WriteE3Matrix(m3red);
      if (o.htmlout) {
         m_out.NonAdvance("</span></pre></td></tr><tr><td valign=top colspan=3><pre>");
         m_out.NonAdvance("<span class=\"inner-pre\" style=\"font-size: 11px\">");
      }
      else {
         if (!o.compact) m_out.Record("");
      }

      Chkvec(gout);
      Iuntmn(6, mred);
      Reduce(gout, mred, gred, 1.0e-6);
      Chkvec(gred);
      G6toc(gred, cred);
      size = std::sqrt(Xdotvn(6, gred, gred));

      errsiz = ratio * size;
      if (!o.htmlout) {
         m_out.Record("");
         m_out.Record(ListOut().Ch(o.title));
         m_out.Record("; REDUCED CELL  ");
      }
      Wlabv6("; Red. Cell   ", cred);
      Wlabv6("; Red. Vector ", gred);
      G6toe3(mred, m3red);
      if (!o.compact) m_out.Record(ListOut().Ch("; E3 Reduction Matrix:"));
      if (!o.compact) WriteE3Matrix(m3red);
      if (o.htmlout) {
         m_out.Record(ListOut().Ch("</pre></td></tr><tr></table><pre>"));
      }

      for (int modef = 1; modef <= 2; ++modef) {
         int nv = 0;
         if ((o.modec == ' ' || o.modec == 'I') && o.combmode && modef == 1) {
            if (!o.compact) m_out.Record(ListOut().Ch("; UNCONSTRAINED ITERATIVE MODE SEARCH"));
            MkRefl(ratio, nv, gred);
         }
         else if ((o.modec == ' ' || o.modec == 'B') && o.ncbmode && modef == 2) {
            if (!o.compact) m_out.Record(ListOut().Ch("; NIGGLI CONE BOUNDARY-CONSTRAINED SEARCH"));
            MkGaol(nv, gred, ge, ratio);
         }
         else {
            continue;
         }
         SearchAndReport(modef, nv, gred, size, errsiz);
      }
   }

   // Loops 4000 and 5000 of PROGRAM RED for one search mode
   void SearchAndReport(const int modef, const int nv, const double* gred,
      const double size, const double errsiz) {
      const RunOptions& o = m_opt;
      double p[36];
      double ap[36];
      double tg[6];
      double ag[6];
      double tgred[6];
      int tgmred[36];
      double vbest[6] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
      double cellOut[6];
      double matrix3[9];

      if (o.htmlout) {
         m_out.Record(ListOut().Ch("</pre>")
            .Ch("<div style=\"width:600px;height:160px;overflow:scroll;border:2px solid #0000FF;\">")
            .Ch("<pre>"));
      }

      for (int i = 1; i <= m_nproj; ++i) {
         m_best[i - 1] = -19191;
         m_reduced[i - 1] = false;
         m_nearreduced[i - 1] = false;
         double dbest = static_cast<double>(1.0e20f);
         for (int j = 0; j < 36; ++j) {
            p[j] = m_prj[36 * (i - 1) + j] / m_pjnorm[i - 1];
            ap[j] = -p[j];
         }
         for (int j = 1; j <= 36; j += 7) ap[j - 1] = 1.0 + ap[j - 1];

         for (int iv = 1; iv <= nv; ++iv) {
            const double* viv = V(iv);
            const bool amred = NearRed(viv, 1.0e-6);
            bool amnearred = NearRed(viv, FMin(0.5, errsiz / 2.0));
            if (amred) amnearred = true;
            Rmv6(viv, ap, ag);
            Rmv6(viv, p, tg);
            double dcurr = Xdotvn(6, ag, ag);
            if (modef == 2) dcurr = dcurr + m_vdist[static_cast<size_t>(iv)] * m_vdist[static_cast<size_t>(iv)];
            const int itd = m_itdesg[i - 1];
            if (((dcurr < dbest - 1.0e-10)
               || ((!m_reduced[i - 1]) && amred)
               || ((!m_nearreduced[i - 1]) && amnearred))
               && std::sqrt(dcurr) <= errsiz * 3.5
               && (tg[0] > 1.0 && tg[1] > 1.0 && tg[2] > 1.0
                  && (((tg[3] <= 1.0e-6 * std::sqrt(tg[1] * tg[2]))
                     && (tg[4] <= 1.0e-6 * std::sqrt(tg[0] * tg[2]))
                     && (tg[5] <= 1.0e-6 * std::sqrt(tg[0] * tg[1]))
                     && itd < 0)
                     || ((tg[3] >= -1.0e-6 * std::sqrt(tg[1] * tg[2]))
                        && (tg[4] >= -1.0e-6 * std::sqrt(tg[0] * tg[2]))
                        && (tg[5] >= -1.0e-6 * std::sqrt(tg[0] * tg[1]))
                        && itd > 0)))) {
               const double dtemp = Square(Distvn(6, gred, tg));
               dbest = Xdotvn(6, ag, ag);
               if (modef == 2) dbest = Square(Ncdist(gred, tg));
               if (dtemp < dbest) dbest = dtemp;
               if (o.embdist) {
                  Reduce(tg, tgmred, tgred, 0.0);
                  if (std::fabs(Ncdist(gred, tgred) - std::sqrt(dbest)) > 1.0e-8 && modef == 2) {
                     if (!o.compact) m_out.Record("; GRED  " + Fmt6F(gred, 10, 3));
                     if (!o.compact) m_out.Record("; TGRED " + Fmt6F(tgred, 10, 3));
                     if (!o.compact) {
                        m_out.Record(ListOut().Ch("; NCDIST, old dist, DELTA")
                           .Re(Ncdist(gred, tgred)).Re(std::sqrt(dbest))
                           .Re(-Ncdist(gred, tgred) + std::sqrt(dbest)));
                     }
                     if (!o.compact) m_out.Record("");
                  }
               }
               Cpyvn(6, tg, vbest);
               m_reduced[i - 1] = amred;
               m_nearreduced[i - 1] = amnearred;
            }
         }

         if (std::sqrt(dbest) > errsiz * 3.5) continue;
         if (std::sqrt(dbest) <= 999.0) {
            std::string sprefix = " NON";
            if (m_nearreduced[i - 1]) sprefix = "NEAR";
            if (m_reduced[i - 1]) sprefix = "    ";
            m_best[i - 1] = std::sqrt(dbest);
            // HTMLSTR(1:LHTMLSTR); the line is written only when not compact
            std::string htmlstr = " ";
            if (o.htmlout) {
               htmlstr = "<a name=IT_" + FmtI(std::abs(m_itdesg[i - 1]) + 100 * modef, 3) + "></a>";
            }
            const int itd = m_itdesg[i - 1];
            if (!o.compact) m_out.Record("");
            if (!o.compact) {
               m_out.Record("; " + htmlstr + FmtI(i, 3) + "  IT(" + FmtI(std::abs(itd), 2) + ")"
                  + (itd > 0 ? " +++" : " ---") + " " + sprefix + "REDUCED " + "  "
                  + m_chrlat[i - 1] + "  " + o.title);
            }
            if (!o.compact) {
               m_out.Record("; " + Blanks(6) + "G6 Distance: " + FmtG(m_best[i - 1], 12, 3)
                  + " " + " G6 Distance/Error: " + FmtG(m_best[i - 1] / errsiz, 12, 4));
            }
            if (!o.compact) Wlabv6(";         V=", vbest);
            G6toc(vbest, cellOut);
            if (!o.compact) Wlabv6(";       cell", cellOut);

            if (!o.compact) m_out.Record("");
            UncenterVector(vbest, itd, &m_newCell[6 * (i - 1)]);
            CalculateCenteredCell(&m_newCell[6 * (i - 1)], &m_centeredCell[6 * (i - 1)]);
            if (!o.compact) Wlabv6(";  G6 cell", &m_newCell[6 * (i - 1)]);
            if (!o.compact) Wlabv6(";  E3 cell", &m_centeredCell[6 * (i - 1)]);

            Primitive2CenteredMatrix(std::abs(itd), matrix3);
            const double dof = static_cast<double>(DegreesofFreedom(itd));
            if (!o.compact) {
               std::string s = ";  Primitive to Centered Matrix: [";
               for (int imat = 0; imat < 9; ++imat) {
                  s += FmtI(FortranInt(matrix3[imat]), 3);
                  if (imat == 2 || imat == 5) s += "/";
               }
               m_out.Record(s + "]");
            }
            if (!o.compact) {
               const double b = m_best[i - 1];
               m_out.Record(";  G6 DF-weighted distance: " + FmtF(std::sqrt(dof) * b, 8, 2));
               m_out.Record(";  E3 distance (Angstroms): " + FmtF(std::sqrt(dof * b / 6.0) / 2.0, 8, 2));
               m_out.Record(";  G6 angular Z-score:      "
                  + FmtF(std::atan2(std::sqrt(dof) * b,
                     std::sqrt(FMax(0.0, std::fabs(size * size - dof * (b * b)))))
                     / std::atan2(errsiz,
                        std::sqrt(FMax(0.0, std::fabs(size * size - errsiz * errsiz)))), 8, 2));
               m_out.Record("");
            }
            if (!o.compact) m_out.Record("");
         }
         else {
            m_best[i - 1] = -19191;
            m_reduced[i - 1] = false;
            m_nearreduced[i - 1] = false;
         }
      }

      if (o.htmlout) m_out.Record(ListOut().Ch("<a name=results></pre></div><pre>"));

      SortDists(m_nproj, m_best, m_itdesg, m_iord, errsiz);
      if (modef == 1) m_out.Record(ListOut().Ch(";UNCONSTRAINED ITERATIVE MODE SEARCH"));
      if (modef == 2) m_out.Record(ListOut().Ch(";NIGGLI CONE BOUNDARY-CONSTRAINED SEARCH"));

      m_out.Record("; Final List Lat Cell; Dist, DF dist  E3 dist  Z-score");
      for (int iv = 1; iv <= 3; ++iv) {
         Separator(o.htmlout);
         if (iv == 1) m_out.Record(ListOut().Ch("NIGGLI REDUCED"));
         if (iv == 2) m_out.Record(ListOut().Ch("NEAR NIGGLI REDUCED"));
         if (iv == 3) m_out.Record(ListOut().Ch("NON NIGGLI REDUCED"));
         double band = errsiz / 2;
         int bandcount = 0;
         for (int i = 1; i <= m_nproj; ++i) {
            const int k = m_iord[i - 1];
            if (m_best[k - 1] >= 0
               && ((m_reduced[k - 1] && iv == 1)
                  || ((!m_reduced[k - 1]) && m_nearreduced[k - 1] && iv == 2)
                  || ((!m_nearreduced[k - 1]) && iv == 3))) {
               if (m_best[k - 1] > band) {
                  if (bandcount > 0) Separator(o.htmlout);
                  band = errsiz / 2.0 * static_cast<double>(FortranInt(2.0 * m_best[k - 1] / errsiz) + 1);
                  bandcount = 0;
                  if (band > 3.25 * errsiz) return;
               }
               WriteFinalListLine(k, modef, size, errsiz);
               bandcount = bandcount + 1;
            }
         }
      }
      Separator(o.htmlout);
   }

   void Separator(const bool htmlout) {
      if (htmlout) m_out.Record(ListOut().Ch("<hr />"));
      else m_out.Record(" -----------------------------");
   }

   static std::string Fmt6F(const double* v, const int w, const int d) {
      std::string s;
      for (int i = 0; i < 6; ++i) s += FmtF(v[i], w, d);
      return s;
   }

   // One line of the final list
   void WriteFinalListLine(const int k, const int modef, const double size, const double errsiz) {
      const RunOptions& o = m_opt;
      std::string htmlstr = " ";
      std::string htmlend = " ";
      if (o.htmlout) {
         htmlstr = "<a href=#IT_" + FmtI(std::abs(m_itdesg[k - 1]) + 100 * modef, 3) + ">";
         htmlend = "</a>";
      }
      const int itd = m_itdesg[k - 1];
      const double b = m_best[k - 1];
      const double* cc = &m_centeredCell[6 * (k - 1)];
      const double dof = static_cast<double>(DegreesofFreedom(itd));
      const double zscore = std::atan2(std::sqrt(dof) * b,
         std::sqrt(FMax(0.0, size * size - dof * (b * b))))
         / std::atan2(errsiz,
            std::sqrt(FMax(0.0, size * size - errsiz * errsiz)));
      std::string s = m_chrlat[k - 1] + " ";
      for (int jj = 0; jj < 3; ++jj) s += " " + FmtG(cc[jj], 10, 3);
      for (int jj = 3; jj < 6; ++jj) s += FmtF(cc[jj], 9, 3);
      s += " ;" + htmlstr + "IT(" + FmtI(std::abs(itd), 3) + ")" + htmlend
         + (itd > 0 ? " +++" : " ---") + " ";
      std::string sprefix = " NON";
      if (m_nearreduced[k - 1]) sprefix = "NEAR";
      if (m_reduced[k - 1]) sprefix = "    ";
      s += sprefix + "REDUCED " + "Dist = " + FmtG(b, 10, 3) + "  ";
      if (b > 2499.9989 || cc[0] > 99999.9989 || cc[1] > 99999.9989 || cc[2] > 99999.9989) {
         s += FmtF(std::sqrt(dof) * b, 10, 3) + FmtF(std::sqrt(dof * b / 6.0) / 2.0, 10, 3)
            + FmtF(zscore, 10, 3);
      }
      else {
         s += FmtF(std::sqrt(dof * b / 6.0) / 2.0, 9, 3) + FmtF(zscore, 9, 3);
      }
      m_out.Record(s);
   }

   double* V(const int iv) {
      return &m_v[6 * static_cast<size_t>(iv - 1)];
   }

   FortranOutput m_out;
   std::unique_ptr<FortranInput> m_in;
   RunOptions m_opt;

   int m_nproj = 0;
   int m_itdesg[MAXPRJ] = {};
   std::string m_chrlat[MAXPRJ];
   double m_pjnorm[MAXPRJ] = {};
   int m_prj[36 * MAXPRJ] = {};

   double m_best[MAXPRJ] = {};
   bool m_reduced[MAXPRJ] = {};
   bool m_nearreduced[MAXPRJ] = {};
   int m_iord[MAXPRJ] = {};
   double m_newCell[6 * MAXPRJ] = {};
   double m_centeredCell[6 * MAXPRJ] = {};

   std::vector<double> m_tree;    // TREE(1..MXTREE)
   std::vector<double> m_v;       // V(6,NVMAX)
   std::vector<double> m_vdist;   // VDIST(1..NVMAX)
   std::vector<int> m_ivb;        // IVB(1..NVMAX)
};

// Run the BGAOL program on its usual input (the bgaol executable)
inline int RunBgaolProgram(std::istream& in, std::ostream& out) {
   Program program(out, &in);
   return program.Run();
}

} // namespace Bgaol

#endif // BGAOL_H
