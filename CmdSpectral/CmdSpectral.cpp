// CmdSpectral.cpp (2026-12-16) -- lattice comparison by blurred spectra.
//
// Like CmdDists, each point is compared with the next one and with the first
// one. The spectral distance is shown beside NCDist, and an SVG file plots
// the two against each other. PATH n replaces the input cells by a straight
// S6 path through them. Help is in HelpSpectral.h, controls in
// CmdSpectralControls.h, the method in SpectralDistance.h, the self-tests in
// SpectralTests.h.

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "CmdSpectralControls.h"
#include "FileOperations.h"
#include "G6.h"
#include "GetDate.h"
#include "HelpSpectral.h"
#include "LatticeCell.h"
#include "LatticeConverter.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "NCDist.h"
#include "ProgramSetup.h"
#include "S6.h"
#include "SpectralDistance.h"
#include "SpectralTests.h"
#include "WebIO.h"

namespace {

   // one row of results: point n compared with point n-1 and with point 1
   struct DistanceRow {
      size_t index = 0;           // 0-based index of this point
      double spectralStep = 0.0;  // to the previous point
      double ncdistStep = 0.0;
      double spectralFirst = 0.0; // to the first point
      double ncdistFirst = 0.0;
   };

   // NaN when either cell could not be Niggli-reduced (see NiggliReducedForNCDist)
   double NCDistBetween(const G6& reduced1, const bool ok1, const G6& reduced2, const bool ok2) {
      if (!ok1 || !ok2) return std::nan("");
      G6 g1(reduced1);  // NCDist does not accept const
      G6 g2(reduced2);
      return NCDist(g1.data(), g2.data());
   }

   // Points on a straight line in S6 between successive input cells, using
   // the primitive cells. A line between two positive-definite metrics stays
   // positive definite, so every point is a valid lattice. The shared end
   // point of two segments is listed once.
   std::vector<LatticeCell> MakePath(const std::vector<LatticeCell>& inputs, const int pathPoints) {
      std::vector<LatticeCell> path;
      for (size_t i = 0; i + 1 < inputs.size(); ++i) {
         const S6 s1(LatticeConverter::MakePrimitiveCell(inputs[i].getLatticeType(), inputs[i].getCell()));
         const S6 s2(LatticeConverter::MakePrimitiveCell(inputs[i + 1].getLatticeType(), inputs[i + 1].getCell()));
         const int jStart = (i == 0) ? 0 : 1;
         for (int j = jStart; j < pathPoints; ++j) {
            const double t = static_cast<double>(j) / static_cast<double>(pathPoints - 1);
            const S6 s = (1.0 - t) * s1 + t * s2;
            path.emplace_back(G6(s), "P");
         }
      }
      return path;
   }

   std::vector<DistanceRow> ComputeRows(const std::vector<LatticeCell>& points,
      const SpectralSettings& settings) {
      std::vector<G6> reduced(points.size());
      std::vector<bool> reducedOK(points.size());
      for (size_t i = 0; i < points.size(); ++i) {
         G6 g;
         reducedOK[i] = NiggliReducedForNCDist(points[i], g);
         reduced[i] = g;
         if (!reducedOK[i]) {
            std::cout << "; Warning: Niggli reduction failed for point " << i + 1
               << "; its NCDist values are shown as n/a" << std::endl;
         }
      }
      std::vector<DistanceRow> rows;
      for (size_t i = 1; i < points.size(); ++i) {
         DistanceRow row;
         row.index = i;
         row.spectralStep = CompareCells(points[i - 1], points[i], settings).Selected(settings.algorithm);
         row.ncdistStep = NCDistBetween(reduced[i - 1], reducedOK[i - 1], reduced[i], reducedOK[i]);
         row.spectralFirst = CompareCells(points[0], points[i], settings).Selected(settings.algorithm);
         row.ncdistFirst = NCDistBetween(reduced[0], reducedOK[0], reduced[i], reducedOK[i]);
         rows.push_back(row);
      }
      return rows;
   }

   std::string FormatSpectral(const double d) {
      std::ostringstream os;
      os << std::setprecision(4) << d;
      return os.str();
   }

   std::string FormatNCDist(const double d) {
      if (std::isnan(d)) return "n/a";
      std::ostringstream os;
      os << std::fixed << std::setprecision(3) << d;
      return os.str();
   }

   std::string SettingsSummary(const SpectralSettings& s) {
      std::ostringstream os;
      os << "algorithm " << SpectralAlgorithmName(s.algorithm)
         << ", spectrum " << SpectralSpaceName(s.space)
         << ", points " << s.samplePoints
         << ", vectors " << s.vectorCount
         << ", blur " << s.relativeError
         << ", base width " << s.baseWidth
         << ", taper " << s.taperStart
         << ", scale " << ((s.scaleToUnitVolume) ? "VOLUME" : "NONE");
      return os.str();
   }

   void PrintTable(const std::vector<DistanceRow>& rows, const std::vector<LatticeCell>& points,
      const SpectralSettings& settings, const bool isPath) {
      const std::string spName = "Spectral";
      std::cout << "<pre style=\"font-size: 105%; line-height: 60%; display:inline;\" >;" << std::endl;
      std::cout << "; " << SettingsSummary(settings) << std::endl;
      std::cout << ";" << std::endl;
      std::cout << "; ordinals " << std::setw(12) << spName << std::setw(10) << "NCDist"
         << "  ||  ordinals " << std::setw(12) << spName << std::setw(10) << "NCDist" << std::endl;
      for (const DistanceRow& row : rows) {
         std::ostringstream step;
         step << row.index << "-" << row.index + 1;
         std::ostringstream first;
         first << "1-" << row.index + 1;
         std::cout << "; " << std::setw(8) << step.str()
            << std::setw(12) << FormatSpectral(row.spectralStep)
            << std::setw(10) << FormatNCDist(row.ncdistStep)
            << "  ||  " << std::setw(8) << first.str()
            << std::setw(12) << FormatSpectral(row.spectralFirst)
            << std::setw(10) << FormatNCDist(row.ncdistFirst) << std::endl;
      }
      std::cout << ";" << std::endl;
      std::cout << ((isPath) ? ";.......... path points (primitive) ......................... ordinals"
         : ";.......... input cells ....................................... ordinals") << std::endl;
      for (size_t i = 0; i < points.size(); ++i) {
         std::cout << "  " << points[i].getLatticeType() << " "
            << std::fixed << std::setprecision(3) << LRL_Cell_Degrees(points[i].getCell())
            << std::defaultfloat << std::setprecision(6) << "    " << i + 1 << std::endl;
      }
      std::cout << ";</pre>" << std::endl;
   }

   // ------------------------------------------------------------------------
   // SVG: left panel, both distances to the first point and between
   // successive points against ordinal (each scaled to its own maximum);
   // then two scatter plots of spectral distance against NCDist, one for
   // point 1 against point n and one for successive points, each with its
   // own scales.
   // ------------------------------------------------------------------------

   const int svgWidth = 1560;
   const int svgHeight = 680;
   const int panelSize = 400;
   const int leftX0 = 90;           // distances along the point list
   const int firstScatterX0 = 620;  // point 1 against point n
   const int stepScatterX0 = 1110;  // point n-1 against point n
   const int panelY0 = 80;   // top of both panels

   // Colors safe for red/green color blindness (Okabe-Ito palette). To a
   // deuteranope, orange looks yellow and blue stays blue, so the two differ
   // strongly; teal would look gray. Solid and dashed lines also tell the
   // series apart without color.
   const std::string spectralColor = "#E69F00";  // orange
   const std::string ncdistColor = "#0072B2";    // blue
   const std::string scatterColor = "#404040";   // dark gray

   std::string SvgNumber(const double d) {
      std::ostringstream os;
      os << std::setprecision(4) << d;
      return os.str();
   }

   std::string SvgText(const double x, const double y, const std::string& text,
      const int fontSize = 16, const std::string& anchor = "start") {
      std::ostringstream os;
      os << "<text x=\"" << x << "\" y=\"" << y << "\" font-size=\"" << fontSize
         << "\" text-anchor=\"" << anchor << "\" font-family=\"Arial, Helvetica, sans-serif\">"
         << text << "</text>" << std::endl;
      return os.str();
   }

   std::string SvgFrame(const int x0, const int y0) {
      std::ostringstream os;
      os << "<rect x=\"" << x0 << "\" y=\"" << y0 << "\" width=\"" << panelSize
         << "\" height=\"" << panelSize << "\" fill=\"none\" stroke=\"black\" stroke-width=\"1\" />" << std::endl;
      return os.str();
   }

   double SafeMax(const double m) {
      return (m > 0.0) ? m : 1.0;
   }

   std::string SvgPolyline(const std::vector<double>& xs, const std::vector<double>& ys,
      const std::string& color, const bool dashed) {
      std::ostringstream os;
      os << "<polyline fill=\"none\" stroke=\"" << color << "\" stroke-width=\"2.5\"";
      if (dashed) os << " stroke-dasharray=\"6,4\"";
      os << " points=\"";
      for (size_t i = 0; i < xs.size(); ++i) {
         if (std::isfinite(ys[i])) os << xs[i] << "," << ys[i] << " ";  // n/a values are left out
      }
      os << "\" />" << std::endl;
      return os.str();
   }

   // a short sample of a line for the legend
   std::string SvgLegendLine(const double x, const double y, const std::string& color, const bool dashed) {
      std::ostringstream os;
      os << "<line x1=\"" << x << "\" y1=\"" << y << "\" x2=\"" << x + 32 << "\" y2=\"" << y
         << "\" stroke=\"" << color << "\" stroke-width=\"3\"";
      if (dashed) os << " stroke-dasharray=\"6,4\"";
      os << " />" << std::endl;
      return os.str();
   }

   std::string SvgCircle(const double x, const double y, const std::string& color) {
      std::ostringstream os;
      os << "<circle cx=\"" << x << "\" cy=\"" << y << "\" r=\"4\" fill=\"" << color
         << "\" fill-opacity=\"0.6\" stroke=\"black\" stroke-width=\"0.3\" />" << std::endl;
      return os.str();
   }

   std::string MakeLeftPanel(const std::vector<DistanceRow>& rows, const std::string& spName) {
      double maxSpF = 0.0, maxNcF = 0.0, maxSpS = 0.0, maxNcS = 0.0;
      for (const DistanceRow& r : rows) {
         maxSpF = std::max(maxSpF, r.spectralFirst);
         maxSpS = std::max(maxSpS, r.spectralStep);
         if (!std::isnan(r.ncdistFirst)) maxNcF = std::max(maxNcF, r.ncdistFirst);
         if (!std::isnan(r.ncdistStep)) maxNcS = std::max(maxNcS, r.ncdistStep);
      }
      const double nRows = static_cast<double>(rows.size());
      std::vector<double> xs, ySpF, yNcF, ySpS, yNcS;
      for (size_t i = 0; i < rows.size(); ++i) {
         const double frac = (rows.size() > 1) ? static_cast<double>(i) / (nRows - 1.0) : 0.5;
         xs.push_back(leftX0 + frac * panelSize);
         ySpF.push_back(panelY0 + panelSize * (1.0 - rows[i].spectralFirst / SafeMax(maxSpF)));
         yNcF.push_back(panelY0 + panelSize * (1.0 - rows[i].ncdistFirst / SafeMax(maxNcF)));
         ySpS.push_back(panelY0 + panelSize * (1.0 - rows[i].spectralStep / SafeMax(maxSpS)));
         yNcS.push_back(panelY0 + panelSize * (1.0 - rows[i].ncdistStep / SafeMax(maxNcS)));
      }
      std::string s;
      s += SvgFrame(leftX0, panelY0);
      s += SvgText(leftX0 + panelSize / 2, panelY0 - 30, "Distances along the point list (each scaled to its maximum)", 18, "middle");
      s += SvgPolyline(xs, yNcF, ncdistColor, false);
      s += SvgPolyline(xs, ySpF, spectralColor, false);
      s += SvgPolyline(xs, yNcS, ncdistColor, true);
      s += SvgPolyline(xs, ySpS, spectralColor, true);
      s += SvgText(leftX0, panelY0 + panelSize + 22, "2", 14, "middle");
      s += SvgText(leftX0 + panelSize, panelY0 + panelSize + 22, std::to_string(rows.size() + 1), 14, "middle");
      s += SvgText(leftX0 + panelSize / 2, panelY0 + panelSize + 22, "point ordinal", 14, "middle");
      s += SvgText(leftX0 - 8, panelY0 + 5, "max", 14, "end");
      s += SvgText(leftX0 - 8, panelY0 + panelSize, "0", 14, "end");
      const int ly = panelY0 + panelSize + 50;
      s += SvgLegendLine(leftX0, ly - 5, spectralColor, false);
      s += SvgText(leftX0 + 40, ly, "orange solid: " + spName + " to point 1 (max " + SvgNumber(maxSpF) + ")", 14);
      s += SvgLegendLine(leftX0, ly + 15, ncdistColor, false);
      s += SvgText(leftX0 + 40, ly + 20, "blue solid: NCDist to point 1 (max " + SvgNumber(maxNcF) + ")", 14);
      s += SvgLegendLine(leftX0, ly + 35, spectralColor, true);
      s += SvgText(leftX0 + 40, ly + 40, "orange dashed: " + spName + " to previous point (max " + SvgNumber(maxSpS) + ")", 14);
      s += SvgLegendLine(leftX0, ly + 55, ncdistColor, true);
      s += SvgText(leftX0 + 40, ly + 60, "blue dashed: NCDist to previous point (max " + SvgNumber(maxNcS) + ")", 14);
      return s;
   }

   // one scatter plot, spectral distance against NCDist, with its own scales;
   // rows whose NCDist is n/a are left out
   std::string MakeScatterPanel(const int x0, const std::string& title,
      const std::vector<double>& ncdist, const std::vector<double>& spectral,
      const std::string& color) {
      double maxSp = 0.0;
      double maxNc = 0.0;
      for (size_t i = 0; i < ncdist.size(); ++i) {
         if (std::isnan(ncdist[i])) continue;
         maxSp = std::max(maxSp, spectral[i]);
         maxNc = std::max(maxNc, ncdist[i]);
      }
      maxSp = SafeMax(maxSp);
      maxNc = SafeMax(maxNc);
      std::string s;
      s += SvgFrame(x0, panelY0);
      s += SvgText(x0 + panelSize / 2, panelY0 - 30, title, 18, "middle");
      for (size_t i = 0; i < ncdist.size(); ++i) {
         if (std::isnan(ncdist[i])) continue;
         s += SvgCircle(x0 + panelSize * ncdist[i] / maxNc,
            panelY0 + panelSize * (1.0 - spectral[i] / maxSp), color);
      }
      s += SvgText(x0, panelY0 + panelSize + 22, "0", 14, "middle");
      s += SvgText(x0 + panelSize, panelY0 + panelSize + 22, SvgNumber(maxNc), 14, "middle");
      s += SvgText(x0 + panelSize / 2, panelY0 + panelSize + 22, "NCDist (A^2)", 14, "middle");
      s += SvgText(x0 - 8, panelY0 + 5, SvgNumber(maxSp), 14, "end");
      s += SvgText(x0 - 8, panelY0 + panelSize, "0", 14, "end");
      return s;
   }

   std::string MakeScatterPanels(const std::vector<DistanceRow>& rows, const std::string& spName) {
      std::vector<double> ncFirst, spFirst, ncStep, spStep;
      for (const DistanceRow& r : rows) {
         ncFirst.push_back(r.ncdistFirst);
         spFirst.push_back(r.spectralFirst);
         ncStep.push_back(r.ncdistStep);
         spStep.push_back(r.spectralStep);
      }
      std::string s;
      s += MakeScatterPanel(firstScatterX0, "Point 1 against point n", ncFirst, spFirst, scatterColor);
      s += MakeScatterPanel(stepScatterX0, "Point n-1 against point n", ncStep, spStep, scatterColor);
      const int ly = panelY0 + panelSize + 50;
      s += SvgText(firstScatterX0, ly, "vertical: " + spName + " distance", 14);
      s += SvgText(firstScatterX0, ly + 20, "horizontal: NCDist; each plot has its own scales", 14);
      return s;
   }

   std::string MakeSvg(const std::vector<DistanceRow>& rows, const SpectralSettings& settings,
      const std::string& fileName) {
      const std::string spName = "Spectral (" + SpectralAlgorithmName(settings.algorithm) + ")";
      std::ostringstream os;
      os << "<?xml version=\"1.0\" standalone=\"no\"?>" << std::endl;
      os << "<svg width=\"" << svgWidth << "\" height=\"" << svgHeight
         << "\" version=\"1.1\" xmlns=\"http://www.w3.org/2000/svg\">" << std::endl;
      os << "<desc>File name " << fileName << "</desc>" << std::endl;
      os << "<rect width=\"100%\" height=\"100%\" fill=\"white\" />" << std::endl;
      os << MakeLeftPanel(rows, spName);
      os << MakeScatterPanels(rows, spName);
      os << SvgText(leftX0, svgHeight - 45, SettingsSummary(settings), 14);
      os << SvgText(leftX0, svgHeight - 15, "LRL-WEB  CmdSpectral   " + GetDate(), 14);
      os << "</svg>" << std::endl;
      return os.str();
   }

} // namespace

int main(int argc, char* argv[]) {
   std::cout << "; CmdSpectral, lattice comparison by blurred spectra" << std::endl;

   try {
      WebIO webio(argc, argv, "CmdSpectral", 1);
      CmdSpectralControls controls;
      // web mode is set before input is read, so the input limits use the web values
      controls.setWebRun(webio.m_hasWebInstructions);
      const BasicProgramInput<CmdSpectralControls> dc_setup(argc, argv, "CmdSpectral", controls);

      if (controls.shouldShowHelp()) {
         ShowSpectralHelp();
         return 0;
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      const SpectralSettings settings = controls.getSettings();

      if (controls.shouldRunTests()) {
         RunSpectralTests(controls);
         if (dc_setup.getInputList().empty()) return 0;
      }

      const std::vector<LatticeCell>& inputs = dc_setup.getInputList();
      if (inputs.size() < 2) {
         throw std::runtime_error("; CmdSpectral requires at least 2 cells input");
      }

      const int pathPoints = controls.getPathPoints();
      const bool isPath = pathPoints >= 2;
      const std::vector<LatticeCell> points = (isPath) ? MakePath(inputs, pathPoints) : inputs;
      if (isPath) {
         std::cout << "; PATH " << pathPoints << " points per segment, "
            << points.size() << " points in all" << std::endl;
      }

      const std::vector<DistanceRow> rows = ComputeRows(points, settings);
      PrintTable(rows, points, settings, isPath);

      webio.CreateFilenamesAndLinks(1, controls.getPrefix());
      const std::string& outName = webio.m_FileNameList[0];
      FileOperations::Write(outName, MakeSvg(rows, settings, webio.m_basicfileNameList[0]));
      std::cout << "; CmdSpectral graphics file " << webio.m_FullfileNameList[0] << std::endl;

      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}