@echo off
rem Builds the Torus firmware. Run "build help" for the commands.

setlocal
cd /d "%~dp0"

set COMMAND=%1
set TYPE=%2
if "%COMMAND%"=="" set COMMAND=build
if "%TYPE%"=="" set TYPE=debug

rem The Makefile needs a POSIX shell and its tools. Git for Windows ships them
for /f "delims=" %%i in ('git --exec-path') do set "PATH=%%i\..\..\..\usr\bin;%PATH%"

make -j%NUMBER_OF_PROCESSORS% BUILD=%TYPE% %COMMAND%
