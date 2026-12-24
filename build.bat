@echo off
rem Builds the Torus firmware. Run "build help" for the commands. All arguments are passed on to make.

setlocal
cd /d "%~dp0"

rem The Makefile needs a POSIX shell and its tools. Git for Windows ships them
for /f "delims=" %%i in ('git --exec-path') do set "PATH=%%i\..\..\..\usr\bin;%PATH%"

make -j%NUMBER_OF_PROCESSORS% %*
