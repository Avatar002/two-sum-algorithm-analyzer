@echo off
rem ---------------------------------------------------------------------------
rem Builds Two Sum Algorithm Analyzer on Windows with Qt 6 (MinGW or MSVC kit).
rem
rem   scripts\build_windows.bat [Qt prefix]
rem   e.g. scripts\build_windows.bat C:\Qt\6.7.2\mingw_64
rem
rem If no prefix is given, QT_PREFIX or the newest kit under C:\Qt\6.* is used.
rem Needs the Qt 6 "Qt Charts" add-on (Qt Maintenance Tool > Additional Libraries).
rem NOTE: written for Windows but not executed in the authoring environment (Linux).
rem ---------------------------------------------------------------------------
setlocal EnableDelayedExpansion
cd /d "%~dp0.."

rem Never reuse a stale CMake cache or generated files from another checkout/machine.
if exist "build" rmdir /s /q "build"
if exist "build" (
  echo ERROR: Could not clear the previous build directory.
  exit /b 1
)

set "QTP=%~1"
if "%QTP%"=="" set "QTP=%QT_PREFIX%"
if "%QTP%"=="" (
  for /d %%D in (C:\Qt\6.*) do (
    for %%K in (mingw_64 msvc2022_64 msvc2019_64) do (
      if exist "%%D\%%K\bin\qmake.exe" set "QTP=%%D\%%K"
    )
  )
)
if "%QTP%"=="" (
  echo ERROR: Qt 6 not found. Install Qt 6 with Qt Charts, then run: scripts\build_windows.bat C:\Qt\6.x.y\mingw_64
  exit /b 1
)
echo Using Qt: %QTP%

echo %QTP% | findstr /i "mingw" >nul
if %errorlevel%==0 (
  rem --- MinGW kit: use the compiler, CMake and Ninja that ship with Qt ---
  for /d %%T in (C:\Qt\Tools\mingw*_64) do set "MINGWBIN=%%T\bin"
  if defined MINGWBIN set "PATH=!MINGWBIN!;%PATH%"
  for /d %%T in (C:\Qt\Tools\CMake_64) do set "PATH=%%T\bin;!PATH!"
  for /d %%T in (C:\Qt\Tools\Ninja) do set "PATH=%%T;!PATH!"
  where cmake >nul 2>nul || (echo ERROR: cmake not found. Install CMake or the Qt CMake tool. & exit /b 1)
  cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QTP%" || exit /b 1
  cmake --build build || exit /b 1
  set "EXE=build\TwoSumAnalyzer.exe"
) else (
  rem --- MSVC kit: run from a Visual Studio developer prompt or let CMake find VS ---
  set "CMAKE_CMD=cmake"
  if exist "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" set "CMAKE_CMD=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
  set "VSGEN="
  "!CMAKE_CMD!" --help | findstr /c:"Visual Studio 18 2026" >nul
  if not errorlevel 1 set "VSGEN=Visual Studio 18 2026"
  if not defined VSGEN (
    "!CMAKE_CMD!" --help | findstr /c:"Visual Studio 17 2022" >nul
    if not errorlevel 1 set "VSGEN=Visual Studio 17 2022"
  )
  if not defined VSGEN (
    "!CMAKE_CMD!" --help | findstr /c:"Visual Studio 16 2019" >nul
    if not errorlevel 1 set "VSGEN=Visual Studio 16 2019"
  )
  if not defined VSGEN (
    echo ERROR: No supported Visual Studio CMake generator found.
    exit /b 1
  )
  "!CMAKE_CMD!" -S . -B build -G "!VSGEN!" -A x64 -DCMAKE_PREFIX_PATH="%QTP%" || exit /b 1
  "!CMAKE_CMD!" --build build --config Release || exit /b 1
  set "EXE=build\Release\TwoSumAnalyzer.exe"
)

echo.
echo Running tests...
if defined CMAKE_CMD (
  "!CMAKE_CMD!" --build build --target RUN_TESTS --config Release || exit /b 1
) else (
  cmake --build build --target RUN_TESTS --config Release || exit /b 1
)
echo.
echo Built: %EXE%   (Qt DLLs were copied next to it by windeployqt)
echo Start: scripts\run_windows.bat
exit /b 0
