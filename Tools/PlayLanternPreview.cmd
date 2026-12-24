@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0PlayLanternPreview.ps1"
if errorlevel 1 (
  echo.
  echo Lantern preview did not start. The error is shown above.
  pause
  exit /b 1
)
