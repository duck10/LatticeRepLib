# Top-level CMake build for LatticeRepLib: the shared libraries, CmdBgaol
# (C++), FBGAOL (Fortran) and CmdFbgaol (C++ front end for FBGAOL).
#
#   cmake -S . -B build -G Ninja
#   cmake --build build
#   ctest --test-dir build          # FBGAOL tests
#
# Without a Fortran compiler the two Fortran-dependent parts are skipped.
#
# PointDistanceFollower, B4_rotations, GenerateBoundaryPairs, SVD,
# spline_under_tension, SVG_TriangleFollow and TestRandom were listed here
# before, but their CMakeLists.txt files do not configure.  Add them back as
# each one is repaired.
cmake_minimum_required(VERSION 3.24)
project(LatticeRepLib LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(CTest)

add_subdirectory(LRL_Tools)
add_subdirectory(LatticeRepresentationLib)
add_subdirectory(InputHandler)
add_subdirectory(CmdBgaol)

# The LatticeRepLib programs (test and experimental projects are not built here)
add_subdirectory(SellaLib)
add_subdirectory(B4_rotations)
add_subdirectory(BUnique)
add_subdirectory(CellClassify)
add_subdirectory(CheckInput)
add_subdirectory(CmdCmplx)
add_subdirectory(CmdDelone)
add_subdirectory(CmdDists)
add_subdirectory(CmdGen)
add_subdirectory(CmdInverse)
add_subdirectory(CmdLMP3)
add_subdirectory(CmdLMS6)
add_subdirectory(CmdNiggli)
add_subdirectory(CmdP3Asym)
add_subdirectory(CmdPath)
add_subdirectory(CmdPerturb)
add_subdirectory(CmdPrim)
add_subdirectory(CmdS6Refl)
add_subdirectory(CmdSauc)
add_subdirectory(CmdScale)
add_subdirectory(CmdSella)
add_subdirectory(CmdSort)
add_subdirectory(CmdSpectral)
add_subdirectory(CmdSuper)
add_subdirectory(CmdToB4)
add_subdirectory(CmdToC3)
add_subdirectory(CmdToCell)
add_subdirectory(CmdToD13)
add_subdirectory(CmdToDC)
add_subdirectory(CmdToG6)
add_subdirectory(CmdToP3)
add_subdirectory(CmdToRI)
add_subdirectory(CmdToS6)
add_subdirectory(CmdToS6L)
add_subdirectory(CmdToU)
add_subdirectory(CmdToV7)
add_subdirectory(CmdVolume)
add_subdirectory(ControlRegistry)
add_subdirectory(CreateSelling3D)
add_subdirectory(Dirichlet)
add_subdirectory(Eisenstein)
add_subdirectory(FigureGrassmannian)
add_subdirectory(Follow)
add_subdirectory(Gen_DC7)
add_subdirectory(GenerateBoundaryPairs)
add_subdirectory(GenerateCenteredCells)
add_subdirectory(HR_info)
add_subdirectory(MakeDeloneGrid)
add_subdirectory(MakeNiggliGrid)
add_subdirectory(MultiMetricDists)
add_subdirectory(Niggli)
add_subdirectory(NiggliProjectors)
add_subdirectory(PlotC3)
add_subdirectory(PlotPolar)
add_subdirectory(Radial)
add_subdirectory(RandPL)
add_subdirectory(spline_under_tension)
add_subdirectory(SVD)

# A failed earlier search is cached as NOTFOUND; retry if FC is now set
if(DEFINED ENV{FC} AND NOT CMAKE_Fortran_COMPILER)
  unset(CMAKE_Fortran_COMPILER CACHE)
endif()
include(CheckLanguage)
check_language(Fortran)
if(CMAKE_Fortran_COMPILER)
  add_subdirectory(FBGAOL)
  add_subdirectory(CmdFbgaol)
else()
  message(WARNING "No Fortran compiler found: FBGAOL and CmdFbgaol are skipped")
endif()
