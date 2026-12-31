#ifndef CMD_SAUC_SETTINGS_H
#define CMD_SAUC_SETTINGS_H

// CmdSaucSettings.h -- the SAUC search settings, the parsing of each
// control's value, and the link to the SAUC web search (sauc.lbl.gov).
//
// The settings are a small copyable struct, filled by CmdSaucControls and
// read by the program and the self-tests. The parsing functions are pure
// (no controls object), so the tests can check them directly.
//
// SAUC web form fields (sauc-1.2.1.html in the SAUC source):
//    Centering   P A B C F I R H (R and H: rhombohedral on hexagonal axes)
//    Algorithm   1 L1, 2 L2, 3 NCDist, 4 V7, 6 S6 (CS6Dist), 7 DC7unsrt
//                (5, D7, is no longer on the web form)
//    Similarity  1 Nearest, 2 Sphere, 3 Range
//    NumHits     maximum hits for Nearest and Sphere
//    RangeSphere sphere radius; UsePercent=yes: percent, no: Angstroms
//    SortbyFam   yes: sort by family, no: by distance
//    RangeA ... RangeGamma  ranges for the Range search (Angstroms, degrees)

#include <cctype>
#include <cstddef>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "LRL_Cell_Degrees.h"
#include "LRL_StringTools.h"
#include "StringMatcher.h"

namespace CmdSaucSettings {

   const int DEFAULT_ALGORITHM = 7;      // DC7unsrt
   const int DEFAULT_SIMILARITY = 1;     // Nearest
   const int DEFAULT_HITS = 50;
   const int MAX_HITS = 999;
   const double DEFAULT_RADIUS = 2.5;    // percent, as on the SAUC web form
   const bool DEFAULT_RADIUS_IS_PERCENT = true;
   const double MIN_RADIUS = 0.1;
   const double MAX_RADIUS_ANGSTROMS = 50.0;
   const double MAX_RADIUS_PERCENT = 100.0;
   const double DEFAULT_RANGE = 1.0;
   const double MIN_RANGE = 0.1;
   const double MAX_RANGE_LENGTH = 20.0;  // Angstroms
   const double MAX_RANGE_ANGLE = 10.0;   // degrees

   struct SaucSettings {
      int algorithm = DEFAULT_ALGORITHM;
      int similarity = DEFAULT_SIMILARITY;
      int hits = DEFAULT_HITS;
      double radius = DEFAULT_RADIUS;
      bool radiusIsPercent = DEFAULT_RADIUS_IS_PERCENT;
      double rangeA = DEFAULT_RANGE;
      double rangeB = DEFAULT_RANGE;
      double rangeC = DEFAULT_RANGE;
      double rangeAlpha = DEFAULT_RANGE;
      double rangeBeta = DEFAULT_RANGE;
      double rangeGamma = DEFAULT_RANGE;
   };

   // a metric name the user may type, and its SAUC Algorithm number
   struct MetricName {
      std::string name;
      int algorithm;
      std::string description;
   };

   inline const std::vector<MetricName>& MetricNames() {
      static const std::vector<MetricName> names = {
         { "L1", 1, "L1" },
         { "L2", 2, "L2" },
         { "NCDIST", 3, "NCDist (G6)" },
         { "G6", 3, "NCDist (G6)" },
         { "V7", 4, "V7" },
         { "D7", 5, "D7" },
         { "S6", 6, "S6 (CS6Dist)" },
         { "CS6DIST", 6, "S6 (CS6Dist)" },
         { "DC7UNSRT", 7, "DC7unsrt" },
         { "DC7U", 7, "DC7unsrt" },
      };
      return names;
   }

   inline std::string AlgorithmName(const int algorithm) {
      for (const MetricName& m : MetricNames()) {
         if (m.algorithm == algorithm) return m.description;
      }
      return "unknown";
   }

   inline std::string SimilarityName(const int similarity) {
      if (similarity == 1) return "Nearest";
      if (similarity == 2) return "Sphere";
      if (similarity == 3) return "Range";
      return "unknown";
   }

   // the text without blanks, upper case
   inline std::string Squeeze(const std::string& text) {
      std::string out;
      for (const char c : text) {
         if (!std::isspace(static_cast<unsigned char>(c))) out += c;
      }
      return LRL_StringTools::strToupper(out);
   }

   // the number at the start of text; ok is false if there is none
   inline double LeadingNumber(const std::string& text, bool& ok) {
      ok = false;
      try {
         size_t used = 0;
         const double x = std::stod(text, &used);
         ok = (used > 0);
         return x;
      }
      catch (...) {
         return 0.0;
      }
   }

   // METRIC: a name (fuzzy matched) or a number 1 to 7; -1 if neither
   inline int ParseMetric(const std::string& value) {
      const std::string st = Squeeze(value);
      for (const MetricName& m : MetricNames()) {
         if (st == m.name) return m.algorithm;
      }
      constexpr double matchThreshold = 0.2;
      VectorStringMatcher matcher(matchThreshold);
      for (const MetricName& m : MetricNames()) matcher.addString(m.name);
      std::string best;
      if (matcher.findBestMatch(st, best) && matcher.getTheta(st, best) < matchThreshold) {
         for (const MetricName& m : MetricNames()) {
            if (m.name == best) return m.algorithm;
         }
      }
      bool ok = false;
      const double x = LeadingNumber(st, ok);
      if (ok && x >= 1.0 && x <= 7.0 && x == static_cast<double>(static_cast<int>(x))) {
         return static_cast<int>(x);
      }
      return -1;
   }

   // DOMAIN: NEAREST, SPHERE or RANGE (fuzzy matched), or 1 to 3; -1 if none
   inline int ParseDomain(const std::string& value) {
      const std::string st = Squeeze(value);
      static const std::vector<std::string> names = { "NEAREST", "SPHERE", "RANGE" };
      for (size_t i = 0; i < names.size(); ++i) {
         if (st == names[i]) return static_cast<int>(i) + 1;
      }
      constexpr double matchThreshold = 0.3;
      VectorStringMatcher matcher(matchThreshold);
      for (const std::string& n : names) matcher.addString(n);
      std::string best;
      if (matcher.findBestMatch(st, best) && matcher.getTheta(st, best) < matchThreshold) {
         for (size_t i = 0; i < names.size(); ++i) {
            if (names[i] == best) return static_cast<int>(i) + 1;
         }
      }
      if (st == "1" || st == "2" || st == "3") return st[0] - '0';
      return -1;
   }

   // RADIUS: a number of Angstroms (0.1 to 50), or a number followed by %
   // (0.1 to 100 percent). Angstroms may be written with A or ANGSTROMS
   // after the number. ok is false for anything else.
   inline void ParseRadius(const std::string& value, double& radius, bool& isPercent, bool& ok) {
      const std::string st = Squeeze(value);
      bool numberOk = false;
      const double x = LeadingNumber(st, numberOk);
      const size_t firstUnit = st.find_first_not_of("0123456789.+-E");
      const std::string unit = (firstUnit == std::string::npos) ? std::string() : st.substr(firstUnit);
      ok = false;
      if (!numberOk) return;
      if (unit == "%" || unit == "PERCENT") {
         ok = (x >= MIN_RADIUS && x <= MAX_RADIUS_PERCENT);
         isPercent = true;
      }
      else if (unit.empty() || unit == "A" || unit == "ANGSTROM" || unit == "ANGSTROMS") {
         ok = (x >= MIN_RADIUS && x <= MAX_RADIUS_ANGSTROMS);
         isPercent = false;
      }
      if (ok) radius = x;
   }

   // HITS: 1 to 999; -1 otherwise
   inline int ParseHits(const std::string& value) {
      bool ok = false;
      const double x = LeadingNumber(Squeeze(value), ok);
      if (ok && x >= 1.0 && x <= static_cast<double>(MAX_HITS) && x == static_cast<double>(static_cast<int>(x))) {
         return static_cast<int>(x);
      }
      return -1;
   }

   // a range for the Range search: 0.1 to max; -1 otherwise
   inline double ParseRange(const std::string& value, const double max) {
      bool ok = false;
      const double x = LeadingNumber(Squeeze(value), ok);
      if (ok && x >= MIN_RANGE && x <= max) return x;
      return -1.0;
   }

   // the lattice letter sent to SAUC: P A B C F I R H, otherwise P
   inline std::string SaucCentering(const std::string& lattice) {
      static const std::string letters = "PABCFIRH";
      if (lattice.empty()) return "P";
      const char c = static_cast<char>(std::toupper(static_cast<unsigned char>(lattice[0])));
      return (letters.find(c) == std::string::npos) ? std::string("P") : std::string(1, c);
   }

   // the link to the SAUC web search for one cell
   inline std::string SaucLink(const std::string& lattice, const LRL_Cell_Degrees& cell, const SaucSettings& s) {
      std::ostringstream os;
      os << ";<a href=\"https://sauc.lbl.gov/sauc_cgi.py?OutputStyle=TEXT&"
         << "Centering=" << SaucCentering(lattice)
         << "&Algorithm=" << s.algorithm
         << "&A=" << cell[0]
         << "&B=" << cell[1]
         << "&C=" << cell[2]
         << "&Alpha=" << cell[3]
         << "&Beta=" << cell[4]
         << "&Gamma=" << cell[5]
         << "&NumHits=" << s.hits
         << "&Similarity=" << s.similarity
         << "&RangeSphere=" << s.radius
         << "&UsePercent=" << (s.radiusIsPercent ? "yes" : "no")
         << "&SortbyFam=" << "yes"
         << "&RangeA=" << s.rangeA
         << "&RangeAlpha=" << s.rangeAlpha
         << "&RangeB=" << s.rangeB
         << "&RangeBeta=" << s.rangeBeta
         << "&RangeC=" << s.rangeC
         << "&RangeGamma=" << s.rangeGamma
         << "&Flush=" << "DUMMY"
         << "\" target=\"_blank\""
         << " > sauc search </a>";
      return os.str();
   }

} // namespace CmdSaucSettings

#endif // CMD_SAUC_SETTINGS_H
