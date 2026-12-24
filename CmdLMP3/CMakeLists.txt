# Generated from CmdLMP3.vcxproj (Dec 2026, with Claude assistance), then reviewed.
# Pattern: CmdBgaol/CMakeLists.txt.  Built from the top-level CMakeLists.txt.
cmake_minimum_required(VERSION 3.16)
project(CmdLMP3 LANGUAGES C CXX)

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

add_executable(CmdLMP3
    CmdLMP3.cpp
    Displaydispatch.cpp
    DisplayLayer2.cpp
    DisplayLMP3.cpp
    DisplayUtilities.cpp
    MatchPresentation.cpp
    SearchMatrixbuilder.cpp
    TransformerUtilities.cpp
    CompareMatchResults.h
    DisplayDispatch.h
    DisplayLayer2.h
    DisplayLMP3.h
    DisplayUtilities.h
    FlexibleTestMode.h
    HelpLMP3.h
    LatticeMatchResult.h
    Layer2Result.h
    MatchPair.h
    MatchPresentation.h
    MatrixCellOperator.h
    MatrixScore.h
    Matrix_3x3.h
    MobileComparisonResult.h
    MultiTransformFinderControls.h
    P3RelativeThresholds.h
    ProductionCommon.h
    ProductionLatticeMatcherSystem.h
    Programheader.h
    QualityAssessment.h
    SearchMatrixBuilder.h
    TransformerUtilities.h
    UnifiedReservoir.h
)

set_target_properties(CmdLMP3 PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

target_include_directories(CmdLMP3 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/.
    ${CMAKE_CURRENT_SOURCE_DIR}/../InputHandler
    ${CMAKE_CURRENT_SOURCE_DIR}/../LRL_Tools
    ${CMAKE_CURRENT_SOURCE_DIR}/../LatticeRepresentationLib
)

if(WIN32)
  target_compile_definitions(CmdLMP3 PRIVATE
      _CONSOLE
  )
endif()

if(NOT MSVC)
  # -Wno-unknown-pragmas: the OpenMP pragmas in CS6Dist.h, D7Dist.h and NCDist.h
  # are ignored here, as in the Visual Studio build (no OpenMP for programs)
  target_compile_options(CmdLMP3 PRIVATE -Wall -Wno-unknown-pragmas)
endif()

target_link_libraries(CmdLMP3 PUBLIC InputHandler LatticeRepresentationLib LRLTools)
