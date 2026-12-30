# Generated from PlotPolar.vcxproj (Dec 2026, with Claude assistance), then reviewed.
# Pattern: CmdBgaol/CMakeLists.txt.  Built from the top-level CMakeLists.txt.
cmake_minimum_required(VERSION 3.16)
project(PlotPolar LANGUAGES C CXX)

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

add_executable(PlotPolar
    IndividualPlot.cpp
    InsetData.cpp
    MAIN_PlotPolar.cpp
    PlotPolar.cpp
    Stereo3DPlot.cpp
    Stereo3DData.cpp
    HelpPlotPolar.h
    IndividualPlot.h
    InsetData.h
    PlotPolar.h
    PlotPolarControls.h
    PlotPolarPoints.h
    PlotPolarTests.h
    PlottedPolar.h
    Stereo3DData.h
    Stereo3DPlot.h
    ZoomInset.h
)

set_target_properties(PlotPolar PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

target_include_directories(PlotPolar PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/.
    ${CMAKE_CURRENT_SOURCE_DIR}/../InputHandler
    ${CMAKE_CURRENT_SOURCE_DIR}/../LRL_Tools
    ${CMAKE_CURRENT_SOURCE_DIR}/../LatticeRepresentationLib
)

if(WIN32)
  target_compile_definitions(PlotPolar PRIVATE
      _CONSOLE
  )
endif()

if(NOT MSVC)
  # -Wno-unknown-pragmas: the OpenMP pragmas in CS6Dist.h, D7Dist.h and NCDist.h
  # are ignored here, as in the Visual Studio build (no OpenMP for programs)
  target_compile_options(PlotPolar PRIVATE -Wall -Wno-unknown-pragmas)
endif()

target_link_libraries(PlotPolar PUBLIC InputHandler LatticeRepresentationLib LRLTools)
