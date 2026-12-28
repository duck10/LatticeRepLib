#ifdef _WIN32
#pragma warning( disable : 4189) //  local variable is initialized but not referenced
#endif

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <sstream>
#include <utility>
#include <vector>
#include "LRL_Cell.h"
#include "Delone.h"
#include "D7.h"
#include "DC7u.h"
#include "G6.h"
#include "LRL_DataToSVG.h"
#include "LRL_RandTools.h"
#include "MatS6.h"
#include "MatD7.h"
#include "rhrand.h"
#include "RI.h"
#include "S6.h"
#include "Selling.h"
#include "LRL_StringTools.h"
#include "LRL_Vector3.h"

// Root invariant (RI) of V. Kurlin, "A complete isometry classification of
// 3-dimensional lattices", arXiv:2201.10543, Definition 5.1.
//
// S6 order (b.c, a.c, a.b, a.d, b.d, c.d) with a,b,c,d = v1,v2,v3,v0 is Kurlin's
// root form read row by row:  r23 r13 r12 / r01 r02 r03  (indices 0 1 2 / 3 4 5).
// Columns (0,3), (1,4), (2,5) hold opposite pairs of the superbase.
//
// Layout of the returned 6-vector for each Voronoi type:
//   V1  (no zero roots)     : lexicographic minimum of the 24 index-permutations
//                             (reproduces every ordering rule of Definition 5.1, V1)
//   V2  (one zero root)     : ( 0, r13, r12, r01, r02, r03 ), with the 2x2 block
//                             chosen by D4 so that r03 >= r13 <= r12 <= r02
//   V3  (two zeros, one col): ( 0, a, b, 0, c, d ), a <= b <= c <= d
//   V4  (two zeros, two col): ( 0, 0, x, y, z, r03 ), x <= y <= z
//   V5  (three zero roots)  : ( 0, 0, 0, a, b, c ), a <= b <= c

static const std::vector<MatS6> refl_one = MatS6::GetReflections();

namespace {
   const double rootZeroTolerance = 1.0E-6; // roots below this are treated as zero (as in ResetZeros)
   const double tieTolerance = 1.0E-6;      // roots closer than this are treated as equal

   // a < b lexicographically, comparing the components in "order"
   bool LexLess(const S6& a, const S6& b, const std::vector<size_t>& order) {
      for (size_t k = 0; k < order.size(); ++k) {
         const size_t i = order[k];
         if (a[i] < b[i] - tieTolerance) return true;
         if (a[i] > b[i] + tieTolerance) return false;
      }
      return false;
   }

   S6 LexMin(const std::vector<S6>& vs, const std::vector<size_t>& order) {
      S6 best = vs[0];
      for (size_t i = 1; i < vs.size(); ++i) {
         if (LexLess(vs[i], best, order)) best = vs[i];
      }
      return best;
   }

   bool IsZero(const double d) {
      return d == 0.0;
   }

   // first permutation with zeros at both given indices; returns false if none
   bool FindZerosAt(const std::vector<S6>& vs, const size_t i1, const size_t i2, S6& found) {
      for (size_t i = 0; i < vs.size(); ++i) {
         if (IsZero(vs[i][i1]) && IsZero(vs[i][i2])) {
            found = vs[i];
            return true;
         }
      }
      return false;
   }

   S6 CanonicalV1(const std::vector<S6>& perms) {
      const std::vector<size_t> order{ 0, 1, 2, 3, 4, 5 };
      return LexMin(perms, order);
   }

   // s has its single zero root at index 0 (r23), so r01 = s[3] is fixed.
   // The 2x2 block (r13 r12 / r02 r03) = indices (1 2 / 4 5) is acted on by D4
   // (Kurlin Lemma 4.2); around the square the cyclic order is
   // r13, r12, r03, r02 = indices 1, 2, 5, 4.
   S6 CanonicalV2(const S6& s) {
      const double cyc[4] = { s[1], s[2], s[5], s[4] };
      std::vector<S6> images;
      for (int k = 0; k < 4; ++k) {
         for (int dir = -1; dir <= 1; dir += 2) {
            S6 c;
            c[0] = 0.0;
            c[3] = s[3];
            c[1] = cyc[k];                   // r13
            c[2] = cyc[(k + dir + 4) % 4];   // r12, one neighbour of r13
            c[4] = cyc[(k - dir + 4) % 4];   // r02, the other neighbour
            c[5] = cyc[(k + 2) % 4];         // r03, the opposite corner
            images.emplace_back(c);
         }
      }
      const std::vector<size_t> order{ 1, 2, 4, 5 };
      return LexMin(images, order);
   }

   // zeros at indices 0 and 3; the four non-zero roots are freely permutable (Lemma 4.3)
   S6 CanonicalV3(const S6& s) {
      std::vector<double> vd{ s[1], s[2], s[4], s[5] };
      std::sort(vd.begin(), vd.end());
      S6 out;
      out[0] = 0.0;
      out[1] = vd[0];
      out[2] = vd[1];
      out[3] = 0.0;
      out[4] = vd[2];
      out[5] = vd[3];
      return out;
   }

   // zeros at indices 0 and 1; r12, r01, r02 (indices 2,3,4) are freely
   // permutable and r03 (index 5) is invariant (Lemma 4.4)
   S6 CanonicalV4(const S6& s) {
      std::vector<double> vd{ s[2], s[3], s[4] };
      std::sort(vd.begin(), vd.end());
      S6 out;
      out[0] = 0.0;
      out[1] = 0.0;
      out[2] = vd[0];
      out[3] = vd[1];
      out[4] = vd[2];
      out[5] = s[5];
      return out;
   }

   // three non-zero roots, freely permutable; odd and even superbases (Lemma 4.5)
   // give the same three values, so write them in one fixed layout
   S6 CanonicalV5(const S6& s) {
      std::vector<double> vd;
      for (size_t i = 0; i < 6; ++i) {
         if (!IsZero(s[i])) vd.push_back(s[i]);
      }
      std::sort(vd.begin(), vd.end());
      S6 out;
      out[0] = 0.0;
      out[1] = 0.0;
      out[2] = 0.0;
      for (size_t i = 0; i < 3 && i < vd.size(); ++i) {
         out[3 + i] = vd[i];
      }
      return out;
   }

   // the root invariant of a Selling-reduced S6 that has already been negated
   // (all components should be >= 0)
   S6 RootInvariantFromPositiveReduced(const std::vector<MatS6>& refls, const S6& positiveRed) {
      S6 roots;
      for (size_t i = 0; i < 6; ++i) {
         const double p = std::max(0.0, positiveRed[i]); // guard: sqrt of a tiny negative is NaN
         const double r = std::sqrt(p);
         roots[i] = (r < rootZeroTolerance) ? 0.0 : r;
      }

      int zeroCount = 0;
      for (size_t i = 0; i < 6; ++i) {
         if (IsZero(roots[i])) ++zeroCount;
      }

      std::vector<S6> perms;
      for (size_t i = 0; i < refls.size(); ++i) {
         perms.emplace_back(refls[i] * roots);
      }

      S6 found;
      if (zeroCount == 0) {
         return CanonicalV1(perms);
      }
      else if (zeroCount == 1) {
         FindZerosAt(perms, 0, 0, found);
         return CanonicalV2(found);
      }
      else if (zeroCount == 2) {
         if (FindZerosAt(perms, 0, 3, found)) {
            return CanonicalV3(found); // both zeros in one column
         }
         FindZerosAt(perms, 0, 1, found);
         return CanonicalV4(found);    // zeros in two columns
      }
      else if (zeroCount == 3) {
         return CanonicalV5(roots);
      }
      // 4 or more zeros: not a 3-D lattice; return the lexicographic minimum
      return CanonicalV1(perms);
   }
} // namespace

RI::RI(void)
   :m_dim(6)
   , m_valid(true)
{
   m_vec.resize(6);
}

RI::RI(const RI& v)
   : RI()
{
   m_vec = v.m_vec;
   m_valid = v.m_valid;
}

RI::RI(const double v[6])
   : RI()
{
   m_dim = 6;
   m_vec.resize(6);
   const LatticeCell input(m_vec);
   const std::pair<S6, std::string> pss = MakeRI(input, v);
   m_vec = pss.first.GetVector();
}

RI::RI(const double d1, const double d2, const double d3, const double d4, const double d5, const double d6)
   :m_dim(6)
   , m_valid(true)
{
   m_vec = std::vector<double>{ d1,d2,d3,d4,d5,d6 };
}

RI::RI(const LRL_Cell& c)
   :m_dim(6)
   , m_valid(true)
{
   const S6 s6 = RI::MakeRI("P", c);
   m_vec = s6.GetVector();
}

std::vector<S6> RI::GenerateReflections(const S6& s6) {
   std::vector<S6> out;
   for (size_t i = 0; i < refl_one.size(); ++i) {
      out.emplace_back(refl_one[i] * s6);
   }
   return out;
}

RI::RI(const VecN& v) {
   m_dim = 0;
   m_valid = false;
   if (v.size() == 6) {
      m_dim = 6;
      m_valid = true;
      const LatticeCell input(v);
      const std::pair<S6, std::string> pss = MakeRI(input, v);
      m_vec = pss.first.GetVector();
   }
}

RI::RI(const std::vector<double>& v) {
   m_dim = 6;
   if (v.size() == 6) {
      m_valid = true;
      m_vec = v;
   }
   else {
      m_valid = false;
      m_vec.resize(6);

   }
}

RI& RI::operator=(const RI& v)
{
   m_vec = v.m_vec;
   m_dim = v.m_dim;
   m_valid = v.m_valid;
   return *this;
}

std::string RI::Format_V1(const S6& s) {
   const double& s1 = s[0];
   const double& s2 = s[1];
   const double& s3 = s[2];
   const double& s4 = s[3];
   const double& s5 = s[4];
   const double& s6 = s[5];
   const std::string descr = " Root Invariant for V1 ";
   const std::string ss1 = LRL_DataToSVG("{", s1, ", ");
   const std::string ss2 = LRL_DataToSVG(s2, ", ");
   const std::string ss3 = LRL_DataToSVG(s3, ", ");
   const std::string ss4 = LRL_DataToSVG(s4, ", ");
   const std::string ss5 = LRL_DataToSVG(s5, ", ");
   const std::string ss6 = LRL_DataToSVG(s6, "}");
   const std::string out(descr + ss1 + ss2 + ss3 + ss4 + ss5 + ss6);
   return out;
}

std::string RI::Format_V2(const S6& s) {
   // Kurlin's form { r01, ( r13, r12, r02 ), r03 }
   const double& s2 = s[1];
   const double& s3 = s[2];
   const double& s4 = s[3];
   const double& s5 = s[4];
   const double& s6 = s[5];
   const std::string descr = " Root Invariant for V2 ";
   const std::string ss2 = LRL_DataToSVG("(", s2, ", ");
   const std::string ss3 = LRL_DataToSVG(s3, ", ");
   const std::string ss4 = LRL_DataToSVG("{", s4, ", ");
   const std::string ss5 = LRL_DataToSVG(s5, "), ");
   const std::string ss6 = LRL_DataToSVG(s6, "}");
   const std::string out(descr + ss4 + ss2 + ss3 + ss5 + ss6);
   return out;
}

std::string RI::Format_V3(const S6& s) {
   const double& s2 = s[1];
   const double& s3 = s[2];
   const double& s5 = s[4];
   const double& s6 = s[5];
   const std::string descr = " Root Invariant for V3 ";
   const std::string ss3 = LRL_DataToSVG("{", s2, ", ");
   const std::string ss4 = LRL_DataToSVG(s3, ", ");
   const std::string ss5 = LRL_DataToSVG(s5, ", ");
   const std::string ss6 = LRL_DataToSVG(s6, "}");
   const std::string out(descr + ss3 + ss4 + ss5 + ss6);
   return out;
}

std::string RI::Format_V4(const S6& s) {
   // input is already in the V4 layout ( 0, 0, x, y, z, r03 ) with x <= y <= z
   const std::string descr = " Root Invariant for V4 ";
   const std::string ss3 = LRL_DataToSVG("{(", s[2], ", ");
   const std::string ss4 = LRL_DataToSVG(s[3], ", ");
   const std::string ss5 = LRL_DataToSVG(s[4], "), ");
   const std::string ss6 = LRL_DataToSVG(s[5], "}");
   const std::string strout(descr + ss3 + ss4 + ss5 + ss6);
   return strout;
}

std::string RI::Format_V5(const S6& s) {
   const double& s4 = s[3];
   const double& s5 = s[4];
   const double& s6 = s[5];
   const std::string descr = " Root Invariant for V5 ";
   const std::string ss4 = LRL_DataToSVG("{", s4, ", ");
   const std::string ss5 = LRL_DataToSVG(s5, ", ");
   const std::string ss6 = LRL_DataToSVG(s6, "}");
   const std::string out(descr + ss4 + ss5 + ss6);
   return out;
}

std::string  RI::OutputRootInvariants(const S6& s6) {
   // s6 must be a canonical RI as produced by MakeRI
   const int zeroCount = CountZeros(s6);
   std::string out;
   if (zeroCount == 0) {
      out = Format_V1(s6);
   }
   else if (zeroCount == 1) {
      out = Format_V2(s6);
   }
   else if (zeroCount == 2 && s6[1] == 0.0) {
      out = Format_V4(s6);
   }
   else if (zeroCount == 2) {
      out = Format_V3(s6);
   }
   else if (zeroCount == 3) {
      out = Format_V5(s6);
   }
   return out;
}

void RI::OutputVector(const std::vector<S6>& vs) {
   for (size_t i = 0; i < vs.size(); ++i) {
      std::cout << vs[i] << std::endl;
   }
}

S6 RI::MakeRI(const std::string& /*lattice*/, const S6& s6) {
   S6 red;
   Selling::Reduce(s6, red);
   const S6 negativeReduced(-red);
   return RootInvariantFromPositiveReduced(refl_one, negativeReduced);
}

// positiveRed must already be Selling-reduced and negated (all components >= 0)
std::pair<S6, std::string>   RI::MakeRI(const LatticeCell& /*input*/, const S6& positiveRed) {
   const S6 ri = RootInvariantFromPositiveReduced(refl_one, positiveRed);
   return std::make_pair(ri, RI::OutputRootInvariants(ri));
}

RI RI::rand() {
   const S6 s6rand{ S6::randDeloneReduced() };
   const S6 pss = MakeRI("P", s6rand);
   return pss;
}

std::vector<S6> RI::ResetZeros(const std::vector<S6>& vs) {
   std::vector<S6> out;
   for (size_t kkk = 0; kkk < vs.size(); ++kkk)
   {
      out.emplace_back(ResetZeros(vs[kkk]));
   }
   return out;
}

S6 RI::ResetZeros(const S6& vs) {
   S6 s6;
   for (size_t i = 0; i < 6; ++i) {
      s6[i] = (std::abs(vs[i]) < 1.0E-6) ? 0 : vs[i];
   }
   return s6;
}

std::vector<S6> RI::DoSqrt(const std::vector<S6>& vs) {
   std::vector<S6> out;
   for (size_t i = 0; i < vs.size(); ++i) {
      const S6& s(vs[i]);
      S6 temp;
      for (size_t k = 0; k < 6; ++k) {
         temp[k] = std::sqrt(std::max(0.0, s[k]));
      }
      out.emplace_back(temp);
   }
   return out;
}

S6 RI::MakeAllPositive(const S6& s) {
   S6 out(s);
   for (size_t i = 0; i < 6; ++i) {
      out[i] = -out[i];
   }
   return out;
}

int RI::CountZeros(const S6& s6) {
   int count = 0;
   for (size_t i = 0; i < 6; ++i)
      if (s6[i] == 0.0) ++count;
   return count;
}

RI RI::operator* (const double d) const {
   RI scaled(*this);
   scaled.m_vec *= d;
   return scaled;
}

RI RI::operator/ (const double d) const {
   RI scaled(*this);
   scaled.m_vec /= d;
   return scaled;
}

RI operator*(const double d, const RI& ri) {
   return ri * d;
}

RI operator/(const double d, const RI& ri) {
   return ri / d;
}

std::ostream& operator<< (std::ostream& o, const RI& v) {
   std::streamsize oldPrecision = o.precision();
   o << std::fixed << std::setprecision(3);
   for (size_t i = 0; i < v.size(); ++i)
      o << std::setw(9) << v[i] << " ";
   o << std::setprecision(static_cast<int>(oldPrecision));
   o.unsetf(std::ios::floatfield);
   return o;
}
