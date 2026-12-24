# Generated from CmdToS6L.vcxproj (Dec 2026, with Claude assistance), then reviewed.
# Pattern: CmdBgaol/CMakeLists.txt.  Built from the top-level CMakeLists.txt.
cmake_minimum_required(VERSION 3.16)
project(CmdToS6L LANGUAGES C CXX)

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

add_executable(CmdToS6L
    CmdToS6L.cpp
    ../InputHandler/InputHandler.h
    CmdToS6LControls.h
)

set_target_properties(CmdToS6L PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

target_include_directories(CmdToS6L PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/.
    ${CMAKE_CURRENT_SOURCE_DIR}/../InputHandler
    ${CMAKE_CURRENT_SOURCE_DIR}/../LRL_Tools
    ${CMAKE_CURRENT_SOURCE_DIR}/../LatticeRepresentationLib
)

if(WIN32)
  target_compile_definitions(CmdToS6L PRIVATE
      _CONSOLE
  )
endif()

if(NOT MSVC)
  target_compile_options(CmdToS6L PRIVATE -Wall)
endif()

target_link_libraries(CmdToS6L PUBLIC InputHandler LatticeRepresentationLib LRLTools)
