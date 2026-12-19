@echo off
cd /d "%~dp0.."
if exist "release\TwoSumAnalyzer\TwoSumAnalyzer.exe" (
    start "" "release\TwoSumAnalyzer\TwoSumAnalyzer.exe"
) else if exist "build\Release\TwoSumAnalyzer.exe" (
  start "" "build\Release\TwoSumAnalyzer.exe"
) else if exist "build\TwoSumAnalyzer.exe" (
  start "" "build\TwoSumAnalyzer.exe"
) else (
  echo The application is not built yet. Run scripts\build_windows.bat first.
  exit /b 1
)
