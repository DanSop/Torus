@echo off
rem Torus build wrapper; forwards all arguments to make ("build help" lists targets).

setlocal
cd /d "%~dp0"

rem Prepend Git for Windows coreutils/sh to PATH for Makefile recipes
for /f "delims=" %%i in ('git --exec-path') do set "PATH=%%i\..\..\..\usr\bin;%PATH%"

make -j%NUMBER_OF_PROCESSORS% %*
