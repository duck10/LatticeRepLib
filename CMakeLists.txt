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
