@echo off
rem =====================================================================
rem  tests\run_tests.bat -- compile and run D's self tests
rem
rem  HOW:  double-click this file, or in cmd run:  tests\run_tests.bat
rem  WHY:  the test program needs a separate main(), so it cannot be
rem        part of "our game.vcxproj" (a project has only one main).
rem        This script compiles the modules it needs, then runs them.
rem  NOTE: keep this file ASCII-only -- a Chinese path here would break
rem        the cl command line in a 936 codepage console.
rem =====================================================================
setlocal

rem always run from the project root (this file lives in tests\)
cd /d "%~dp0.."
set ROOT=%CD%
echo [tests] working dir: %ROOT%

if not exist "tests\bin" mkdir "tests\bin"

set VCVARS=D:\C++\VC\Auxiliary\Build\vcvars64.bat
if not exist "%VCVARS%" goto no_vcvars
call "%VCVARS%" >nul
if errorlevel 1 goto no_vcvars

echo.
echo [tests] compiling level.cpp + replay.cpp + editor.cpp + test_main.cpp ...
cl /nologo /std:c++20 /EHsc /W3 /I"include" ^
   src\level.cpp src\replay.cpp src\editor.cpp tests\test_main.cpp ^
   /Fe:tests\bin\tests.exe /Fo:tests\bin\
if errorlevel 1 goto build_fail

echo.
echo [tests] running ...
echo.
tests\bin\tests.exe
set RESULT=%ERRORLEVEL%

echo.
if "%RESULT%"=="0" (
    echo [tests] ALL PASSED
) else (
    echo [tests] SOME TESTS FAILED -- see the lines marked "<<<<<<" above
)
pause
exit /b %RESULT%

:no_vcvars
echo.
echo [ERROR] cannot find "%VCVARS%"
echo         please edit VCVARS in this file to your own Visual Studio path
pause
exit /b 1

:build_fail
echo.
echo [ERROR] compile failed -- read the red messages above
pause
exit /b 1
