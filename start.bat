@echo off
setlocal
pushd "%~dp0" || exit /b 1

set "game=build\micro_light.exe"
if not exist "%game%" set "game=micro_light.exe"
if not exist "%game%" (
    echo Game executable is missing. Extract the complete download or run build.bat.
    pause
    popd
    exit /b 1
)

"%game%" %*
set "game_exit=%errorlevel%"
if not "%game_exit%"=="0" (
    echo Game exited with code %game_exit%.
    pause
)
popd
exit /b %game_exit%
