#ifndef SPECTRAL_DISTANCE_H
#define SPECTRAL_DISTANCE_H

// SpectralDistance.h (2026-12-16) -- lattice comparison by blurred spectra.
//
// The spectrum of a lattice is the list of squared lengths q = h^T M h of its
// lattice vectors (reciprocal lattice: q = 1/d^2), with multiplicities. Each
// vector contributes a Gaussian of unit area centred on its q value, so the
// spectrum becomes a smooth curve f(q). The curve is sampled at POINTS
// equally spaced points on the line 0 < q < q_max, together with its running
// total F(q) (the blurred number of vectors below q), and two lattices are
// compared point by point on that line. See the doc "Lattice comparison by
// blurred spectra" (Dec 2026).
//
// The spectrum does not depend on the choice of cell, so no reduction is
// needed for correctness. The cell is Selling-reduced only to keep the
// enumeration box small; any reduced cell would do.

#include "G6.h"
#include "LatticeCell.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "Niggli.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

// Sums over the line approximate integrals: <f1,f2> = sum f1(x) f2(x) dx.
enum class SpectralAlgorithm {
   Cumulative, // mean |F1 - F2| over the line / mean total count (0 to 1);
               // the fraction of the vectors that would have to move; it
               // grows with the shift of the lines instead of saturating
   L2,         // D = || f1 - f2 ||
   Relative,   // D / sqrt( (<f1,f1> + <f2,f2>) / 2 )   (dimensionless, 0 to 2)
   Cosine      // 1 - <f1,f2> / sqrt(<f1,f1> <f2,f2>)   (dimensionless, 0 to 1)
};

enum class SpectralSpace {
   Reciprocal,  // q = |d*|^2 = 1/d^2, the powder-pattern view
   Direct       // q = |t|^2 for direct-lattice vectors t
};

inline std::string SpectralAlgorithmName(const SpectralAlgorithm a) {
   if (a == SpectralAlgorithm::L2) return "L2";
   if (a == SpectralAlgorithm::Cosine) return "COSINE";
   if (a == SpectralAlgorithm::Relative) return "RELATIVE";
   return "CUMULATIVE";
}

inline std::string SpectralSpaceName(const SpectralSpace s) {
   return (s == SpectralSpace::Direct) ? "DIRECT" : "RECIPROCAL";
}

// A small copyable object built from the const controls. Tests make copies
// and change single fields; the controls themselves are never modified.
struct SpectralSettings {
   int samplePoints = 2000;        // POINTS: points on the line 0 < q < q_max
   int vectorCount = 200;          // VECTORS: lattice vectors below q_max (+h and -h counted)
   double relativeError = 0.002;   // BLUR: relative error e in cell lengths; width grows as 2 e q
   double baseWidth = 0.001;       // BASEWIDTH: width at q = 0, as a fraction of q_max
   double taperStart = 0.8;        // TAPER: weight falls from 1 at TAPER*q_max to 0 at q_max
   double widthCut = 6.0;          // WIDTHCUT: a Gaussian is evaluated only within this many widths
   SpectralAlgorithm algorithm = SpectralAlgorithm::Cumulative;  // ALGORITHM
   SpectralSpace space = SpectralSpace::Reciprocal;            // SPECTRUM
   bool scaleToUnitVolume = false; // SCALE: compare shape only
};

struct SpectrumLine {
   double q;
   double weight;
   double sigma;
};

struct SpectralComparison {
   double l2 = 0.0;
   double relative = 0.0;
   double cosine = 0.0;
   double cumulative = 0.0;
   double qMax = 0.0;
   size_t lines1 = 0;
   size_t lines2 = 0;

   double Selected(const SpectralAlgorithm a) const {
      if (a == SpectralAlgorithm::L2) return l2;
      if (a == SpectralAlgorithm::Cosine) return cosine;
      if (a == SpectralAlgorithm::Relative) return relative;
      return cumulative;
   }
};

// Symmetric 3x3 metric tensor, stored as the six G6-like values
// m11 m22 m33 m23 m13 m12 (off-diagonal values NOT doubled).
struct Metric3 {
   double m11 = 0.0;
   double m22 = 0.0;
   double m33 = 0.0;
   double m23 = 0.0;
   double m13 = 0.0;
   double m12 = 0.0;
};

inline Metric3 MetricFromG6(const G6& g) {
   Metric3 m;
   m.m11 = g[0];
   m.m22 = g[1];
   m.m33 = g[2];
   m.m23 = 0.5 * g[3];
   m.m13 = 0.5 * g[4];
   m.m12 = 0.5 * g[5];
   return m;
}

inline double MetricDeterminant(const Metric3& m) {
   return m.m11 * (m.m22 * m.m33 - m.m23 * m.m23)
      - m.m12 * (m.m12 * m.m33 - m.m23 * m.m13)
      + m.m13 * (m.m12 * m.m23 - m.m22 * m.m13);
}

inline Metric3 InverseMetric(const Metric3& m) {
   const double det = MetricDeterminant(m);
   if (!(det > 0.0)) {
      throw std::runtime_error("SpectralDistance: metric is not positive definite");
   }
   Metric3 inv;
   inv.m11 = (m.m22 * m.m33 - m.m23 * m.m23) / det;
   inv.m22 = (m.m11 * m.m33 - m.m13 * m.m13) / det;
   inv.m33 = (m.m11 * m.m22 - m.m12 * m.m12) / det;
   inv.m23 = (m.m12 * m.m13 - m.m11 * m.m23) / det;
   inv.m13 = (m.m12 * m.m23 - m.m22 * m.m13) / det;
   inv.m12 = (m.m13 * m.m23 - m.m12 * m.m33) / det;
   return inv;
}

inline Metric3 ScaleMetric(const Metric3& m, const double s) {
   Metric3 out;
   out.m11 = s * m.m11;
   out.m22 = s * m.m22;
   out.m33 = s * m.m33;
   out.m23 = s * m.m23;
   out.m13 = s * m.m13;
   out.m12 = s * m.m12;
   return out;
}

inline double QuadraticForm(const Metric3& m, const int h, const int k, const int l) {
   const double dh = static_cast<double>(h);
   const double dk = static_cast<double>(k);
   const double dl = static_cast<double>(l);
   return m.m11 * dh * dh + m.m22 * dk * dk + m.m33 * dl * dl
      + 2.0 * (m.m23 * dk * dl + m.m13 * dh * dl + m.m12 * dh * dk);
}

// The metric whose lattice vectors make the spectrum: the reduced primitive
// cell's metric (DIRECT) or its inverse (RECIPROCAL), optionally scaled so
// the direct cell has unit volume.
inline Metric3 SpectralMetric(const std::string& latticeType, const LRL_Cell& cell,
   const SpectralSettings& settings) {
   const LRL_Cell reduced = LatticeConverter::SellingReduceCell(latticeType, cell);
   Metric3 direct = MetricFromG6(G6(reduced));
   const double det = MetricDeterminant(direct);
   if (!(det > 0.0)) {
      throw std::runtime_error("SpectralDistance: cell metric is not positive definite");
   }
   if (settings.scaleToUnitVolume) {
      // volume V = sqrt(det); lengths scale by V^(-1/3), metric by V^(-2/3) = det^(-1/3)
      direct = ScaleMetric(direct, std::pow(det, -1.0 / 3.0));
   }
   return (settings.space == SpectralSpace::Direct) ? direct : InverseMetric(direct);
}

// Upper limit on index triples examined for one spectrum, a safety bound.
inline constexpr double MaxBoxPoints = 2.0E7;

inline double TaperWeight(const double q, const double qMax, const double taperStart) {
   const double q1 = taperStart * qMax;
   if (q <= q1) return 1.0;
   if (q >= qMax) return 0.0;
   const double pi = 3.14159265358979323846;
   return 0.5 * (1.0 + std::cos(pi * (q - q1) / (qMax - q1)));
}

inline bool CompareLinesByQ(const SpectrumLine& a, const SpectrumLine& b) {
   return a.q < b.q;
}

// All lattice vectors with 0 < q <= qMax, one of each +h/-h pair with
// weight 2 (times the taper), sorted by q.
inline std::vector<SpectrumLine> MakeSpectrum(const Metric3& m, const double qMax,
   const SpectralSettings& settings) {
   // For any vector h, |h_i| <= sqrt(q * (M^-1)_ii)  (Cauchy-Schwarz with the dual basis)
   const Metric3 dual = InverseMetric(m);
   const int hMax = static_cast<int>(std::floor(std::sqrt(qMax * dual.m11))) + 1;
   const int kMax = static_cast<int>(std::floor(std::sqrt(qMax * dual.m22))) + 1;
   const int lMax = static_cast<int>(std::floor(std::sqrt(qMax * dual.m33))) + 1;
   const double boxPoints = static_cast<double>(2 * hMax + 1)
      * static_cast<double>(2 * kMax + 1) * static_cast<double>(2 * lMax + 1);
   if (boxPoints > MaxBoxPoints) {
      throw std::runtime_error("SpectralDistance: enumeration box too large; reduce POINTS");
   }

   const double sigma0 = settings.baseWidth * qMax;
   std::vector<SpectrumLine> lines;
   for (int h = 0; h <= hMax; ++h) {
      for (int k = -kMax; k <= kMax; ++k) {
         if (h == 0 && k < 0) continue;
         for (int l = -lMax; l <= lMax; ++l) {
            if (h == 0 && k == 0 && l <= 0) continue;  // skip 0 and the -h half
            const double q = QuadraticForm(m, h, k, l);
            if (q <= 0.0 || q >= qMax) continue;
            SpectrumLine line;
            line.q = q;
            line.weight = 2.0 * TaperWeight(q, qMax, settings.taperStart);
            line.sigma = sigma0 + 2.0 * settings.relativeError * q;
            lines.push_back(line);
         }
      }
   }
   std::sort(lines.begin(), lines.end(), CompareLinesByQ);
   return lines;
}

// The blurred curve f and its running total F sampled at the points
// x_i = q_max (i + 1/2) / n, i = 0 .. n-1. A Gaussian is evaluated only within
// WIDTHCUT widths of its centre; at points beyond that it adds its full weight
// to F (through a running sum, so the cost does not grow as n times the
// number of lines).
struct SampledSpectrum {
   std::vector<double> f;
   std::vector<double> F;
   double totalWeight = 0.0;
};

inline SampledSpectrum SampleOnLine(const std::vector<SpectrumLine>& lines, const double qMax,
   const int nPoints, const double widthCut) {
   const size_t n = static_cast<size_t>(nPoints);
   const double dx = qMax / static_cast<double>(nPoints);
   const double rootTwoPi = std::sqrt(2.0 * 3.14159265358979323846);
   SampledSpectrum out;
   out.f.assign(n, 0.0);
   out.F.assign(n, 0.0);
   std::vector<double> tailAdd(n + 1, 0.0);  // weight added to F at this index and above
   for (const SpectrumLine& line : lines) {
      out.totalWeight += line.weight;
      const double lowX = line.q - widthCut * line.sigma;
      const double highX = line.q + widthCut * line.sigma;
      // first point with x >= lowX, and first point with x > highX
      const double lowIndex = std::ceil(lowX / dx - 0.5);
      const double highIndex = std::floor(highX / dx - 0.5) + 1.0;
      const size_t first = static_cast<size_t>(std::max(0.0, std::min(static_cast<double>(n), lowIndex)));
      const size_t beyond = static_cast<size_t>(std::max(0.0, std::min(static_cast<double>(n), highIndex)));
      for (size_t i = first; i < beyond; ++i) {
         const double x = dx * (static_cast<double>(i) + 0.5);
         const double z = (x - line.q) / line.sigma;
         out.f[i] += line.weight * std::exp(-0.5 * z * z) / (line.sigma * rootTwoPi);
         out.F[i] += line.weight * 0.5 * (1.0 + std::erf(z / std::sqrt(2.0)));
      }
      tailAdd[beyond] += line.weight;
   }
   double running = 0.0;
   for (size_t i = 0; i < n; ++i) {
      running += tailAdd[i];
      out.F[i] += running;
   }
   return out;
}

// q_max for a pair: the q below which a lattice of metric determinant det
// has about N vectors, N = (4 pi / 3) q^(3/2) / sqrt(det). The geometric
// mean of the two determinants makes the cutoff the same for both lattices
// and the distance symmetric.
inline double PairCutoff(const Metric3& m1, const Metric3& m2, const int targetLines) {
   const double rootDet = std::sqrt(std::sqrt(MetricDeterminant(m1) * MetricDeterminant(m2)));
   const double pi = 3.14159265358979323846;
   return std::pow(3.0 * static_cast<double>(targetLines) * rootDet / (4.0 * pi), 2.0 / 3.0);
}

inline SpectralComparison CompareMetrics(const Metric3& m1, const Metric3& m2,
   const SpectralSettings& settings) {
   SpectralComparison result;
   result.qMax = PairCutoff(m1, m2, settings.vectorCount);
   const std::vector<SpectrumLine> s1 = MakeSpectrum(m1, result.qMax, settings);
   const std::vector<SpectrumLine> s2 = MakeSpectrum(m2, result.qMax, settings);
   result.lines1 = s1.size();
   result.lines2 = s2.size();

   const SampledSpectrum a = SampleOnLine(s1, result.qMax, settings.samplePoints, settings.widthCut);
   const SampledSpectrum b = SampleOnLine(s2, result.qMax, settings.samplePoints, settings.widthCut);
   const double dx = result.qMax / static_cast<double>(settings.samplePoints);
   double n11 = 0.0;
   double n22 = 0.0;
   double n12 = 0.0;
   double diff2 = 0.0;
   double cumulativeSum = 0.0;
   for (size_t i = 0; i < a.f.size(); ++i) {
      n11 += a.f[i] * a.f[i];
      n22 += b.f[i] * b.f[i];
      n12 += a.f[i] * b.f[i];
      diff2 += (a.f[i] - b.f[i]) * (a.f[i] - b.f[i]);
      cumulativeSum += std::fabs(a.F[i] - b.F[i]);
   }
   n11 *= dx;
   n22 *= dx;
   n12 *= dx;
   result.l2 = std::sqrt(diff2 * dx);
   const double meanNorm = std::sqrt(0.5 * (n11 + n22));
   result.relative = (meanNorm > 0.0) ? result.l2 / meanNorm : 0.0;
   const double denom = std::sqrt(n11 * n22);
   result.cosine = (denom > 0.0) ? std::max(0.0, 1.0 - n12 / denom) : 0.0;
   const double meanTotal = 0.5 * (a.totalWeight + b.totalWeight);
   result.cumulative = (meanTotal > 0.0)
      ? cumulativeSum / (static_cast<double>(settings.samplePoints) * meanTotal) : 0.0;
   return result;
}

inline SpectralComparison CompareCells(const LatticeCell& c1, const LatticeCell& c2,
   const SpectralSettings& settings) {
   const Metric3 m1 = SpectralMetric(c1.getLatticeType(), c1.getCell(), settings);
   const Metric3 m2 = SpectralMetric(c2.getLatticeType(), c2.getCell(), settings);
   return CompareMetrics(m1, m2, settings);
}

// Niggli-reduced G6 for NCDist: the primitive cell reduced by the same call
// as CmdNiggli (Selling first, then Niggli). Dec 2026:
// LatticeConverter::NiggliReduceCell(lattice, cell) is not used, because its
// call Niggli::Reduce(g6, redVec, 0.0) binds to the bool (sellingFirst)
// overload, which reduces with delta 1E-12 and fails on cells such as
// I 10 11 12 90 90 90, returning a zero cell. Returns false if the reduction
// fails, so the caller can show NCDist as unavailable.
inline bool NiggliReducedForNCDist(const LatticeCell& c, G6& reduced) {
   const G6 primitive(LatticeConverter::MakePrimitiveCell(c.getLatticeType(), c.getCell()));
   const bool ok = Niggli::Reduce(primitive, reduced);
   return ok && reduced[0] > 0.0 && reduced[1] > 0.0 && reduced[2] > 0.0;
}

#endif // SPECTRAL_DISTANCE_H
