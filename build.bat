@echo off
REM ---------------------------------------------------------------------------
REM  build.bat  -  One-click build using g++ (MinGW-w64).
REM  Requires g++ on your PATH. See README.md, "Option A".
REM ---------------------------------------------------------------------------
g++ -std=c++17 ^
    src\common\Hash.cpp ^
    src\model\ObjectStore.cpp ^
    src\model\Repository.cpp ^
    src\view\ConsoleView.cpp ^
    src\controller\AppController.cpp ^
    src\main.cpp ^
    -o chronicle.exe

if %errorlevel%==0 (
    echo.
    echo Build succeeded ^-^-^> chronicle.exe
    echo Run it by typing:  chronicle
) else (
    echo.
    echo Build FAILED. Is g++ installed and on your PATH?
)
