# CMakeLists.txt -- the portable build recipe.
# Works with Visual Studio ("Open Folder / Open CMake"), VS Code, and command line.
cmake_minimum_required(VERSION 3.16)
project(Chronicle CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Gather every .cpp under src/. (Explicit lists are also fine; glob is simplest
# while the project is still growing wave by wave.)
file(GLOB_RECURSE CHRONICLE_SOURCES CONFIGURE_DEPENDS "src/*.cpp")

add_executable(chronicle ${CHRONICLE_SOURCES})
