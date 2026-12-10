@echo off
setlocal

set "ROOT=%~dp0.."
set "TEST_BUILD=%ROOT%\build\tests"

if not exist "%TEST_BUILD%" mkdir "%TEST_BUILD%"
if errorlevel 1 exit /b 1

rem Match the configuration of the MSYS2 UCRT64 Google Test package.
g++ -std=c++17 -Wall -Wextra -DGTEST_HAS_PTHREAD=0 ^
    -I"%ROOT%\include" ^
    "%ROOT%\tests\REQ-11-20.cpp" ^
    "%ROOT%\src\game\game_engine.cpp" ^
    "%ROOT%\src\framework\loaded_plugin.cpp" ^
    "%ROOT%\src\renderer\sfml_renderer.cpp" ^
    -o "%TEST_BUILD%\req_11_20_tests.exe" ^
    -lgtest_main -lgtest ^
    -lboost_filesystem-mt ^
    -lsfml-graphics -lsfml-window -lsfml-system

if errorlevel 1 exit /b 1

"%TEST_BUILD%\req_11_20_tests.exe" --gtest_output="xml:%TEST_BUILD%\req_11_20_results.xml" %*
exit /b %errorlevel%
