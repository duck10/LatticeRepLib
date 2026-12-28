#ifndef DIRICHLETSETTINGS_H
#define DIRICHLETSETTINGS_H

// DirichletSettings.h -- the drawing and computing settings of one Dirichlet
// run. DirichletControls fills one from the controls; each DirichletCell
// keeps its own copy, so the drawing code reads it rather than global
// variables (until Dec 2026 these were the globals in
// DirichletProgramConstants, which no control could change).

#include <string>
#include <vector>

struct DirichletSettings {
   // how the cell is reduced before the faces are found: SELLING or NIGGLI.
   // With a Selling-reduced cell, every face comes from a lattice point whose
   // indices are -1, 0 or 1 (latticeLimit 1), so the search is complete.
   std::string reduction = "SELLING";

   // lattice points searched for faces: indices -latticeLimit..latticeLimit
   int latticeLimit = 1;

   int numberOfImages = 12;    // images in the rotation series
   double rotateX = 25.0;      // tilt about x before the series, degrees
   double rotateStereo = 15.0; // rotation about y between images, degrees
   double scale = 1.0;         // multiplies the image size
   int imageHeightPx = 90;     // image size in pixels before scaling
   std::string faceColor = "CYAN";

   int yposition = 90;         // y of the image row on the page
   int canvasX = 2000;         // SVG page size
   int canvasY = 2000;

   bool printVertices = false; // VERTICES: list the vertices (console and SVG)

   std::vector<std::string> notes; // NOTE lines, put in the comment at the end of the SVG
};

#endif // DIRICHLETSETTINGS_H
