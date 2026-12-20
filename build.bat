@echo off
REM One-click build using g++ (MinGW-w64). See README.md.
g++ -std=c++17 main.cpp -o chronicle.exe && g++ -std=c++17 tests.cpp -o tests.exe && g++ -std=c++17 gui.cpp -o chronicle-gui.exe -mwindows -static -lcomctl32

if %errorlevel%==0 (
    echo.
    echo Build succeeded --^> chronicle.exe, chronicle-gui.exe and tests.exe
    echo Run the app:    chronicle
    echo Run the window: chronicle-gui
    echo Run the tests:  tests
) else (
    echo.
    echo Build FAILED. Is g++ installed and on your PATH?
)
