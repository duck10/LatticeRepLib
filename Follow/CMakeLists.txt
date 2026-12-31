# Generated from Follow.vcxproj (Dec 2026, with Claude assistance), then reviewed.
# Pattern: CmdBgaol/CMakeLists.txt.  Built from the top-level CMakeLists.txt.
cmake_minimum_required(VERSION 3.16)
project(Follow LANGUAGES C CXX)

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

add_executable(Follow
    DistanceFactory.cpp
    DistanceTypes.cpp
    DistanceTypesUtils.cpp
    Follow.cpp
    FollowControls.cpp
    FollowerMode.cpp
    GlitchTypes.cpp
    MAIN_Follow.cpp
    NiceAxisScaling.cpp
    Path.cpp
    SvgPlotWriter.cpp
    Distance.h
    DistanceFactory.h
    DistanceTypes.h
    DistanceTypesUtils.h
    Follow.h
    FollowControls.h
    FollowTests.h
    HelpFollow.h
    FollowerMode.h
    FollowerPointsUtils.h
    FollowInstance.h
    GlitchDetector.h
    GlitchTypes.h
    GlitchUtils.h
    NiceAxisScaling.h
    OutlierFinder.h
    Path.h
    PathPoint.h
    PerturbationUtils.h
    SvgPlotWriter.h
)

set_target_properties(Follow PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

target_include_directories(Follow PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/.
    ${CMAKE_CURRENT_SOURCE_DIR}/../InputHandler
    ${CMAKE_CURRENT_SOURCE_DIR}/../LRL_Tools
    ${CMAKE_CURRENT_SOURCE_DIR}/../LatticeRepresentationLib
)

if(WIN32)
  target_compile_definitions(Follow PRIVATE
      _CONSOLE
  )
endif()

if(NOT MSVC)
  # -Wno-unknown-pragmas: the OpenMP pragmas in CS6Dist.h, D7Dist.h and NCDist.h
  # are ignored here, as in the Visual Studio build (no OpenMP for programs)
  target_compile_options(Follow PRIVATE -Wall -Wno-unknown-pragmas)
endif()

target_link_libraries(Follow PUBLIC InputHandler LatticeRepresentationLib LRLTools)
