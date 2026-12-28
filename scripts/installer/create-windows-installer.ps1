<#
.SYNOPSIS
    Build the Windows Inno Setup installer for ChameleonProcessor.

.DESCRIPTION
    Packages the JUCE Release artefacts (VST3 bundle, CLAP, Standalone .exe)
    into dist\ChameleonProcessor-<version>-Windows-Setup.exe using
    ChameleonProcessor.iss in this directory. Replaces the old APC-framework
    version of this script, which assumed a monorepo artefact layout.

    Requires Inno Setup 6 (ISCC.exe). It is searched in the standard install
    locations and on PATH; in CI it is installed with Chocolatey.

.PARAMETER Version
    Package version. Default: parsed from the project VERSION in CMakeLists.txt.

.PARAMETER ArtefactsDir
    JUCE Release artefacts directory containing VST3\, CLAP\ and Standalone\.
    Default: build\ChameleonProcessor_artefacts\Release under the repo root.

.PARAMETER OutDir
    Installer output directory. Default: dist under the repo root.

.PARAMETER InnoSetupPath
    Explicit path to ISCC.exe.

.EXAMPLE
    .\scripts\installer\create-windows-installer.ps1
    .\scripts\installer\create-windows-installer.ps1 -Version 0.2.0
#>
[CmdletBinding()]
param(
    [string]$PluginName = "ChameleonProcessor",
    [string]$Version,
    [string]$ArtefactsDir,
    [string]$OutDir,
    [string]$InnoSetupPath
)

$ErrorActionPreference = "Stop"

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
if (-not $Version) {
    $cm = Get-Content (Join-Path $RepoRoot "CMakeLists.txt") -Raw
    if ($cm -match "project\(ChameleonProcessor\s+VERSION\s+([0-9.]+)") { $Version = $Matches[1] }
    else { throw "Could not parse VERSION from CMakeLists.txt - pass -Version explicitly." }
}
if (-not $ArtefactsDir) { $ArtefactsDir = Join-Path $RepoRoot "build\$PluginName`_artefacts\Release" }
if (-not $OutDir) { $OutDir = Join-Path $RepoRoot "dist" }
$ArtefactsDir = (Resolve-Path $ArtefactsDir).Path
$OutDir = [System.IO.Path]::GetFullPath($OutDir)

# --- verify artefacts --------------------------------------------------------
$expected = @(
    (Join-Path $ArtefactsDir "VST3\$PluginName.vst3"),
    (Join-Path $ArtefactsDir "CLAP\$PluginName.clap"),
    (Join-Path $ArtefactsDir "Standalone\$PluginName.exe")
)
$missing = @($expected | Where-Object { -not (Test-Path $_) })
if ($missing.Count -gt 0) {
    throw "Missing build artefacts (build first, e.g. build-install.bat -NoInstall):`n  $($missing -join "`n  ")"
}

# --- find ISCC ---------------------------------------------------------------
if (-not $InnoSetupPath) {
    $candidates = @(
        (Join-Path ${env:ProgramFiles(x86)} "Inno Setup 6\ISCC.exe"),
        (Join-Path $env:ProgramFiles "Inno Setup 6\ISCC.exe")
    )
    $InnoSetupPath = $candidates | Where-Object { Test-Path $_ } | Select-Object -First 1
    if (-not $InnoSetupPath) {
        $cmd = Get-Command ISCC.exe -ErrorAction SilentlyContinue
        if ($cmd) { $InnoSetupPath = $cmd.Source }
    }
}
if (-not $InnoSetupPath -or -not (Test-Path $InnoSetupPath)) {
    throw "ISCC.exe (Inno Setup 6) not found. Install from https://jrsoftware.org/isdl.php or pass -InnoSetupPath."
}

New-Item -ItemType Directory -Force $OutDir | Out-Null
$iss = Join-Path $PSScriptRoot "ChameleonProcessor.iss"

Write-Host "== Packaging $PluginName $Version (Windows installer) ==" -ForegroundColor Cyan
Write-Host "Artefacts: $ArtefactsDir"
Write-Host "ISCC:      $InnoSetupPath"

& $InnoSetupPath /Qp `
    "/DPluginVersion=$Version" `
    "/DArtefactsDir=$ArtefactsDir" `
    "/DRepoRoot=$RepoRoot" `
    "/DOutDir=$OutDir" `
    $iss
if ($LASTEXITCODE -ne 0) { throw "Inno Setup compilation failed (exit code $LASTEXITCODE)." }

$installer = Join-Path $OutDir "$PluginName-$Version-Windows-Setup.exe"
if (-not (Test-Path $installer)) { throw "Installer not produced: $installer" }

Write-Host "`nInstaller created: $installer ($([math]::Round((Get-Item $installer).Length / 1MB, 2)) MB)" -ForegroundColor Green
