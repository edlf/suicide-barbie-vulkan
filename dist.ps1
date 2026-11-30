# Builds the demo in Release and packs it with its shaders and the data it loads into build\package\SuicideBarbie-Windows.zip.
# What goes into the package is set by the install rules at the end of CMakeLists.txt.
#
# usage: powershell -ExecutionPolicy Bypass -File dist.ps1

$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'build.ps1') -Configuration Release -Package
