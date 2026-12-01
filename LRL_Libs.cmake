# LRL_Libs.cmake -- shared library definitions for the LatticeRepLib command-line programs
#
# Mirrors the static-library projects that the .vcxproj files reference:
#   LRL_Tools, LatticeRepresentationLib, InputHandler, SellaLib
# Include it from a program's CMakeLists.txt:
#   include(${CMAKE_CURRENT_LIST_DIR}/../LRL_Libs.cmake)
# Each target is only created if the including project has not already defined it.

include_guard(GLOBAL)

get_filename_component(LRL_ROOT "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
set(LRL_TOOLS_DIR "${LRL_ROOT}/LRL_Tools")
set(LRL_INPUT_DIR "${LRL_ROOT}/InputHandler")
set(LRL_LIB_DIR   "${LRL_ROOT}/LatticeRepresentationLib")
set(LRL_SELLA_DIR "${LRL_ROOT}/SellaLib")

# One include set for every library and program.  This is what fixes
# 'G6.h: No such file': InputHandler/LatticeCell.h does #include "G6.h", G6.h lives
# in LatticeRepresentationLib, and Plots.h includes LatticeCell.h.  Do NOT add
# Follower/Follower or LatticeMatching: they contain different G6.h files.
set(LRL_INCLUDE_DIRS "${LRL_LIB_DIR}" "${LRL_INPUT_DIR}" "${LRL_TOOLS_DIR}")

# Definitions from the x64 configurations of the vcxproj files
set(LRL_COMPILE_DEFS _CONSOLE $<$<CONFIG:Debug>:_DEBUG> $<$<CONFIG:Release>:NDEBUG>)

# ---------------------------------------------------------------------------
# LRL_Tools   (LRL_Tools.vcxproj)
# ---------------------------------------------------------------------------
if(NOT TARGET LRL_Tools)
  set(_src
    FileOperations.cpp GetDate.cpp HSV.cpp LRL_CreateFileName.cpp LRL_MaximaTools.cpp
    LRL_RandTools.cpp LRL_StringTools.cpp LRL_Vector3.cpp LRL_inverse.cpp LinearAxis.cpp
    RGB.cpp SVG_Tools.cpp SuperFastHash.cpp TriangleAreaFromSides.cpp spline_under_tension.cpp
  )
  list(TRANSFORM _src PREPEND "${LRL_TOOLS_DIR}/")
  add_library(LRL_Tools STATIC ${_src})
  target_include_directories(LRL_Tools PUBLIC ${LRL_INCLUDE_DIRS})
  target_compile_definitions(LRL_Tools PRIVATE ${LRL_COMPILE_DEFS})
endif()

# ---------------------------------------------------------------------------
# LatticeRepresentationLib   (LatticeRepresentationLib.vcxproj)
#
# Left out of the list below because they do not compile with GCC/Clang, and none of
# the programs here use them (each program's own Makefile omits them too):
#   P3_Reduce.cpp          redefines M_PI/M_PI_2/M_PI_4, which are macros on glibc/macOS
#   IT_TypeList.cpp        uses std::shared_ptr without #include <memory>
#   FollowerPathGenerator.cpp  uses std::unique_ptr without #include <memory>
# Set -DLRL_ALL_SOURCES=ON to try them (needs the three small source fixes).
# ---------------------------------------------------------------------------
option(LRL_ALL_SOURCES "Also compile the three vcxproj sources that need source fixes on GCC/Clang" OFF)

if(NOT TARGET LatticeRepresentationLib)
  set(_src
    B4.cpp C3.cpp C3Plot.cpp C3_FromB4.cpp C3_FromD7.cpp C6.cpp
    CS6Dist.c CS6Dist.cpp CellInputData.cpp ColorTables.cpp
    D13.cpp D7.cpp D7Dist.c D7_Boundary.cpp D7_BoundaryList.cpp
    D7_ClassifySubboundaries.cpp D7_FromB4.cpp D7_FromC3.cpp D7_Subboundary.cpp
    DC.cpp DC7u.cpp DC7uBoundaryMatrices.cpp
    Delone.cpp DeloneFitResults.cpp DeloneType.cpp DeloneTypeList.cpp Delone_Types.cpp
    EnhancedS6.cpp FollowerConstants.cpp
    G6.cpp G6_FromB4.cpp G6_FromC3.cpp G6_FromD13.cpp G6_FromD7.cpp G6_FromDC7u.cpp
    GenerateLatticeTypeExamples.cpp
    LRL_Cell.cpp LRL_Cell_Degrees.cpp LRL_Cell_FromB4.cpp LRL_Cell_FromC3.cpp
    LRL_Cell_FromD13.cpp LRL_Cell_FromD7.cpp LRL_Cell_FromP3.cpp
    LRL_CoordinateConversionMatrices.cpp LRL_LatticeMatcher.cpp
    LRL_ReadLatticeData.cpp LRL_WriteLatticeData.cpp
    LabeledDeloneTypeMatrices.cpp LabeledSellaMatrices.cpp LatticeConverter.cpp
    MatB4.cpp MatD13.cpp MatD7.cpp MatDC7u.cpp MatG6.cpp MatMN.cpp MatN.cpp MatS6.cpp
    MatricesForOneDeloneType.cpp
    Niggli.cpp Niggli_Types.cpp P3.cpp Plots.cpp Polar.cpp PrintTable.cpp
    RI.cpp Radial.cpp ReadTypedData.cpp
    S6.cpp S6BoundaryTransforms.cpp S6Dist.cpp S6L.cpp S6_Matrices.cpp S6_Ordinals.cpp
    Selling.cpp Source.cpp TransformationMatrices.cpp Transformations.cpp
    V7.cpp VCPVector.cpp VecN.cpp Vector_2.cpp WebIO.cpp
  )
  if(LRL_ALL_SOURCES)
    list(APPEND _src P3_Reduce.cpp IT_TypeList.cpp FollowerPathGenerator.cpp)
  endif()
  list(TRANSFORM _src PREPEND "${LRL_LIB_DIR}/")
  add_library(LatticeRepresentationLib STATIC ${_src})
  target_include_directories(LatticeRepresentationLib PUBLIC ${LRL_INCLUDE_DIRS})
  target_compile_definitions(LatticeRepresentationLib PRIVATE ${LRL_COMPILE_DEFS})
  target_link_libraries(LatticeRepresentationLib PUBLIC LRL_Tools)
endif()

# ---------------------------------------------------------------------------
# InputHandler   (InputHandler.vcxproj)
# ---------------------------------------------------------------------------
if(NOT TARGET InputHandler)
  add_library(InputHandler STATIC
    ${LRL_INPUT_DIR}/ControlFeature.cpp
    ${LRL_INPUT_DIR}/InputHandler.cpp
    ${LRL_INPUT_DIR}/LatticeCell.cpp
  )
  target_include_directories(InputHandler PUBLIC ${LRL_INCLUDE_DIRS})
  target_compile_definitions(InputHandler PRIVATE ${LRL_COMPILE_DEFS})
  target_link_libraries(InputHandler PUBLIC LatticeRepresentationLib LRL_Tools)
endif()

# ---------------------------------------------------------------------------
# SellaLib   (SellaLib.vcxproj)
# ---------------------------------------------------------------------------
# SellaLib/RemediatedFit.h says #include "DeloneParentageTest.h" but the file on disk
# is Deloneparentagetest.h.  Windows does not care; Linux/macOS do.  If (and only if)
# the file system is case-sensitive, generate a tiny forwarding header in the build
# tree.  The permanent fix is to correct that one #include line (or rename the file).
set(LRL_SHIM_DIR "${CMAKE_BINARY_DIR}/lrl_include_shims")
if(NOT EXISTS "${LRL_SELLA_DIR}/DeloneParentageTest.h" AND
       EXISTS "${LRL_SELLA_DIR}/Deloneparentagetest.h")
  file(MAKE_DIRECTORY "${LRL_SHIM_DIR}")
  file(WRITE "${LRL_SHIM_DIR}/DeloneParentageTest.h"
       "#pragma once\n#include \"${LRL_SELLA_DIR}/Deloneparentagetest.h\"\n")
  set(LRL_SHIM_INCLUDE "${LRL_SHIM_DIR}")
else()
  set(LRL_SHIM_INCLUDE "")
endif()

if(NOT TARGET SellaLib)
  add_library(SellaLib STATIC
    ${LRL_SELLA_DIR}/BravaisHeirarchy.cpp
    ${LRL_SELLA_DIR}/DeloneFitComputation.cpp
    ${LRL_SELLA_DIR}/GrimmerDeloneTree.cpp
    ${LRL_SELLA_DIR}/GrimmerTree.cpp
    ${LRL_SELLA_DIR}/Sella.cpp
    ${LRL_SELLA_DIR}/SellaLib.cpp
  )
  target_include_directories(SellaLib PUBLIC ${LRL_SELLA_DIR} ${LRL_INCLUDE_DIRS} ${LRL_SHIM_INCLUDE})
  target_compile_definitions(SellaLib PRIVATE ${LRL_COMPILE_DEFS})
  target_link_libraries(SellaLib PUBLIC InputHandler LatticeRepresentationLib LRL_Tools)
endif()

# ---------------------------------------------------------------------------
# lrl_link_libraries(<exe> <lib>...)
# The static libraries reference one another, and GNU ld resolves in order, so
# wrap them in a rescan group (CMake >= 3.24) or repeat them (older CMake).
# ---------------------------------------------------------------------------
function(lrl_link_libraries exe)
  if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.24
     AND NOT APPLE
     AND CMAKE_CXX_LINK_GROUP_USING_RESCAN_SUPPORTED)
    string(REPLACE ";" "," _libs "${ARGN}")
    target_link_libraries(${exe} PRIVATE "$<LINK_GROUP:RESCAN,${_libs}>")
  else()
    target_link_libraries(${exe} PRIVATE ${ARGN} ${ARGN})
  endif()
endfunction()

