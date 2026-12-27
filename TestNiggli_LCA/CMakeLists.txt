# Generated from TestNiggli_LCA.vcxproj (Dec 2026, with Claude assistance), then reviewed.
# Pattern: CmdBgaol/CMakeLists.txt.  Built from the top-level CMakeLists.txt.
cmake_minimum_required(VERSION 3.16)
project(TestNiggli_LCA LANGUAGES C CXX)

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

add_executable(TestNiggli_LCA
    ReductionAnalyzer.cpp
    TestKrivyGruber_LCA.cpp
    Claude_Roof_Eisenstein.h
    EisenstenConditions.h
    Cycledetection.h
    IsNiggli_KG.h
    KrivyGruber_LCA_forinfiniteloops.h
    KrivyGruber_LCA_oldforcycling.h
    KrivyGruber_lca_showcycles.h
    ReductionAnalyzer.h
    result.h
    TestNiggliControls.h
    TraceReduction.h
)

set_target_properties(TestNiggli_LCA PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

target_include_directories(TestNiggli_LCA PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/.
    ${CMAKE_CURRENT_SOURCE_DIR}/../InputHandler
    ${CMAKE_CURRENT_SOURCE_DIR}/../LRL_Tools
    ${CMAKE_CURRENT_SOURCE_DIR}/../LatticeRepresentationLib
)

if(WIN32)
  target_compile_definitions(TestNiggli_LCA PRIVATE
      _CONSOLE
  )
endif()

if(NOT MSVC)
  # -Wno-unknown-pragmas: the OpenMP pragmas in CS6Dist.h, D7Dist.h and NCDist.h
  # are ignored here, as in the Visual Studio build (no OpenMP for programs)
  target_compile_options(TestNiggli_LCA PRIVATE -Wall -Wno-unknown-pragmas)
endif()

target_link_libraries(TestNiggli_LCA PUBLIC InputHandler LatticeRepresentationLib LRLTools)
