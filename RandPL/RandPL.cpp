// RandPL.cpp -- random cells from random polar coordinates (see HelpRandPL.h)

#include <cstddef>
#include <iostream>

#include "HelpRandPL.h"
#include "InputHandler.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "Polar.h"
#include "RandPLControls.h"
#include "RandPLTests.h"
#include "Vector_2.h"

int main(int argc, char* argv[])
{
   // Dec 2026: RandPL reads no input cells, so its controls come from the
   // command line only (COUNT is positional: "RandPL 20" is COUNT 20)
   RandPLControls controls;
   InputHandler::ReadCommandLineControls(controls, argc, argv);

   if (controls.shouldShowHelp()) {
      ShowRandPLHelp();
      return 0;
   }

   if (controls.getShowControls()) {
      std::cout << controls << std::endl;
   }

   if (controls.shouldRunTests()) {
      RandPLTests::RunRandPLTests(controls);
      return 0;
   }

   Polar test;
   for (size_t i = 0; i < static_cast<size_t>(controls.getCount()); ++i) {
      test = test.rand();
      const Polar_2 v1 = Polar::ConvertUnitSphereProjectionToLengthAndAngle(test[0]);
      const Polar_2 v2 = Polar::ConvertUnitSphereProjectionToLengthAndAngle(test[1]);
      const Polar_2 v3 = Polar::ConvertUnitSphereProjectionToLengthAndAngle(test[2]);
      if (LRL_Cell::CheckValid(v1[0], v2[0], v3[0], v1[1], v2[1], v3[1]))
         std::cout << "P " << Polar::ConvertPolarToCell(test) << std::endl;
   }
   return 0;
}
