# SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
# SPDX-License-Identifier: AGPL-3.0-or-later
# Release build for Windows, run on a Windows PC.
#
# One-time setup:
#   1. Visual Studio 2022 or newer with the "Desktop development with C++" workload
#      (includes CMake).
#   2. vcpkg:  git clone https://github.com/microsoft/vcpkg C:\vcpkg
#              C:\vcpkg\bootstrap-vcpkg.bat
#              setx VCPKG_ROOT C:\vcpkg      (then open a new terminal)
#   3. The JUCE submodule:  git submodule update --init
#
# Then, from a "Developer PowerShell for VS":
#   scripts\build-windows.ps1
#
# The first run builds exiv2/lcms2/poppler through vcpkg, which takes a while;
# later runs reuse them. Output: dist\FileOrganiser-windows-x64.zip
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")

if (-not $env:VCPKG_ROOT) {
    throw "VCPKG_ROOT isn't set. See the setup steps at the top of this script."
}

cmake --preset windows-release
if ($LASTEXITCODE) { exit $LASTEXITCODE }
cmake --build --preset windows-release --parallel
if ($LASTEXITCODE) { exit $LASTEXITCODE }
ctest --preset windows-release
if ($LASTEXITCODE) { exit $LASTEXITCODE }

$out = "dist\FileOrganiser-windows-x64"
Remove-Item -Recurse -Force $out, "$out.zip" -ErrorAction SilentlyContinue
cmake --install build-windows --config Release --component FileOrganiser --prefix $out
if ($LASTEXITCODE) { exit $LASTEXITCODE }
Compress-Archive -Path "$out\*" -DestinationPath "$out.zip"

Write-Host ""
Write-Host "Windows build: $out\FileOrganiser.exe"
Write-Host "Zip:           $out.zip"
