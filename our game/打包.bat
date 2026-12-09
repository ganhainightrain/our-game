@echo off
rem =====================================================================
rem  打包.bat -- 把要交的东西压成一个 zip（放在工程根目录，双击运行）
rem
rem  【负责人】D
rem  【为什么】交作业时老师要的是"能编译的源码 + 说明书"，
rem            不能把 x64（几百 MB 中间文件）、.vs（IDE 缓存）一起交上去。
rem            这个脚本只挑源码和工程文件打包。
rem =====================================================================
cd /d "%~dp0"

set STAMP=%date:~0,4%%date:~5,2%%date:~8,2%_%time:~0,2%%time:~3,2%
set STAMP=%STAMP: =0%
set OUT=..\终端骑士_提交包_%STAMP%.zip

echo [打包] 输出文件 -> %OUT%
if exist "%OUT%" del "%OUT%"

powershell -NoProfile -ExecutionPolicy Bypass -Command "Compress-Archive -Path 'include','src','tests','data','our game.slnx','our game.vcxproj','our game.vcxproj.filters','.gitignore' -DestinationPath '%OUT%' -Force"

if errorlevel 1 (
    echo [打包] 失败，请检查上面的错误
    pause
    exit /b 1
)

echo [打包] 完成：
dir "%OUT%"
echo.
echo [打包] 提醒：交之前先双击 tests\run_tests.bat 确认全部通过
pause
