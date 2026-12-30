// FigureGrassmannian.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "FigureGrassmannianControls.h"
#include "FileOperations.h"
#include "HelpFigureGrassmannian.h"
#include "LatticeCell.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "LRL_CreateFileName.h"
#include "LRL_DataToSVG.h"
#include "LRL_StringTools.h"
#include "LRL_ToString.h"
#include "LRL_Vector3.h"
#include "ProgramSetup.h"
#include "S6.h"
#include "SVG_Tools.h"
#include "ProgramHeader.h"

static const std::string axisWidth("\"18\"");
static const std::string mainArcWidth("\"16\"");
static const std::string secondArcWidth("\"12\"");

static const double radius = 1000.0;
static const double axisLength = 1200.;
const size_t stepCount = 100;

static const double rad = 180.0 / (4.0 * atan(1.0));
const Vector_3 displacement(500, 100, 0);
const double xrotation = -80. / rad;
const double zrotation = 10. / rad;
const double stereoRotation = 0.0 / rad;
const Matrix_3x3 matrixToOrientVectors(
   Vector_3(1, 0, 0).Rotmat(stereoRotation)*
   Vector_3(1, 0, 0).Rotmat(xrotation)*
   Vector_3(0, 0, 1).Rotmat(zrotation));

std::vector<std::string> PDB_Circles(const std::vector<Vector_3>& v) {
   static const std::string quote("\"");
   std::vector<std::string> vs;
   for (size_t i = 0; i < v.size(); ++i) {
      const std::string s = std::string("<circle ") +
         std::string(" cx=") + quote + LRL_ToString(v[i][0]) + quote +
         std::string(" cy=") + quote + LRL_ToString(v[i][1]) + quote +
         std::string(" r=") + quote + LRL_ToString(2) + quote +
         std::string(" color= \"black\" ") +
         " />\n";
      vs.push_back(s);
   }
   return vs;
}

std::vector<Vector_3>  RelineSegment(const Vector_3& u, const Vector_3& v) {

   std::vector<Vector_3> vv;

   const double sizeu = u.norm();

   const Vector_3 stepSize = (v - u) / stepCount;
   for (size_t i = 0; i < stepCount + 1; ++i) {
      const Vector_3 nextpos = u + double(i) * stepSize;
      vv.push_back(sizeu * nextpos / nextpos.norm());
   }
   return vv;
}

std::vector<Vector_3> Reline(const double lineRadius) {
   const Vector_3 a1(lineRadius * Vector_3(1, 0, 0));
   const Vector_3 a2(lineRadius * Vector_3(0, 1, 0));
   const Vector_3 a3(lineRadius * Vector_3(0, 0, 1));

   std::vector<Vector_3> vv;
   const std::vector<Vector_3> v1(RelineSegment(a1, a2));
   const std::vector<Vector_3> v2(RelineSegment(a2, a3));
   const std::vector<Vector_3> v3(RelineSegment(a3, a1));
   vv = v1;
   vv.insert(vv.end(), v2.begin(), v2.end());
   vv.insert(vv.end(), v3.begin(), v3.end());
   return vv;
}

std::string DrawCell(const std::string& color, const Vector_3& vin) {
   const Vector_3 v(matrixToOrientVectors * vin + displacement);
   return
      "<circle fill=\"none\" stroke=\"" + color + "\" stroke-width=" + axisWidth
      + LRL_DataToSVG(" x1=\"", displacement[0], "\"")
      + LRL_DataToSVG(" y1=\"", displacement[1], "\"")
      + LRL_DataToSVG(" x2=\"", v[0], "\"")
      + LRL_DataToSVG(" y2=\"", v[1], "\" ")
      + " />";
}

std::string ToSVGFromOriginToPoint(const std::string& color, const Vector_3& vin) {
   const Vector_3 v(matrixToOrientVectors * vin + displacement);
   return
      "<line fill=\"none\" stroke=\"" + color + "\" stroke-width=" + axisWidth
      + LRL_DataToSVG(" x1=\"", displacement[0], "\"")
      + LRL_DataToSVG(" y1=\"", displacement[1], "\"")
      + LRL_DataToSVG(" x2=\"", v[0], "\"")
      + LRL_DataToSVG(" y2=\"", v[1], "\" ")
      + " />";
}

std::string MakeRotate(const double angle, const double x, const double y) {
   return
      " transform = \"rotate(" + LRL_ToString(angle) + ", " + LRL_ToString(x) + ", " + LRL_ToString(y) + ")\"";
}

std::string ToSVGFromText(const std::string& label, const std::string& color, const Vector_3& vin) {
   const Vector_3 v(matrixToOrientVectors * vin + displacement);

   return
      "<text  stroke= \"" + color + "\" font-family = \"sans-serif\" font-size=\"60\" fill=\""
      + color + "\" stroke-width=\"3\" "
      + LRL_DataToSVG(" x=\"", v[0], "\"")
      + LRL_DataToSVG(" y=\"", v[1], "\"")
      + MakeRotate(90, v[0], v[1])
      + " > "
      + label
      + " </text>";
}

std::vector<std::string> CreateAxisLabels() {
   std::vector<std::string> vsvg;
   const Vector_3 v1(axisLength, 0, 0);
   const Vector_3 v2(0, axisLength, 0);
   const Vector_3 v3(0, 0, axisLength);
   const Vector_3 v4(0, 0, radius);

   vsvg.push_back(ToSVGFromText("s4 = a.d", "black", v1));
   vsvg.push_back(ToSVGFromText("s5 = b.d", "black", v2));
   vsvg.push_back(ToSVGFromText("s6 = c.d", "black", v3));

   return vsvg;
}

std::string CreateAxes() {
   const Matrix_3x3 m = Vector_3(1., 1., 1.).Rotmat(120.0 / rad);

   const Vector_3 v1(axisLength, 0, 0);
   const Vector_3 v2(0, axisLength, 0);
   const Vector_3 v3(0, 0, axisLength);
   const Vector_3 v4(0, 0, radius);

   const std::string s3 = ToSVGFromOriginToPoint("black", v3);
   const std::string s4 = ToSVGFromOriginToPoint("rgb(150, 150, 150)", v4);
   const std::string s5 = ToSVGFromOriginToPoint("black", 0.18 * v4);
   const std::string s1 = ToSVGFromOriginToPoint("black", v1);
   const std::string s2 = ToSVGFromOriginToPoint("black", v2);

   return
      s1 + " \n" +
      s2 + " \n" +
      s3 + " \n" +
      s4 + " \n" +
      s5 + " \n\n";
}

std::string CreatePolylineFromPoints(const std::string& color, const std::string& width, const std::vector<Vector_3>& v) {
   const std::string dashMode("");
   const std::string strokeWidth = "\" stroke-width=" + width + "";
   std::string svg = LRL_DataToSVG("   <polyline fill=\"none\" stroke=\"", color, strokeWidth, "  points=\" ");
   for (size_t i = 0; i < v.size(); ++i) {
      const Vector_3 vd(matrixToOrientVectors * v[i] + displacement);
      svg += LRL_DataToSVG(vd[0]) + " " + LRL_DataToSVG(vd[1]) + ",  ";
   }

   svg += "\"/> \n\n";
   return svg;
}

std::vector<Vector_3> RotateArc(const Matrix_3x3& m, const std::vector<Vector_3>& vin) {
   std::vector<Vector_3> v;

   for (size_t i = 0; i < vin.size(); ++i) {
      v.push_back(m * vin[i]);
   }
   return v;
}

// quarter circle of the given radius in the xy plane, from the x axis to the y axis
std::vector<Vector_3> MakeArcXY() {
   const double angle = 90.0 / rad;
   const Vector_3 rotationAxis(0., 0., 1.);
   const Matrix_3x3 stepMatrix = rotationAxis.Rotmat(angle / double(stepCount));

   const Vector_3 initialPoint(radius, 0., 0.);
   std::vector<Vector_3> arc_xy(1, initialPoint);
   Vector_3 nextPoint(initialPoint);
   arc_xy.push_back(nextPoint);
   for (size_t i = 0; i < stepCount; ++i) {
      nextPoint = stepMatrix * nextPoint;
      arc_xy.push_back(nextPoint);
   }
   return arc_xy;
}

// the three dashed arcs: cells with two equal edges
std::vector<std::vector<Vector_3> > MakeDashedArcs() {
   static const Matrix_3x3 m90x(Vector_3(1, 0, 0).Rotmat(90. / rad));
   static const Matrix_3x3 m90y(Vector_3(0, 1, 0).Rotmat(-90. / rad));
   static const Matrix_3x3 m45x(Vector_3(1, 0, 0).Rotmat(45. / rad));
   static const Matrix_3x3 m45y(Vector_3(0, 1, 0).Rotmat(45. / rad));
   static const Matrix_3x3 m90temp(Vector_3(0, 1, 0).Rotmat(0. / rad));
   static const Matrix_3x3 m45z(Vector_3(0, 0, 1).Rotmat(45. / rad) * m90temp);

   const std::vector<Vector_3> arc_xy = MakeArcXY();
   const std::vector<Vector_3> arc_yz(RotateArc(m90x, arc_xy));
   const std::vector<Vector_3> arc_xz(RotateArc(m90y, arc_xy));

   std::vector<std::vector<Vector_3> > arcs;
   arcs.push_back(RotateArc(m45x, arc_xy));
   arcs.push_back(RotateArc(m45z, arc_yz));
   arcs.push_back(RotateArc(m45y, arc_xz));
   return arcs;
}

std::string  CreateArcs() {
   static const Matrix_3x3 m90x(Vector_3(1, 0, 0).Rotmat(90. / rad));

   const std::vector<Vector_3> arc_xy = MakeArcXY();
   std::vector<Vector_3> partial(arc_xy);
   partial.erase(partial.begin(), partial.begin() + static_cast<std::ptrdiff_t>(stepCount / 1.135));
   const std::vector<Vector_3> arc_yz_hidden(RotateArc(m90x, partial));

   std::string s;
   const std::vector<Vector_3> v = Reline(radius);
   s += CreatePolylineFromPoints("black", mainArcWidth, v);
   s += CreatePolylineFromPoints("rgb(150,150,150)", mainArcWidth, arc_yz_hidden);

   const std::vector<std::vector<Vector_3> > dashed = MakeDashedArcs();
   for (size_t i = 0; i < dashed.size(); ++i) {
      s += CreatePolylineFromPoints("black\" stroke-dasharray = \"20, 10", secondArcWidth, dashed[i]);
   }
   return s;
}

std::vector<Vector_3> ScalePoints(const std::vector < Vector_3>& vin) {
   std::vector<Vector_3> vout;
   for (size_t i = 0; i < vin.size(); ++i) {
      const Vector_3 vtemp = -radius * vin[i] / vin[i].Norm();
      const Vector_3 v(matrixToOrientVectors * vtemp + displacement);
      vout.push_back(v);
   }
   return vout;
}

std::string ConcatenateStrings(const std::vector<std::string>& vs) {
   std::string s;
   for (size_t i = 0; i < vs.size(); ++i) {
      s += vs[i];
   }
   return s;
}

std::string CreateCells(const std::vector<Vector_3>& points) {
   const std::vector<Vector_3> scaled(ScalePoints(points));
   const std::vector<std::string> vs(PDB_Circles(scaled));
   return (ConcatenateStrings(vs));
}

std::vector<std::string> CreateContent(const std::vector<Vector_3>& points) {

   const std::string s = CreateAxes() +
      "\n\n" + CreateArcs() +
      "\n\n" + CreateCells(points) + "\n";

   const std::vector<std::string> vs(1, s);
   return vs;
}

std::string MoveAxisLabel(const std::string& s, const std::string& delx, const std::string dely) {
   std::string output;
   output += "<g transform=\"translate(" + delx + ", " + dely + ") scale(1 1) rotate(0)\">\n";
   output += "<g transform=\"translate(0, 2000) scale(1 1) rotate(-90)\">\n";
   output += s;
   output += "</g>\n</g>\n\n";
   return output;
}

std::string TransformText(const std::string s) {
   std::string output;
   output += "\n";
   output += "<g transform=\"translate(0, 0) scale(1 1) rotate(0)\">\n";
   output += "<g transform=\"translate(0, 2000) scale(1 1) rotate(-90)\">\n";
   output += s;
   output += "</g>\n</g>\n";
   return output;
}

std::string TransformOutput(const std::string& s) {
   std::string output;
   output += "<g transform=\"translate(0, 2000) scale(1 1) rotate(-90)\">\n";
   output += s;
   output += "\n</g>\n";
   return output;
}

// (s4, s5, s6) of each input cell; warns for cells that are not orthorhombic
std::vector<Vector_3> PointsFromInput(const std::vector<LatticeCell>& inputList) {
   std::vector<Vector_3> points;
   for (size_t i = 0; i < inputList.size(); ++i) {
      const S6 s6(inputList[i].getCell());
      const double tolerance = 1.0E-6 * s6.norm();
      if (std::abs(s6[0]) > tolerance || std::abs(s6[1]) > tolerance || std::abs(s6[2]) > tolerance) {
         std::cout << "; Warning: cell " << (i + 1) << " is not orthorhombic (s1, s2, s3 not 0);"
            << " its dot uses only s4, s5, s6" << std::endl;
      }
      points.push_back(Vector_3(s6[3], s6[4], s6[5]));
   }
   return points;
}

std::string MakeFigure(const std::vector<Vector_3>& points) {
   const std::string header = ImageHeader(2000, 2000) + "\n\n";
   const std::vector<std::string> content(CreateContent(points));
   const std::vector<std::string> labels = CreateAxisLabels();
   const std::vector<std::string> footer = ImageFooter("");

   std::string output = header + TransformOutput(LRL_StringTools::ConcatanateStrings(content));
   output += MoveAxisLabel(labels[0] + "\n", "20", "20");
   output += MoveAxisLabel(labels[1] + "\n", "20", "20");
   output += MoveAxisLabel(labels[2] + "\n", "-120", "-20");
   output += LRL_StringTools::ConcatanateStrings(footer);
   return output;
}

// ---------------------------------------------------------------------------
// Self-tests (control TEST)
// ---------------------------------------------------------------------------

void PrintTestSeparator() {
   std::cout << ";" << std::endl;
   std::cout << "; ==============================================================================" << std::endl;
}

// the position of a cell's dot on the sphere, before the figure is oriented
Vector_3 DotOnSphere(const LRL_Cell& cell) {
   const S6 s6(cell);
   const Vector_3 v(s6[3], s6[4], s6[5]);
   return -radius * v / v.Norm();
}

double DistanceToPolyline(const Vector_3& p, const std::vector<Vector_3>& line) {
   double best = (p - line[0]).Norm();
   for (size_t i = 0; i + 1 < line.size(); ++i) {
      const Vector_3 seg = line[i + 1] - line[i];
      const double len2 = seg.Dot(seg);
      double t = (len2 > 0.0) ? (p - line[i]).Dot(seg) / len2 : 0.0;
      t = std::max(0.0, std::min(1.0, t));
      best = std::min(best, (p - (line[i] + t * seg)).Norm());
   }
   return best;
}

struct DashedArcCase {
   std::string cell;
   std::string label;
   int expectedArcs;   // how many of the three dashed arcs the dot lies on
};

// cells with two equal edges lie on exactly one dashed arc, the cubic cell
// on all three, and a cell with three different edges on none
int TestDashedArcs() {
   const std::vector<DashedArcCase> cases{
      { "10 15 15 90 90 90", "b = c", 1 },
      { "10 10 15 90 90 90", "a = b", 1 },
      { "15 10 15 90 90 90", "a = c", 1 },
      { "10 10 10 90 90 90", "cubic", 3 },
      { "10 11 12 90 90 90", "three different edges", 0 },
   };
   const std::vector<std::vector<Vector_3> > arcs = MakeDashedArcs();
   const double tolerance = 1.0;   // figure units; the sphere radius is 1000
   int failures = 0;
   for (size_t i = 0; i < cases.size(); ++i) {
      const Vector_3 p = DotOnSphere(LRL_Cell(cases[i].cell));
      int onArcs = 0;
      for (size_t k = 0; k < arcs.size(); ++k) {
         if (DistanceToPolyline(p, arcs[k]) < tolerance) ++onArcs;
      }
      const bool ok = onArcs == cases[i].expectedArcs;
      std::cout << ";   " << ((ok) ? "PASS  " : "FAIL  ") << "P " << cases[i].cell << "  (" << cases[i].label
         << ")  on " << onArcs << " dashed arc(s), expected " << cases[i].expectedArcs << std::endl;
      if (!ok) ++failures;
   }
   return failures;
}

// every dot of an orthorhombic cell lies on the sphere, in the positive eighth
int TestDotsOnSphere() {
   const std::vector<std::string> cells{
      "10 11 12 90 90 90", "5 20 30 90 90 90", "1 1 100 90 90 90", "50 7 3 90 90 90" };
   int failures = 0;
   for (size_t i = 0; i < cells.size(); ++i) {
      const Vector_3 p = DotOnSphere(LRL_Cell(cells[i]));
      const bool ok = std::abs(p.Norm() - radius) < 1.0E-8 * radius && p[0] > 0.0 && p[1] > 0.0 && p[2] > 0.0;
      std::cout << ";   " << ((ok) ? "PASS  " : "FAIL  ") << "P " << cells[i] << "  dot at radius " << p.Norm() << std::endl;
      if (!ok) ++failures;
   }
   return failures;
}

struct TestEntry {
   std::string title;
   std::function<int()> run;
};

std::vector<TestEntry> MakeTestTable() {
   return {
      { "dots of orthorhombic cells lie on the positive eighth of the sphere", TestDotsOnSphere },
      { "dashed arcs: cells with two equal edges, crossing at the cubic point", TestDashedArcs },
   };
}

void ListTests(const std::vector<TestEntry>& tests) {
   std::cout << "; Available tests" << std::endl;
   for (size_t i = 0; i < tests.size(); ++i) {
      std::cout << ";   TEST " << (i + 1) << "  " << tests[i].title << std::endl;
   }
}

int RunTests(const FigureGrassmannianControls& controls) {
   ShowProgramHeader("FigureGrassmannian -- TEST");
   const std::vector<TestEntry> tests = MakeTestTable();
   const int nTests = static_cast<int>(tests.size());
   std::cout << "; FigureGrassmannian self-tests" << std::endl;
   for (const int n : controls.getTestNumbers()) {
      if (n >= 999) {
         ListTests(tests);
         return 0;
      }
      if (n > nTests) {
         std::cout << "; Warning: there is no test " << n
            << " (tests are 1 to " << nTests << ")" << std::endl;
      }
   }
   int failures = 0;
   int testsRun = 0;
   for (int n = 1; n <= nTests; ++n) {
      if (!controls.shouldRunTest(n)) continue;
      PrintTestSeparator();
      std::cout << "; TEST " << n << "  " << tests[n - 1].title << std::endl;
      failures += tests[n - 1].run();
      ++testsRun;
   }
   PrintTestSeparator();
   if (testsRun == 0) {
      std::cout << "; No tests run" << std::endl;
   }
   else {
      std::cout << "; TESTS " << ((failures == 0) ? "PASSED" : "FAILED")
         << "  (tests run: " << testsRun << ", failures: " << failures << ")" << std::endl;
   }
   return failures;
}

int main(int argc, char* argv[])
{
   std::cout << "; FigureGrassmannian -- orthorhombic cell shapes on an eighth of a sphere" << std::endl;
   std::cout << "; For instructions, enter HELP (or ?) and then end" << std::endl;

   try {
      FigureGrassmannianControls controls;
      const BasicProgramInput<FigureGrassmannianControls> dc_setup(argc, argv, "FigureGrassmannian", controls);

      if (controls.shouldShowHelp()) {
         ShowFigureGrassmannianHelp();
         return 0;
      }

      if (controls.getShowControls()) {
         std::cout << controls << std::endl;
      }

      if (controls.shouldRunTests()) {
         RunTests(controls);
         if (dc_setup.getInputList().empty()) return 0;
      }
      else if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input cells provided");
      }

      const std::vector<Vector_3> points = PointsFromInput(dc_setup.getInputList());
      const std::string fileName = LRL_CreateFileName::Create("FG", "svg");
      FileOperations::Write(fileName, MakeFigure(points));
      std::cout << "; FigureGrassmannian graphics file " << fileName << std::endl;
      return 0;
   }
   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
}
