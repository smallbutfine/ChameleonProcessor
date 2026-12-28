<#
.SYNOPSIS
    One-click local build + install for ChameleonProcessor (Windows).

.DESCRIPTION
    Configures with CMake/Ninja, builds VST3 + CLAP + Standalone in Release,
    and installs them to the standard per-machine/per-user locations:

      VST3       C:\Program Files\Common Files\VST3\ChameleonProcessor.vst3
      CLAP       %LOCALAPPDATA%\Programs\Common\CLAP\ChameleonProcessor.clap
      Standalone %LOCALAPPDATA%\Programs\ChameleonProcessor\ChameleonProcessor.exe

    Requires Visual Studio 2022/2026 (BuildTools or full) with the
    "Desktop development with C++" workload, plus the git submodules:

      git submodule update --init --recursive

    Installing the VST3 into Program Files needs administrator rights;
    this script relaunches itself elevated when needed (UAC prompt) and
    then waits for Enter before closing, so the output stays readable.

.PARAMETER Configuration
    CMake build type. Default: Release.

.PARAMETER NoInstall
    Build only; skip copying to the install locations.

.PARAMETER Package
    After building, also create the Windows installer package
    (dist\ChameleonProcessor-<version>-Windows-Setup.exe) via
    scripts\installer\create-windows-installer.ps1 (Inno Setup).

.PARAMETER KeepWindowOpen
    Internal: set on the elevated relaunch so that window pauses at the
    end instead of closing immediately.

.EXAMPLE
    .\scripts\build-install.ps1
    .\scripts\build-install.ps1 -NoInstall
#>
[CmdletBinding()]
param(
    [string]$Configuration = "Release",
    [switch]$NoInstall,
    [switch]$Package,
    [switch]$KeepWindowOpen
)

$ErrorActionPreference = "Stop"

# --- self-elevate (VST3 install dir is under Program Files) -----------------
# Done here rather than in the .bat: relaunching a .bat via Start-Process
# corrupts its command line (cmd /c quote-stripping), while powershell ->
# powershell quoting is reliable. The elevated instance is admin, so it
# proceeds straight to the build below.
$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$isAdmin = ([Security.Principal.WindowsPrincipal]$identity).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $isAdmin) {
    Write-Host "Requesting administrator rights..." -ForegroundColor Yellow
    $argList = @("-NoProfile", "-ExecutionPolicy", "Bypass", "-File", $PSCommandPath, "-Configuration", $Configuration, "-KeepWindowOpen")
    if ($NoInstall) { $argList += "-NoInstall" }
    if ($Package) { $argList += "-Package" }
    if ($args) { $argList += $args }
    $proc = Start-Process powershell -ArgumentList $argList -Verb RunAs -Wait -PassThru
    exit $proc.ExitCode
}

$scriptFailed = $false
try {
    $RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
    $BuildDir = Join-Path $RepoRoot "build"
    $Artefacts = Join-Path $BuildDir "ChameleonProcessor_artefacts\$Configuration"

    # --- prerequisites -------------------------------------------------------
    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) { throw "vswhere.exe not found - install Visual Studio (BuildTools with Desktop development with C++) first." }
    $VsInstall = (& $vswhere -latest -products * -property installationPath | Select-Object -First 1)
    if (-not $VsInstall) { throw "No Visual Studio installation found via vswhere." }
    $VcVars = Join-Path $VsInstall "VC\Auxiliary\Build\vcvars64.bat"
    if (-not (Test-Path $VcVars)) { throw "vcvars64.bat not found under $VsInstall - the C++ workload may not be installed." }

    foreach ($required in "_tools\JUCE\CMakeLists.txt", "_tools\clap-juce-extensions\CMakeLists.txt", "_tools\clap-juce-extensions\clap-libs\clap\CMakeLists.txt") {
        if (-not (Test-Path (Join-Path $RepoRoot $required))) {
            throw "Missing $required - run: git submodule update --init --recursive"
        }
    }

    # --- build (MSVC environment via vcvars, like a VS developer prompt) -----
    $targets = "ChameleonProcessor_VST3 ChameleonProcessor_CLAP ChameleonProcessor_Standalone"
    $BuildCmd = "`"$VcVars`" >nul && cmake -S `"$RepoRoot`" -B `"$BuildDir`" -G Ninja -DCMAKE_BUILD_TYPE=$Configuration && cmake --build `"$BuildDir`" --target $targets"
    Write-Host "== Configuring + building ($Configuration): VST3, CLAP, Standalone ==" -ForegroundColor Cyan
    & cmd /c $BuildCmd
    if ($LASTEXITCODE -ne 0) { throw "Build failed (exit code $LASTEXITCODE)." }

    $vst3     = Join-Path $Artefacts "VST3\ChameleonProcessor.vst3"
    $clap     = Join-Path $Artefacts "CLAP\ChameleonProcessor.clap"
    $exe      = Join-Path $Artefacts "Standalone\ChameleonProcessor.exe"
    foreach ($built in $vst3, $clap, $exe) {
        if (-not (Test-Path $built)) { throw "Expected build output missing: $built" }
    }

    if ($NoInstall) {
        Write-Host "`nBuild OK. Artefacts in: $Artefacts" -ForegroundColor Green
    } else {
        # --- install ---------------------------------------------------------
        $vst3Dest   = "C:\Program Files\Common Files\VST3\ChameleonProcessor.vst3"
        $clapDir    = Join-Path $env:LOCALAPPDATA "Programs\Common\CLAP"
        $appDir     = Join-Path $env:LOCALAPPDATA "Programs\ChameleonProcessor"

        Write-Host "`n== Installing ==" -ForegroundColor Cyan
        if (Test-Path $vst3Dest) { Remove-Item -Recurse -Force $vst3Dest }
        Copy-Item -Recurse $vst3 $vst3Dest
        Write-Host "VST3       -> $vst3Dest"

        New-Item -ItemType Directory -Force $clapDir, $appDir | Out-Null
        Copy-Item -Force $clap (Join-Path $clapDir "ChameleonProcessor.clap")
        Write-Host "CLAP       -> $(Join-Path $clapDir 'ChameleonProcessor.clap')"

        Copy-Item -Force $exe (Join-Path $appDir "ChameleonProcessor.exe")
        Write-Host "Standalone -> $(Join-Path $appDir 'ChameleonProcessor.exe')"

        Write-Host "`nDone. Rescan plugins in your DAW to pick up the new build." -ForegroundColor Green
    }

    if ($Package) {
        & (Join-Path $RepoRoot "scripts\installer\create-windows-installer.ps1") -ArtefactsDir $Artefacts
    }
}
catch {
    $scriptFailed = $true
    Write-Host "`nERROR: $_" -ForegroundColor Red
}
finally {
    if ($KeepWindowOpen) {
        Read-Host "`nPress Enter to close this window" | Out-Null
    }
}

if ($scriptFailed) { exit 1 } else { exit 0 }
