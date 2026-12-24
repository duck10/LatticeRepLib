# Generated from MakeDeloneGrid.vcxproj (Dec 2026, with Claude assistance), then reviewed.
# Pattern: CmdBgaol/CMakeLists.txt.  Built from the top-level CMakeLists.txt.
cmake_minimum_required(VERSION 3.16)
project(MakeDeloneGrid LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Project reference: LRLTools
if(NOT TARGET LRLTools)
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../LRL_Tools" "${CMAKE_CURRENT_BINARY_DIR}/ref_LRLTools")
endif()

add_executable(MakeDeloneGrid
    DeloneGridClasses.cpp
    MakeDeloneGrid.cpp
    MakeTriangles.cpp
    DeloneGridClasses.h
    MakeDeloneGrid.h
    MakeTriangles.h
)

set_target_properties(MakeDeloneGrid PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

target_include_directories(MakeDeloneGrid PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/.
    ${CMAKE_CURRENT_SOURCE_DIR}/../LRL_Tools
    ${CMAKE_CURRENT_SOURCE_DIR}/../LatticeRepresentationLib
)

if(WIN32)
  target_compile_definitions(MakeDeloneGrid PRIVATE
      _CONSOLE
  )
endif()

if(NOT MSVC)
  # -Wno-unknown-pragmas: the OpenMP pragmas in CS6Dist.h, D7Dist.h and NCDist.h
  # are ignored here, as in the Visual Studio build (no OpenMP for programs)
  target_compile_options(MakeDeloneGrid PRIVATE -Wall -Wno-unknown-pragmas)
endif()

target_link_libraries(MakeDeloneGrid PUBLIC LRLTools)
