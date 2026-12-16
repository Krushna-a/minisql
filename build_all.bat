@echo off
echo ========================================
echo Building Full-Featured MiniSQL C++
echo ========================================
echo.

REM Check GCC version
g++ --version | findstr /C:"16.2.0" >nul
if %ERRORLEVEL% NEQ 0 (
    echo WARNING: Expected GCC 16.2.0
    g++ --version | findstr /R "^g++"
)

echo.
echo Compiling all source files...
echo.

g++ -std=c++17 -O2 -Wall -Wno-unused-variable -Wno-unused-but-set-variable ^
    -o minisql.exe ^
    common.cpp ^
    lexer.cpp ^
    parser.cpp ^
    btree.cpp ^
    catalog.cpp ^
    executor.cpp ^
    engine.cpp ^
    main.cpp

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ========================================
    echo SUCCESS! Full MiniSQL compiled!
    echo ========================================
    echo.
    echo Executable: minisql.exe
    echo Run with: minisql.exe
    echo.
) else (
    echo.
    echo ========================================
    echo ERROR: Compilation failed!
    echo ========================================
    echo.
)

pause
