@echo off
REM One-click build using g++ (MinGW-w64). See README.md.
g++ -std=c++17 chronicle.cpp -o chronicle.exe && g++ -std=c++17 tests.cpp -o tests.exe

if %errorlevel%==0 (
    echo.
    echo Build succeeded --^> chronicle.exe and tests.exe
    echo Run the app:    chronicle
    echo Run the tests:  tests
) else (
    echo.
    echo Build FAILED. Is g++ installed and on your PATH?
)
