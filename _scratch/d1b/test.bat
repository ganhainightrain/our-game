@echo off
rem ---------------------------------------------------------------
rem test.bat  -  D1 的单测/演示入口，和游戏的 build.bat 完全分开
rem 用法: test.bat debug                            跑 debug.cpp 的单元测试
rem       test.bat demo --frames 30 -fps -boxes     跑占位宿主
rem 退出码: 0 通过 / 1 测试失败 / 2 没有这个测试
rem
rem 注意: 这个文件必须存成 CRLF 换行。LF only 的 .bat 会让 cmd 解析错乱
rem       （变量为空、goto 跳错地方），而且报的错完全看不出原因。
rem ---------------------------------------------------------------
setlocal EnableDelayedExpansion
set ROOT=%~dp0
set NAME=%1
if "%NAME%"=="" set NAME=debug

rem 只要 cl 不在 PATH 上就拉一次 vcvars。别写 if not defined VCINSTALLDIR，
rem 那个变量常常已经被全局设成有值，但 cl 并不在 PATH 上
where cl >nul 2>nul
if errorlevel 1 call "D:\C++\VC\Auxiliary\Build\vcvars64.bat" >nul

set SRC=%ROOT%gane\tests\%NAME%_test.cpp
if /i "%NAME%"=="demo" set SRC=%ROOT%gane\tests\debug_demo.cpp
if not exist "%SRC%" ( echo [test] no such test "%NAME%" & exit /b 2 )

if not exist "%ROOT%build\tests" mkdir "%ROOT%build\tests"

rem /Fo: 末尾的双反斜杠不是手滑：cl 会把 \" 当成转义引号，
rem 少了它 obj 会散落在当前目录
cl /nologo /std:c++20 /EHsc /W3 /utf-8 /I "%ROOT%gane" /Fo:"%ROOT%build\tests\\" ^
   "%ROOT%gane\debug.cpp" "%SRC%" /Fe:"%ROOT%build\tests\%NAME%.exe"
if errorlevel 1 goto :fail

rem 把 %1 之后的所有参数原样攒起来再交给 exe（%* 会把测试名也带上，不能用）
set RUNARGS=
:collect
shift
if "%~1"=="" goto :run
set RUNARGS=!RUNARGS! "%~1"
goto :collect

:run
"%ROOT%build\tests\%NAME%.exe" !RUNARGS!
if errorlevel 1 goto :fail

echo [test] %NAME%: passed
exit /b 0

:fail
echo [test] %NAME%: FAILED
exit /b 1
