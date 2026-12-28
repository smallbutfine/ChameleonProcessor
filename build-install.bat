@echo off
rem One-click local build + install (see scripts\build-install.ps1).
rem Elevation is handled inside the PowerShell script (relaunching a .bat
rem via Start-Process corrupts its command line under cmd /c quote-stripping).
setlocal
cd /d "%~dp0"

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\build-install.ps1" %*
set "EXITCODE=%errorlevel%"

echo.
if "%EXITCODE%"=="0" (
    echo Build + install finished successfully.
) else (
    echo Build + install FAILED with exit code %EXITCODE%.
)
pause
exit /b %EXITCODE%
