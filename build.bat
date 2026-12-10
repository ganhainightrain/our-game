@echo off
setlocal
cd /d "%~dp0"
where cl >nul 2>nul
if not errorlevel 1 goto ready
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto missing
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT goto missing
call "%VSROOT%\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
:ready
if not exist build mkdir build
set "SOURCES="our game\src\b_phys\physics.cpp" "our game\src\b_phys\player.cpp" "our game\src\b_phys\combat.cpp" "our game\src\b_phys\enemy.cpp" "our game\src\b_phys\enemy_shooter.cpp" "our game\src\b_phys\skills.cpp""
if /i "%~1"=="test" goto test
if /i "%~1"=="vs" goto vs
cl /nologo /std:c++20 /EHsc /W4 /utf-8 /O2 /I"our game\include" /Fo"build\\" %SOURCES% "our game\src\d_tools\debug.cpp" "our game\map.cpp" /Fe"build\micro_light.exe" /link user32.lib
exit /b %errorlevel%
:test
cl /nologo /std:c++20 /EHsc /W4 /utf-8 /Od /Zi /I"our game\include" /Itests /Fo"build\\" %SOURCES% tests\test_main.cpp tests\physics_test.cpp tests\player_test.cpp tests\combat_test.cpp /Fe"build\b_tests.exe" /Fd"build\b_tests.pdb"
if errorlevel 1 exit /b 1
build\b_tests.exe
exit /b %errorlevel%
:vs
msbuild "our game\our game.vcxproj" /p:Configuration=Release /p:Platform=x64 /v:minimal /nologo
exit /b %errorlevel%
:missing
echo Install Visual Studio C++ desktop build tools first.
exit /b 2
