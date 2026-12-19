@echo off
REM One-click build using g++ (MinGW-w64). See README.md.
g++ -std=c++17 chronicle.cpp -o chronicle.exe

if %errorlevel%==0 (
    echo.
    echo Build succeeded --^> chronicle.exe
    echo Run it by typing:  chronicle
) else (
    echo.
    echo Build FAILED. Is g++ installed and on your PATH?
)
