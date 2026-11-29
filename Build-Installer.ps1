# SPDX-License-Identifier: GPL-3.0-only
param(
    [string]$BuildDirectory = 'build/release-0.3.5/windows',
    [string]$CMake = 'cmake',
    [string]$CyInstaller = 'build/release-0.3.5/tools/cyinstaller-win/cyinstall.exe',
    [string]$Previous,
    [string]$ReleaseDirectory = 'out/cyinstaller/windows/v0.3.5'
)
$ErrorActionPreference = 'Stop'
$arguments = @((Join-Path $PSScriptRoot 'packaging/release.py'), 'build', '--build', $BuildDirectory,
               '--engine', $CyInstaller, '--out', $ReleaseDirectory, '--cmake', $CMake)
if ($Previous) { $arguments += @('--previous', $Previous) }
& python @arguments
if ($LASTEXITCODE -ne 0) { throw 'CyMCPHub packaging failed.' }
