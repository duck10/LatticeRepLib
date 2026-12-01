# CMakeLists.txt for CmdBgaol -- from CmdBgaol.vcxproj
#   cmake -S CmdBgaol -B build/CmdBgaol -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/CmdBgaol -j
cmake_minimum_required(VERSION 3.16)
project(CmdBgaol LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# run_command.cpp uses std::thread.  With the old glibc (2.17) sysroot of the
# CentOS / conda toolchain, pthread_create/pthread_join live in libpthread, not
# libc, so -pthread must be passed explicitly at compile AND link time.
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

# InputHandler, LatticeRepresentationLib, LRL_Tools (the vcxproj ProjectReferences)
include(${CMAKE_CURRENT_LIST_DIR}/../LRL_Libs.cmake)

# The vcxproj also compiles InputHandler.cpp directly into the executable.
add_executable(CmdBgaol
  CmdBGAOL.cpp
  run_command.cpp
  ${LRL_INPUT_DIR}/InputHandler.cpp
  CmdBgaolControls.h
  run_command.h
  ${LRL_INPUT_DIR}/InputHandler.h
)
target_include_directories(CmdBgaol PRIVATE ${LRL_INCLUDE_DIRS})
target_compile_definitions(CmdBgaol PRIVATE ${LRL_COMPILE_DEFS})
lrl_link_libraries(CmdBgaol InputHandler LatticeRepresentationLib LRL_Tools)
# Threads::Threads goes last so it follows every library that may need it.
target_link_libraries(CmdBgaol PRIVATE Threads::Threads)

if(MSVC)
  target_compile_options(CmdBgaol PRIVATE /W3)
else()
  target_compile_options(CmdBgaol PRIVATE -Wall)
endif()

