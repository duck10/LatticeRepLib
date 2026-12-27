# Generated from SellaLib.vcxproj (Dec 2026, with Claude assistance), then reviewed.
# Pattern: InputHandler/CMakeLists.txt.  Used by CmdSella and CellClassify.
cmake_minimum_required(VERSION 3.16)
project(SellaLib LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Project reference: InputHandler
if(NOT TARGET InputHandler)
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../InputHandler" "${CMAKE_CURRENT_BINARY_DIR}/ref_InputHandler")
endif()

# Project reference: LatticeRepresentationLib
if(NOT TARGET LatticeRepresentationLib)
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../LatticeRepresentationLib" "${CMAKE_CURRENT_BINARY_DIR}/ref_LatticeRepresentationLib")
endif()

# Project reference: LRLTools
if(NOT TARGET LRLTools)
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../LRL_Tools" "${CMAKE_CURRENT_BINARY_DIR}/ref_LRLTools")
endif()

add_library(SellaLib STATIC
    BravaisHeirarchy.cpp
    DeloneFitComputation.cpp
    GrimmerDeloneTree.cpp
    GrimmerTree.cpp
    Sella.cpp
    SellaLib.cpp
    BravaisHeirarchy.h
    CmdSellaControls.h
    ConventionalCell.h
    DeloneFitComputation.h
    DeloneFitFiltering.h
    DeloneParentageTest.h
    DiagnoseBoundaryCandidates.h
    DiagnoseO1BCoverage.h
    DiagnoseO2Gap.h
    FaceCrossedArrangements.h
    framework.h
    GrimmerDeloneTree.h
    GrimmerTree.h
    NestingCheckResults.h
    RemediatedFit.h
    TestRemediationOnBoundaryCandidates.h
    SearchBoundaryNeighborsByTransform.h
    Sella.h
)

set_target_properties(SellaLib PROPERTIES POSITION_INDEPENDENT_CODE ON)

set_target_properties(SellaLib PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

target_include_directories(SellaLib PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/.
    ${CMAKE_CURRENT_SOURCE_DIR}/../InputHandler
    ${CMAKE_CURRENT_SOURCE_DIR}/../LRL_Tools
    ${CMAKE_CURRENT_SOURCE_DIR}/../LatticeRepresentationLib
)

if(WIN32)
  target_compile_definitions(SellaLib PRIVATE
      _LIB
  )
endif()

if(NOT MSVC)
  # -Wno-unknown-pragmas: the OpenMP pragmas in CS6Dist.h, D7Dist.h and NCDist.h
  # are ignored here, as in the Visual Studio build (no OpenMP for programs)
  target_compile_options(SellaLib PRIVATE -Wall -Wno-unknown-pragmas)
endif()

target_link_libraries(SellaLib PUBLIC InputHandler LatticeRepresentationLib LRLTools)
