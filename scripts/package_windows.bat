@echo off
setlocal EnableDelayedExpansion
cd /d "%~dp0.."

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
  echo ERROR: Qt 6 not found. Pass its kit path, for example:
  echo scripts\package_windows.bat C:\Qt\6.7.2\msvc2019_64
  exit /b 1
)

call scripts\build_windows.bat "%QTP%"
if errorlevel 1 exit /b 1

if exist "build\Release\TwoSumAnalyzer.exe" (
  set "BUILT_EXE=build\Release\TwoSumAnalyzer.exe"
) else if exist "build\TwoSumAnalyzer.exe" (
  set "BUILT_EXE=build\TwoSumAnalyzer.exe"
) else (
  echo ERROR: Build completed without producing TwoSumAnalyzer.exe.
  exit /b 1
)

set "OUT=release\TwoSumAnalyzer"
if exist "%OUT%" rmdir /s /q "%OUT%"
if exist "%OUT%" (
  echo ERROR: Could not clear the previous release folder: %OUT%
  exit /b 1
)
mkdir "%OUT%" || exit /b 1
copy /y "%BUILT_EXE%" "%OUT%\TwoSumAnalyzer.exe" >nul || exit /b 1

if not exist "%QTP%\bin\windeployqt.exe" (
  echo ERROR: windeployqt was not found under "%QTP%\bin".
  exit /b 1
)
"%QTP%\bin\windeployqt.exe" --no-translations --no-system-d3d-compiler --compiler-runtime "%OUT%\TwoSumAnalyzer.exe"
if errorlevel 1 exit /b 1

set "VSROOT=%VSINSTALLDIR%"
echo %QTP% | findstr /i "mingw" >nul
if %errorlevel%==0 (
  rem windeployqt cannot collect every MinGW compiler DLL, so copy the standard runtime DLLs explicitly.
  set "MINGWBIN="
  for /d %%T in (C:\Qt\Tools\mingw*_64) do set "MINGWBIN=%%T\bin"
  if not defined MINGWBIN (
    echo ERROR: Could not locate the MinGW runtime bin directory under C:\Qt\Tools.
    exit /b 1
  )
  for %%F in (libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll) do (
    if not exist "!MINGWBIN!\%%F" (
      echo ERROR: Required MinGW runtime DLL not found: !MINGWBIN!\%%F
      exit /b 1
    )
    copy /y "!MINGWBIN!\%%F" "%OUT%\" >nul || exit /b 1
  )
) else (
  if not defined VSROOT (
    if exist "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools" set "VSROOT=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools"
  )
  if not defined VSROOT (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if exist "!VSWHERE!" (
      for /f "usebackq tokens=*" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%I"
    )
  )
  if not defined VSROOT (
    echo ERROR: Could not locate Visual Studio to collect the Microsoft C++ runtime.
    exit /b 1
  )
  set "CRT_DIR="
  if exist "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Redist\MSVC\14.52.37025\x64\Microsoft.VC145.CRT" set "CRT_DIR=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Redist\MSVC\14.52.37025\x64\Microsoft.VC145.CRT"
  if not defined CRT_DIR (
    set "CRT_ROOT="
    for /f "delims=" %%R in ('dir /b /ad /o-n "%VSROOT%\VC\Redist\MSVC\14.*" 2^>nul') do if not defined CRT_ROOT set "CRT_ROOT=%VSROOT%\VC\Redist\MSVC\%%R"
    for /d %%C in ("!CRT_ROOT!\x64\Microsoft.VC*.CRT") do set "CRT_DIR=%%C"
  )
  if not defined CRT_DIR (
    echo ERROR: Could not locate the x64 Microsoft C++ runtime under "%VSROOT%\VC\Redist".
    exit /b 1
  )
  copy /y "!CRT_DIR!\*.dll" "%OUT%\" >nul || exit /b 1
)

if not exist "%OUT%\TwoSumAnalyzer.exe" (
  echo ERROR: Packaging verification failed: TwoSumAnalyzer.exe is missing.
  exit /b 1
)
if not exist "%OUT%\Qt6Core.dll" (
  echo ERROR: Packaging verification failed: Qt6Core.dll is missing.
  exit /b 1
)
if not exist "%OUT%\Qt6Widgets.dll" (
  echo ERROR: Packaging verification failed: Qt6Widgets.dll is missing.
  exit /b 1
)
if not exist "%OUT%\Qt6Charts.dll" (
  echo ERROR: Packaging verification failed: Qt6Charts.dll is missing.
  exit /b 1
)
if not exist "%OUT%\platforms\qwindows.dll" (
  echo ERROR: Packaging verification failed: platforms\qwindows.dll is missing.
  exit /b 1
)
copy /y "packaging\README.txt" "%OUT%\README.txt" >nul || exit /b 1

echo.
echo Portable release is ready: %OUT%
echo Double-click %OUT%\TwoSumAnalyzer.exe to launch the application.
exit /b 0
