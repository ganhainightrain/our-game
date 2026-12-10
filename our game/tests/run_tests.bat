@echo off
call "%~dp0..\..\build.bat" tools-test
exit /b %errorlevel%
