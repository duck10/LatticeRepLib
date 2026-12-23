# Same build as the top-level CMakeLists.txt, for those who start here:
#   cmake -S LatticeRepLib -B build
cmake_minimum_required(VERSION 3.24)
project(LatticeRepLibWrapper LANGUAGES NONE)
enable_testing()
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/.." "${CMAKE_CURRENT_BINARY_DIR}/lrl")
