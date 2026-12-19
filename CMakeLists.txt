# CMakeLists.txt -- the portable build recipe.
# Works with Visual Studio ("Open Folder / Open CMake"), VS Code, and command line.
cmake_minimum_required(VERSION 3.16)
project(Chronicle CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(chronicle chronicle.cpp)
add_executable(tests tests.cpp)
