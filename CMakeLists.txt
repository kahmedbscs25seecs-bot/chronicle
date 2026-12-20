# CMakeLists.txt -- the portable build recipe.
# Works with Visual Studio ("Open Folder / Open CMake"), VS Code, and command line.
cmake_minimum_required(VERSION 3.16)
project(Chronicle CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(chronicle main.cpp)
add_executable(tests tests.cpp)

# the window version only builds on Windows
if(WIN32)
    add_executable(chronicle-gui WIN32 gui.cpp)
    target_link_libraries(chronicle-gui comctl32)
endif()
