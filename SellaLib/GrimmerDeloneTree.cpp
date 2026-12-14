// GrimmerDeloneTree.cpp
//
// See GrimmerDeloneTree.h for the rationale. This file lays out its own
// node positions rather than reusing BravaisHeirarchy::BoilerPlate_1's
// hardcoded circle coordinates directly, because four of those nodes now
// need to grow into ellipses (one line per Delone sibling) and the
// original spacing (as little as 55px between some neighboring node
// centers) has no room for that. The layout below keeps the same
// topology -- same rows, same left-to-right ordering, same edges -- just
// spaced out enough for the largest node (mC, several Delone siblings) to
// fit without overlapping its neighbors. Positions are computed once in
// CreateNodePositionMap so RenderConnectingLines and RenderAllNodes always
// agree on where every node actually is.
//
// Page layout (2026-12-08, for the SELLA paper figure): the SVG is drawn
// at full size (no scale()), with larger fonts and boxes, the notes and
// legend tucked into the empty lower-left and lower-right corners, and a
// fixed physical size in mm. Two coordinate systems are used:
//   page coordinates    -- title, input line, projected fit, notes and
//                          legend; origin at the inside of the margin;
//   diagram coordinates -- node positions, edges and nesting labels, the
//                          same numbers as before; shifted onto the page
//                          by (DIAGRAM_DX, DIAGRAM_DY).
// The white margin is deliberately wide: LibreOffice Draw (SVG -> EPS)
// shifts the drawing up and left by about 40 units, and a narrower margin
// let it clip the title and the left and right edges.

#include "GrimmerDeloneTree.h"
#include "LRL_Cell_Degrees.h"
#include "LRL_StringTools.h"
#include "NestingCheckResults.h"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

   // Page: inside size, margin on every side, physical width.
   const double PAGE_INNER_WIDTH = 712.0;
   const double PAGE_INNER_HEIGHT = 1008.0;
   const double PAGE_MARGIN = 60.0;
   const double PAGE_WIDTH_MM = 180.0;

   // Offset from diagram coordinates to page coordinates. DIAGRAM_DY puts
   // the tops of the cubic boxes 44 units (3/8 inch at 180 mm) below the
   // input-cell line of the header.
   const double DIAGRAM_DX = -175.0;
   const double DIAGRAM_DY = 3.0;

   // Rectangle nodes (one Delone type).
   const double RECT_WIDTH = 130.0;
   const double RECT_HEIGHT = 60.0;
   const double RECT_TITLE_FONT = 21.0;
   const double RECT_VALUE_FONT = 16.0;

   // Ellipse nodes (several Delone types).
   const double ELLIPSE_RX = 84.0;
   const double ELLIPSE_LINE_STEP = 18.0;
   const double ELLIPSE_PADDING = 14.0;
   const double ELLIPSE_TITLE_FONT = 20.0;
   const double ELLIPSE_VALUE_FONT = 15.0;

   // Blue nesting labels.
   const double LABEL_FONT = 16.0;
   const double LABEL_LINE_HEIGHT = 19.0;
   const double LABEL_BASELINE = 17.0;     // first baseline below the box top
   const double LABEL_BOTTOM_PAD = 5.0;
   const double LABEL_CHAR_WIDTH = 0.53;   // estimated, as a fraction of the font size
   const double LABEL_SIDE_PAD = 10.0;

   // Title, notes and legend (page coordinates).
   const double TITLE_FONT = 24.0;
   const double INPUT_FONT = 18.0;
   const double NOTE_FONT = 16.0;
   const double NOTE_STEP = 20.0;
   const double NOTE_X = 8.0;
   const double FIT_NOTE_Y = 803.0;
   const double CITATION_Y = 903.0;        // lowest it goes; lower if the fits need room
   const double CITATION_GAP = 40.0;       // last fit baseline to citation baseline
   const double BOTTOM_PAD = 17.0;         // last baseline to the inside bottom of the page
   const double LEGEND_X = 456.0;
   const double LEGEND_Y = 811.0;

   // A^2 written as ASCII character references (Angstrom sign, superscript 2).
   const std::string ANGSTROM_SQUARED = "&#197;&#178;";

   // Matches BravaisHeirarchy::BoilerPlate_1's line vocabulary exactly:
   // SINGLE  -- one solid stroke, width 3 (primary chain edge)
   // DASHED  -- one dashed stroke, width 3 ("conjugate" relationship)
   // DOUBLE  -- black width 6 then white width 2 laid on the same
   //            coordinates (oC-mC only, in the original: "oS-mS linea/lineb")
   // TRIPLE  -- black width 10, white width 6, black width 2 layered the
   //            same way (oP-mP, oI-mC, oF-mC in the original)
   enum class LineStyle { SINGLE, DASHED, DOUBLE, TRIPLE };

   struct EdgeSpec {
      std::string from;
      std::string to;
      LineStyle style;

      EdgeSpec(const std::string& f, const std::string& t, const LineStyle s)
         : from(f), to(t), style(s) {
      }
   };

   inline std::vector<EdgeSpec> CreateEdgeList() {
      std::vector<EdgeSpec> edges;

      edges.push_back(EdgeSpec("cP", "tP", LineStyle::DASHED));
      edges.push_back(EdgeSpec("tP", "oP", LineStyle::SINGLE));

      edges.push_back(EdgeSpec("cF", "hR", LineStyle::DASHED));
      edges.push_back(EdgeSpec("cF", "tI", LineStyle::DASHED));
      edges.push_back(EdgeSpec("cI", "tI", LineStyle::DASHED));
      edges.push_back(EdgeSpec("tI", "oI", LineStyle::SINGLE));

      edges.push_back(EdgeSpec("cI", "hR", LineStyle::DASHED));
      edges.push_back(EdgeSpec("cP", "hR", LineStyle::DASHED));

      edges.push_back(EdgeSpec("hP", "oC", LineStyle::DASHED));
      edges.push_back(EdgeSpec("oC", "mP", LineStyle::SINGLE));
      edges.push_back(EdgeSpec("tP", "oC", LineStyle::SINGLE));

      edges.push_back(EdgeSpec("oC", "mC", LineStyle::DOUBLE));
      edges.push_back(EdgeSpec("oP", "mP", LineStyle::TRIPLE));
      edges.push_back(EdgeSpec("hR", "mC", LineStyle::DASHED));
      edges.push_back(EdgeSpec("tI", "oF", LineStyle::SINGLE));
      edges.push_back(EdgeSpec("oI", "mC", LineStyle::TRIPLE));
      edges.push_back(EdgeSpec("oF", "mC", LineStyle::TRIPLE));

      // aP->mP and aP->mS each have 2 rows in Grimmer's Table 4 (unique
      // axis b vs unique axis c -- alpha=gamma=90 vs alpha=beta=90), the
      // same shape as mS->oS's 2-row case, so they get the same DOUBLE
      // treatment (2026-08-28 correction -- the original single-line
      // rendering here didn't match its own convention).
      edges.push_back(EdgeSpec("mP", "aP", LineStyle::DOUBLE));
      edges.push_back(EdgeSpec("mC", "aP", LineStyle::DOUBLE));
      return edges;
   }

   // Splits on runs of blanks.
   inline std::vector<std::string> SplitOnBlanks(const std::string& s) {
      std::vector<std::string> tokens;
      std::istringstream is(s);
      std::string token;
      while (is >> token) {
         tokens.push_back(token);
      }
      return tokens;
   }

   inline std::string JoinTokens(const std::vector<std::string>& tokens,
      const size_t first, const size_t last) {
      std::string out;
      for (size_t i = first; i < last && i < tokens.size(); ++i) {
         if (!out.empty()) out += " ";
         out += tokens[i];
      }
      return out;
   }

} // anonymous namespace

bool GrimmerDeloneTree::IsMultiDeloneNode(const std::string& bravaisName) {
   return bravaisName == "mC" || bravaisName == "oI" ||
      bravaisName == "hR" || bravaisName == "tI" || bravaisName == "aP";
}

std::string GrimmerDeloneTree::CapitalizeLatticeLetter(const std::string& inputText) {
   // A cell typed as "p 10.25 10.74 ..." is shown as "P 10.25 10.74 ...":
   // a leading one-letter lattice symbol (P, I, F, C, R, H, ...) is
   // capitalized, as is conventional. Anything else is left as typed.
   std::string out = inputText;
   const size_t first = out.find_first_not_of(" \t");
   if (first == std::string::npos) return out;
   const size_t afterFirst = first + 1;
   const bool singleLetter = afterFirst >= out.size() || out[afterFirst] == ' ' || out[afterFirst] == '\t';
   if (singleLetter && std::isalpha(static_cast<unsigned char>(out[first]))) {
      out[first] = static_cast<char>(std::toupper(static_cast<unsigned char>(out[first])));
   }
   return out;
}

std::map<std::string, GrimmerDeloneTree::NodePosition> GrimmerDeloneTree::CreateNodePositionMap() {
   std::map<std::string, NodePosition> positions;

   // Diagram coordinates (unchanged by the 2026-12-08 page layout; the
   // whole diagram is shifted by DIAGRAM_DX, DIAGRAM_DY instead).

   // Cubic row
   positions["cP"] = NodePosition(250.0, 125.0);
   positions["cF"] = NodePosition(500.0, 125.0);
   positions["cI"] = NodePosition(750.0, 125.0);

   // Tetragonal / hexagonal / rhombohedral row
   positions["tP"] = NodePosition(250.0, 325.0);
   positions["hP"] = NodePosition(387.5, 325.0);
   positions["hR"] = NodePosition(562.5, 325.0);
   positions["tI"] = NodePosition(750.0, 325.0);

   // Orthorhombic row
   positions["oP"] = NodePosition(250.0, 525.0);
   positions["oC"] = NodePosition(387.5, 525.0);
   positions["oF"] = NodePosition(625.0, 525.0);
   positions["oI"] = NodePosition(787.5, 525.0);

   // Monoclinic row
   positions["mP"] = NodePosition(387.5, 725.0);
   positions["mC"] = NodePosition(625.0, 725.0);

   // Anorthic
   positions["aP"] = NodePosition(500.0, 937.5);

   return positions;
}

std::map<std::string, GrimmerDeloneTree::BravaisNodeData> GrimmerDeloneTree::CollectNodeData(
   GrimmerChains& chains) {

   std::map<std::string, BravaisNodeData> nodeData;

   for (const auto& oneChain : chains.GetChains()) {
      for (const auto& btype : oneChain.GetChain()) {
         const std::string bravaisName = btype.GetBravaisType();

         BravaisNodeData& data = nodeData[bravaisName];
         data.bravaisName = bravaisName;

         for (const auto& dtype : btype.GetDeloneTypes()) {
            const std::string deloneName = dtype.GetDeloneName();

            bool alreadyPresent = false;
            for (const auto& entry : data.deloneEntries) {
               if (entry.deloneName == deloneName) {
                  alreadyPresent = true;
                  break;
               }
            }
            if (!alreadyPresent) {
               data.deloneEntries.emplace_back(deloneName, dtype.GetFit());
            }
         }
      }
   }

   // Keep sibling order stable and readable (alphabetical) regardless of
   // which chain template happened to populate the node first.
   for (auto& mapEntry : nodeData) {
      std::sort(mapEntry.second.deloneEntries.begin(), mapEntry.second.deloneEntries.end(),
         [](const DeloneNodeEntry& a, const DeloneNodeEntry& b) {
            return a.deloneName < b.deloneName;
         });
   }

   return nodeData;
}

std::string GrimmerDeloneTree::FormatFitValue(const double fit) {
   std::ostringstream os;
   if (fit >= DBL_MAX || fit < 0.0) {
      os << "--";
   }
   else {
      // The fit itself (A^2), the same quantity as in the projected-fits
      // list, the fit plots and BravaisHeirarchy::ScoreLabels
      // (2026-11-23; previously its square root).
      os << std::fixed << std::setprecision(4) << fit;
   }
   return os.str();
}

std::string GrimmerDeloneTree::EscapeForSVG(const std::string& s) {
   std::string out;
   out.reserve(s.size());
   for (const char c : s) {
      switch (c) {
      case '&':  out += "&amp;";  break;
      case '<':  out += "&lt;";   break;
      case '>':  out += "&gt;";   break;
      default:   out += c;        break;
      }
   }
   return out;
}

std::string GrimmerDeloneTree::RenderBoldLabel(const double cx, const double y,
   const double fontSize, const std::string& text) {
   std::ostringstream ss;
   const std::string escaped = EscapeForSVG(text);
   const double offset = 0.45;

   // Four copies at (0,0)/(offset,0)/(0,offset)/(offset,offset): the
   // overlap thickens every stroke of the glyphs, same visual effect as
   // bold, without depending on font-weight or stroke support.
   const double dx[4] = { 0.0, offset, 0.0, offset };
   const double dy[4] = { 0.0, 0.0, offset, offset };
   for (int i = 0; i < 4; ++i) {
      ss << "  <text x=\"" << (cx + dx[i]) << "\" y=\"" << (y + dy[i])
         << "\" text-anchor=\"middle\" font-family=\"Arial\" font-size=\"" << fontSize
         << "\" font-weight=\"bold\" fill=\"black\">" << escaped << "</text>" << std::endl;
   }
   return ss.str();
}

std::string GrimmerDeloneTree::DisplayNameFor(const std::string& bravaisName) {
   if (bravaisName == "mC") return "mS";
   if (bravaisName == "oC") return "oS";
   return bravaisName;
}

std::string GrimmerDeloneTree::RenderRectNode(const BravaisNodeData& data, const NodePosition& pos) {
   std::ostringstream ss;

   const double x = pos.cx - RECT_WIDTH / 2.0;
   const double y = pos.cy - RECT_HEIGHT / 2.0;

   ss << "  <rect x=\"" << x << "\" y=\"" << y
      << "\" width=\"" << RECT_WIDTH << "\" height=\"" << RECT_HEIGHT
      << "\" rx=\"6\" fill=\"white\" stroke=\"black\" stroke-width=\"2\" />" << std::endl;

   ss << RenderBoldLabel(pos.cx, pos.cy - 6.0, RECT_TITLE_FONT, DisplayNameFor(data.bravaisName));

   // Single-Delone node: exactly one entry expected, but fall back
   // gracefully to the Bravais name alone if fit data isn't populated yet.
   if (!data.deloneEntries.empty()) {
      const DeloneNodeEntry& only = data.deloneEntries.front();
      ss << "  <text x=\"" << pos.cx << "\" y=\"" << (pos.cy + 19.0)
         << "\" text-anchor=\"middle\" font-family=\"Arial\" font-size=\"" << RECT_VALUE_FONT << "\">"
         << EscapeForSVG(only.deloneName) << " " << FormatFitValue(only.fit)
         << "</text>" << std::endl;
   }

   return ss.str();
}

std::string GrimmerDeloneTree::RenderEllipseNode(const BravaisNodeData& data, const NodePosition& pos) {
   std::ostringstream ss;

   const double siblingCount = static_cast<double>(data.deloneEntries.size());
   const double ry = (siblingCount + 1.0) * ELLIPSE_LINE_STEP / 2.0 + ELLIPSE_PADDING;

   ss << "  <ellipse cx=\"" << pos.cx << "\" cy=\"" << pos.cy
      << "\" rx=\"" << ELLIPSE_RX << "\" ry=\"" << ry
      << "\" fill=\"white\" stroke=\"black\" stroke-width=\"2\" />" << std::endl;

   // First line: the Bravais name, bold, at the top of the text block.
   double lineY = pos.cy - siblingCount * ELLIPSE_LINE_STEP / 2.0 + 6.0;
   ss << RenderBoldLabel(pos.cx, lineY, ELLIPSE_TITLE_FONT, DisplayNameFor(data.bravaisName));

   for (const auto& entry : data.deloneEntries) {
      lineY += ELLIPSE_LINE_STEP;
      ss << "  <text x=\"" << pos.cx << "\" y=\"" << lineY
         << "\" text-anchor=\"middle\" font-family=\"Arial\" font-size=\"" << ELLIPSE_VALUE_FONT << "\">"
         << EscapeForSVG(entry.deloneName) << " " << FormatFitValue(entry.fit)
         << "</text>" << std::endl;
   }

   return ss.str();
}

std::string GrimmerDeloneTree::RenderAllNodes(
   const std::map<std::string, BravaisNodeData>& nodeData,
   const std::map<std::string, NodePosition>& positions) {

   std::ostringstream ss;

   for (const auto& posEntry : positions) {
      const std::string& bravaisName = posEntry.first;
      const NodePosition& pos = posEntry.second;

      BravaisNodeData data;
      data.bravaisName = bravaisName;
      const auto found = nodeData.find(bravaisName);
      if (found != nodeData.end()) {
         data = found->second;
      }

      if (IsMultiDeloneNode(bravaisName)) {
         ss << RenderEllipseNode(data, pos);
      }
      else {
         ss << RenderRectNode(data, pos);
      }
   }

   return ss.str();
}

std::string GrimmerDeloneTree::RenderOneStroke(const NodePosition& from, const NodePosition& to,
   const std::string& color, const double width, const bool dashed) {
   std::ostringstream ss;
   ss << "  <line x1=\"" << from.cx << "\" y1=\"" << from.cy
      << "\" x2=\"" << to.cx << "\" y2=\"" << to.cy
      << "\" stroke=\"" << color << "\" stroke-width=\"" << width << "\"";
   if (dashed) {
      ss << " stroke-dasharray=\"10, 9\"";
   }
   ss << " />" << std::endl;
   return ss.str();
}

std::string GrimmerDeloneTree::RenderConnectingLines() {
   const std::map<std::string, NodePosition> positions = CreateNodePositionMap();
   const std::vector<EdgeSpec> edges = CreateEdgeList();

   std::ostringstream ss;

   for (const auto& edge : edges) {
      const auto fromIt = positions.find(edge.from);
      const auto toIt = positions.find(edge.to);
      if (fromIt == positions.end() || toIt == positions.end()) continue;

      const NodePosition& from = fromIt->second;
      const NodePosition& to = toIt->second;

      switch (edge.style) {
      case LineStyle::SINGLE:
         ss << RenderOneStroke(from, to, "black", 3.0, false);
         break;
      case LineStyle::DASHED:
         ss << RenderOneStroke(from, to, "black", 3.0, true);
         break;
      case LineStyle::DOUBLE:
         // Same coordinates, decreasing width, alternating black/white --
         // reproduces BoilerPlate_1's "linea"/"lineb" hollow-line look.
         ss << RenderOneStroke(from, to, "black", 6.0, false);
         ss << RenderOneStroke(from, to, "white", 2.0, false);
         break;
      case LineStyle::TRIPLE:
         ss << RenderOneStroke(from, to, "black", 10.0, false);
         ss << RenderOneStroke(from, to, "white", 6.0, false);
         ss << RenderOneStroke(from, to, "black", 2.0, false);
         break;
      }
   }

   return ss.str();
}

std::string GrimmerDeloneTree::RenderNestingLabels() {
   const std::map<std::string, NodePosition> positions = CreateNodePositionMap();
   const std::vector<EdgeSpec> edges = CreateEdgeList();
   const std::vector<NestingCheckResult> facts = CreateNestingCheckResults();

   std::ostringstream ss;

   for (const auto& edge : edges) {
      const auto fromIt = positions.find(edge.from);
      const auto toIt = positions.find(edge.to);
      if (fromIt == positions.end() || toIt == positions.end()) continue;

      // A fact is directional (parent -> child); an edge's from/to is
      // just line endpoints, so check both orderings. Collect every
      // matching fact -- a multi-Delone child (e.g. oI's O1B and O2)
      // can have more than one row for the same edge.
      std::vector<std::string> lines;
      const NodePosition* parentPos = nullptr;
      const NodePosition* childPos = nullptr;
      for (const auto& fact : facts) {
         const bool forward = fact.parentBravais == edge.from && fact.childBravais == edge.to;
         const bool backward = fact.parentBravais == edge.to && fact.childBravais == edge.from;
         if (!forward && !backward) continue;

         if (parentPos == nullptr) {
            parentPos = forward ? &fromIt->second : &toIt->second;
            childPos = forward ? &toIt->second : &fromIt->second;
         }

         std::string line;
         if (fact.ExcludesNothing()) {
            // Every tested sibling nests -- nothing for the chain-check
            // to get wrong here. Marked with an asterisk rather than
            // omitted, so the diagram shows the audit ran even where it
            // found no problem (see the legend in RenderFooter).
            line = fact.childDeloneType + " *";
         }
         else {
            line = fact.childDeloneType + " via ";
            if (fact.nestingSiblings.empty()) {
               // A real negative result (e.g. mC->hR/R3), not a missing
               // entry -- say so rather than rendering a blank line.
               line += "none confirmed";
            }
            else {
               for (size_t i = 0; i < fact.nestingSiblings.size(); ++i) {
                  if (i > 0) line += ", ";
                  line += fact.nestingSiblings[i];
               }
            }
         }
         lines.push_back(line);
      }
      if (lines.empty()) continue;

      // Label boxes, as (center x, top of box) in diagram coordinates.
      // All ten were checked by eye in the rendered paper figure
      // (2026-12-08), after the fonts were enlarged: O1B, O4, M4 and M1A
      // were moved by hand to clear lines and nodes, the others kept the
      // positions they already had. Keyed by (parent, child) of the fact.
      static const std::map<std::pair<std::string, std::string>, std::pair<double, double>> manualPositions = {
         { {"tI", "cF"}, {575.0, 165.0} },
         { {"tI", "cI"}, {750.0, 202.5} },
         { {"oI", "tI"}, {761.25, 413.5} },
         { {"oF", "tI"}, {700.0, 371.0} },
         { {"mC", "hR"}, {575.0, 426.0} },
         { {"mC", "oC"}, {489.0, 636.0} },
         { {"mC", "oI"}, {785.0, 620.0} },
         { {"mC", "oF"}, {612.5, 602.5} },
         { {"aP", "mP"}, {433.0, 811.25} },
         { {"aP", "mC"}, {560.0, 824.5} },
      };

      const std::string factParent = (parentPos == &fromIt->second) ? edge.from : edge.to;
      const std::string factChild = (parentPos == &fromIt->second) ? edge.to : edge.from;
      const auto overrideIt = manualPositions.find({ factParent, factChild });

      size_t maxLineLength = 0;
      for (const auto& line : lines) {
         maxLineLength = std::max(maxLineLength, line.size());
      }
      const double boxWidth = static_cast<double>(maxLineLength) * LABEL_FONT * LABEL_CHAR_WIDTH
         + LABEL_SIDE_PAD;
      const double boxHeight = LABEL_LINE_HEIGHT * static_cast<double>(lines.size()) + LABEL_BOTTOM_PAD;

      double mx;
      double boxTop;
      if (overrideIt != manualPositions.end()) {
         mx = overrideIt->second.first;
         boxTop = overrideIt->second.second;
      }
      else {
         // Fallback for any future edge without a checked position yet:
         // centered on a point biased toward the child, away from the
         // (often more crowded) parent. Known to be imprecise -- check
         // the real render before trusting it.
         const double childBias = 0.70;
         mx = parentPos->cx + childBias * (childPos->cx - parentPos->cx);
         const double my = parentPos->cy + childBias * (childPos->cy - parentPos->cy);
         boxTop = my - boxHeight / 2.0;
      }

      // One bordered backing rect covering every stacked line, so a
      // multi-fact edge reads as one labeled box, not several floating
      // ones.
      ss << "  <rect x=\"" << (mx - boxWidth / 2.0) << "\" y=\"" << boxTop
         << "\" width=\"" << boxWidth << "\" height=\"" << boxHeight << "\" rx=\"3\" "
         << "fill=\"white\" stroke=\"#0055AA\" stroke-width=\"1\" />" << std::endl;

      double lineY = boxTop + LABEL_BASELINE;
      for (const auto& line : lines) {
         ss << "  <text x=\"" << mx << "\" y=\"" << lineY
            << "\" text-anchor=\"middle\" font-family=\"Arial\" font-size=\"" << LABEL_FONT << "\" "
            << "font-style=\"italic\" fill=\"#0055AA\">"
            << EscapeForSVG(line) << "</text>" << std::endl;
         lineY += LABEL_LINE_HEIGHT;
      }
   }

   return ss.str();
}

std::string GrimmerDeloneTree::RenderTextLine(const double x, const double y, const double fontSize,
   const std::string& color, const std::string& svgText) {
   std::ostringstream ss;
   ss << "  <text x=\"" << x << "\" y=\"" << y << "\" font-family=\"Arial\" font-size=\""
      << fontSize << "\" fill=\"" << color << "\">" << svgText << "</text>" << std::endl;
   return ss.str();
}

std::string GrimmerDeloneTree::RenderHeader(const LatticeCell& input, const S6& reducedLattice,
   const double innerHeight) {
   static_cast<void>(reducedLattice);
   std::ostringstream ss;

   const double pageWidth = PAGE_INNER_WIDTH + 2.0 * PAGE_MARGIN;
   const double pageHeight = innerHeight + 2.0 * PAGE_MARGIN;
   const double pageHeightMM = PAGE_WIDTH_MM * pageHeight / pageWidth;

   ss << "<?xml version=\"1.0\" standalone=\"no\" ?>" << std::endl;
   ss << "<svg width=\"" << PAGE_WIDTH_MM << "mm\" height=\""
      << std::fixed << std::setprecision(1) << pageHeightMM << "mm\"";
   ss.unsetf(std::ios_base::floatfield);
   ss << std::setprecision(6);
   ss << " viewBox=\"0 0 " << pageWidth << " " << pageHeight << "\" version=\"1.1\" "
      << "xmlns=\"http://www.w3.org/2000/svg\">" << std::endl;

   // White page, full size. The stroke keeps its edge inside Draw's
   // bounding box.
   ss << "<rect x=\"0\" y=\"0\" width=\"" << pageWidth << "\" height=\"" << pageHeight
      << "\" fill=\"white\" stroke=\"white\" stroke-width=\"1\" />" << std::endl;

   // Page coordinates from here until RenderFooter closes the group.
   ss << "<g transform=\"translate(" << PAGE_MARGIN << "," << PAGE_MARGIN << ")\">" << std::endl;

   ss << "  <text x=\"" << NOTE_X << "\" y=\"28\" font-family=\"Arial\" font-size=\"" << TITLE_FONT
      << "\">SELLA results by Delone type (fits in " << ANGSTROM_SQUARED << ")</text>" << std::endl;
   ss << "  <text x=\"" << NOTE_X << "\" y=\"54\" font-family=\"Arial\" font-size=\"" << INPUT_FONT
      << "\">Input cell: " << EscapeForSVG(CapitalizeLatticeLetter(input.GetInput())) << "</text>" << std::endl;
   return ss.str();
}

std::string GrimmerDeloneTree::RenderDiagramStart() {
   std::ostringstream ss;
   ss << "<g transform=\"translate(" << DIAGRAM_DX << "," << DIAGRAM_DY << ")\">" << std::endl;
   return ss.str();
}

std::string GrimmerDeloneTree::RenderDiagramEnd() {
   std::ostringstream ss;
   ss << "</g>" << std::endl;
   return ss.str();
}

std::vector<std::string> GrimmerDeloneTree::FitNoteLines(const std::vector<std::string>& matches) {
   // A match line looks like
   //   P    10.739    10.739    21.084   101.056    92.306   122.992  M1B 0.150043
   // and becomes three short lines (type and fit; centering and lengths;
   // angles) so it fits beside the diagram. Any line not in that form is
   // kept whole. The returned lines are already escaped for SVG.
   std::vector<std::string> lines;
   lines.push_back(matches.size() > 1 ? "Projected best fits:" : "Projected best fit:");

   for (const auto& match : matches) {
      const std::vector<std::string> tokens = SplitOnBlanks(match);
      if (tokens.size() == 9) {
         lines.push_back(EscapeForSVG(tokens[7] + "  " + tokens[8]) + " " + ANGSTROM_SQUARED);
         lines.push_back(EscapeForSVG(JoinTokens(tokens, 0, 4)));
         lines.push_back(EscapeForSVG(JoinTokens(tokens, 4, 7)));
      }
      else {
         lines.push_back(EscapeForSVG(JoinTokens(tokens, 0, tokens.size())));
      }
   }
   return lines;
}

std::string GrimmerDeloneTree::RenderProjectedFits(const std::vector<std::string>& fitLines) {
   std::ostringstream ss;

   // Lower-left corner, page coordinates. The column is clear of the
   // diagram all the way down, so any number of matches fits; ProduceSVG
   // moves the citation and the bottom of the page down to suit.
   double y = FIT_NOTE_Y;
   for (const auto& line : fitLines) {
      ss << RenderTextLine(NOTE_X, y, NOTE_FONT, "black", line);
      y += NOTE_STEP;
   }

   return ss.str();
}

std::string GrimmerDeloneTree::RenderFooter(const double citationY) {
   std::ostringstream ss;
   const std::string grey = "#444444";

   // Citation, lower-left corner, page coordinates, below the fits.
   ss << RenderTextLine(NOTE_X, citationY, NOTE_FONT, grey, "After Grimmer (2015),");
   ss << RenderTextLine(NOTE_X, citationY + NOTE_STEP, NOTE_FONT, grey, "Acta Cryst. A71, 143-149.");

   // Legend, lower-right corner, page coordinates.
   const char* const legend[] = {
      "Solid lines: normal-subgroup",
      "relationships.",
      "Dashed lines: conjugate-",
      "subgroup relationships.",
      "Double/triple strokes: that many",
      "distinct conditions give the",
      "same specialization.",
      "Ellipses: more than one Delone",
      "type. *: every tested sibling",
      "nests here; excludes nothing.",
   };
   double y = LEGEND_Y;
   for (const char* const line : legend) {
      ss << RenderTextLine(LEGEND_X, y, NOTE_FONT, grey, line);
      y += NOTE_STEP;
   }

   ss << "</g>" << std::endl;
   ss << "</svg>" << std::endl;
   return ss.str();
}

std::string GrimmerDeloneTree::ProduceSVG(
   GrimmerChains& chains,
   const LatticeCell& input,
   const std::vector<std::string>& matches,
   const S6& reducedLattice) {

   const std::map<std::string, BravaisNodeData> nodeData = CollectNodeData(chains);
   const std::map<std::string, NodePosition> positions = CreateNodePositionMap();

   // Lay out the lower-left notes first: more matching cells push the
   // citation, and if need be the bottom of the page, further down.
   const std::vector<std::string> fitLines = FitNoteLines(matches);
   const double lastFitY = FIT_NOTE_Y + NOTE_STEP * static_cast<double>(fitLines.size() - 1);
   const double citationY = std::max(CITATION_Y, lastFitY + CITATION_GAP);
   const double innerHeight = std::max(PAGE_INNER_HEIGHT, citationY + NOTE_STEP + BOTTOM_PAD);

   std::string svg;
   svg += RenderHeader(input, reducedLattice, innerHeight);
   svg += RenderDiagramStart();
   svg += RenderConnectingLines();
   svg += RenderAllNodes(nodeData, positions);
   svg += RenderNestingLabels();
   svg += RenderDiagramEnd();
   svg += RenderProjectedFits(fitLines);
   svg += RenderFooter(citationY);
   return svg;
}
