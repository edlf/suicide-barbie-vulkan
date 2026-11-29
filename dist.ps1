# Builds the demo in Release and packs it with its shaders and the data it loads into build\package\SuicideBarbie-Windows.zip.
# What goes into the package is set by the install rules at the end of CMakeLists.txt.
#
# usage: powershell -ExecutionPolicy Bypass -File dist.ps1

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$buildFolder = Join-Path $root 'build\cmake'
$packageFolder = Join-Path $root 'build\package'

# cmake from the PATH, otherwise the one that comes with Visual Studio 2022
function Find-CMake {
  $onPath = Get-Command cmake -ErrorAction SilentlyContinue
  if ($onPath) {
    return $onPath.Source
  }
  $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
  if (Test-Path $vswhere) {
    $visualStudio = & $vswhere -latest -version '[17.0,18.0)' -property installationPath
    $bundled = Join-Path "$visualStudio" 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
    if ($visualStudio -and (Test-Path $bundled)) {
      return $bundled
    }
  }
  throw 'CMake not found: install it, or the C++ CMake tools of Visual Studio 2022'
}

function Invoke-Tool([string]$tool, [string[]]$arguments) {
  & $tool @arguments
  if ($LASTEXITCODE -ne 0) {
    throw "$(Split-Path -Leaf $tool) failed with exit code $LASTEXITCODE (arguments: $arguments)"
  }
}

$cmake = Find-CMake
$cpack = Join-Path (Split-Path $cmake) 'cpack.exe'
if (-not (Test-Path (Join-Path $buildFolder 'CMakeCache.txt'))) {
  Invoke-Tool $cmake @('-S', $root, '-B', $buildFolder, '-G', 'Visual Studio 17 2022', '-A', 'x64')
}
else {
  Invoke-Tool $cmake @($buildFolder)
}
Invoke-Tool $cmake @('--build', $buildFolder, '--config', 'Release', '--target', 'SuicideBarbie')
Invoke-Tool $cpack @('--config', (Join-Path $buildFolder 'CPackConfig.cmake'), '-C', 'Release', '-B', $packageFolder)
Remove-Item -Recurse -Force (Join-Path $packageFolder '_CPack_Packages') -ErrorAction SilentlyContinue
Write-Host "Packaged $(Join-Path $packageFolder 'SuicideBarbie-Windows.zip')"
