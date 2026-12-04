@echo off
rem Builds the Torus firmware. Run "build help" for the commands.

setlocal
cd /d "%~dp0"

set COMMAND=%1
set TYPE=%2
if "%COMMAND%"=="" set COMMAND=build
if "%TYPE%"=="" set TYPE=debug

if "%COMMAND%"=="build"   goto :build
if "%COMMAND%"=="flash"   goto :flash
if "%COMMAND%"=="clean"   goto :clean
if "%COMMAND%"=="format"  goto :format
if "%COMMAND%"=="check"   goto :check
if "%COMMAND%"=="release" goto :release
if "%COMMAND%"=="help"    goto :help

echo Unknown command: %COMMAND%
call :usage
exit /b 1

:build
    call :compile %TYPE%
    exit /b %ERRORLEVEL%

:flash
    call :compile %TYPE% || exit /b 1
    cmake --build --preset %TYPE% --target flash
    exit /b %ERRORLEVEL%

:clean
    cmake -E rm -rf build out
    exit /b %ERRORLEVEL%

:format
    cmake -DMODE=fix -P cmake/format.cmake
    exit /b %ERRORLEVEL%

:check
    call :verify
    exit /b %ERRORLEVEL%

:release
    call :verify || exit /b 1
    cmake -DGENERATED_DIR=build/release/generated -DOUT_DIR=out/release -P cmake/release.cmake
    exit /b %ERRORLEVEL%

:help
    call :usage
    exit /b 0

rem Configures and builds one build type
:compile
    if not "%1"=="debug" if not "%1"=="release" (
        echo Build type must be debug or release.
        exit /b 1
    )
    cmake --preset %1 -G "MinGW Makefiles" -DCMAKE_MAKE_PROGRAM=make || exit /b 1
    cmake --build --preset %1 --parallel %NUMBER_OF_PROCESSORS%
    exit /b %ERRORLEVEL%

rem Checks formatting, then builds debug and release
:verify
    cmake -DMODE=check -P cmake/format.cmake || exit /b 1
    call :compile debug || exit /b 1
    call :compile release
    exit /b %ERRORLEVEL%

:usage
    echo Usage: build ^<command^> [debug^|release]
    echo.
    echo   build [type]   Configure and build the firmware (default: debug)
    echo   flash [type]   Build, then program the board
    echo   clean          Remove the build and out folders
    echo   format         Format the sources with clang-format
    echo   check          Check formatting, then build debug and release
    echo   release        Run check, then verify and checksum the release image
    echo   help           Show this text
    exit /b 0
