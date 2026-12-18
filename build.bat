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
set "SOURCES="our game\src\physics.cpp" "our game\src\b_phys\player.cpp" "our game\src\b_phys\combat.cpp" "our game\src\b_phys\enemy.cpp" "our game\src\b_phys\enemy_shooter.cpp" "our game\src\b_phys\skills.cpp" "our game\src\campaign.cpp" "our game\src\b_phys\warden.cpp""
if /i "%~1"=="test" goto test
if /i "%~1"=="vs" goto vs
if /i "%~1"=="tools-test" goto tools_test
cl /nologo /std:c++20 /EHsc /W4 /utf-8 /O2 /I"our game\include" /Fo"build\\" %SOURCES% "our game\src\d_tools\game_debug.cpp" "our game\src\main.cpp" "our game\src\micro_light.cpp" "our game\src\map.cpp" "our game\src\level.cpp" "our game\src\editor.cpp" "our game\src\classic_editor.cpp" "our game\src\debug.cpp" "our game\src\debug_settings.cpp" "our game\src\replay.cpp" /Fe"build\micro_light.exe" /link user32.lib
exit /b %errorlevel%
:test
cl /nologo /std:c++20 /EHsc /W4 /utf-8 /Od /Zi /I"our game\include" /Itests /Fo"build\\" %SOURCES% tests\test_main.cpp tests\physics_test.cpp tests\player_test.cpp tests\combat_test.cpp tests\campaign_test.cpp /Fe"build\b_tests.exe" /Fd"build\b_tests.pdb"
if errorlevel 1 exit /b 1
build\b_tests.exe
exit /b %errorlevel%
:tools_test
if not exist "our game\tests\bin" mkdir "our game\tests\bin"
pushd "our game"
cl /nologo /std:c++20 /EHsc /W3 /utf-8 /Iinclude src\level.cpp src\replay.cpp src\editor.cpp src\classic_editor.cpp src\map.cpp src\physics.cpp src\b_phys\player.cpp src\d_tools\game_debug.cpp tests\test_main.cpp /Fe:tests\bin\tests.exe /Fo:tests\bin\
if errorlevel 1 (
    popd
    exit /b 1
)
tests\bin\tests.exe
set "TEST_RESULT=%errorlevel%"
popd
exit /b %TEST_RESULT%
:vs

msbuild "our game\our game.vcxproj" /p:Configuration=Release /p:Platform=x64 /v:minimal /nologo
exit /b %errorlevel%
:missing
echo Install Visual Studio C++ desktop build tools first.
exit /b 2
