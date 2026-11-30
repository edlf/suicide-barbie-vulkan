# Builds the demo on Windows with Visual Studio 2022, and with -Package packs it into build\package\SuicideBarbie-Windows.zip.
# CMake is taken from the PATH, otherwise from the C++ CMake tools of Visual Studio 2022. The Vulkan SDK must be installed
# (its installer sets VULKAN_SDK). All configurations share the multi-configuration build folder build\cmake.
#
# usage: powershell -ExecutionPolicy Bypass -File build.ps1 [-Configuration Release|Debug|RelWithDebInfo|MinSizeRel] [-Package]

param(
  [ValidateSet('Release', 'Debug', 'RelWithDebInfo', 'MinSizeRel')]
  [string]$Configuration = 'Release',
  [switch]$Package
)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$buildFolder = Join-Path $root 'build\cmake'
$packageFolder = Join-Path $root 'build\package'

function Find-VisualStudio {
  $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
  if (-not (Test-Path $vswhere)) {
    throw 'Visual Studio 2022 not found: install it with the "Desktop development with C++" workload'
  }
  $installation = & $vswhere -latest -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
  if (-not $installation) {
    throw 'Visual Studio 2022 with the C++ tools not found: add the "Desktop development with C++" workload'
  }
  return $installation
}

function Find-CMake([string]$visualStudio) {
  $onPath = Get-Command cmake -ErrorAction SilentlyContinue
  if ($onPath) {
    return $onPath.Source
  }
  $bundled = Join-Path $visualStudio 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
  if (Test-Path $bundled) {
    return $bundled
  }
  throw 'CMake not found: install CMake 3.24 or newer, or the C++ CMake tools of Visual Studio 2022'
}

function Assert-VulkanSdk {
  if (-not $env:VULKAN_SDK -or -not (Test-Path (Join-Path $env:VULKAN_SDK 'Bin\glslc.exe'))) {
    throw 'Vulkan SDK not found: install it from https://vulkan.lunarg.com/ (it sets VULKAN_SDK; open a new shell afterwards)'
  }
}

function Invoke-Tool([string]$tool, [string[]]$arguments) {
  & $tool @arguments
  if ($LASTEXITCODE -ne 0) {
    throw "$(Split-Path -Leaf $tool) failed with exit code $LASTEXITCODE (arguments: $arguments)"
  }
}

function Build-Demo([string]$cmake) {
  if (Test-Path (Join-Path $buildFolder 'CMakeCache.txt')) {
    Invoke-Tool $cmake @($buildFolder)
  }
  else {
    Invoke-Tool $cmake @('-S', $root, '-B', $buildFolder, '-G', 'Visual Studio 17 2022', '-A', 'x64')
  }
  Invoke-Tool $cmake @('--build', $buildFolder, '--config', $Configuration, '--target', 'SuicideBarbie', '--parallel')
}

function New-Package([string]$cmake) {
  $cpack = Join-Path (Split-Path $cmake) 'cpack.exe'
  Invoke-Tool $cpack @('--config', (Join-Path $buildFolder 'CPackConfig.cmake'), '-C', $Configuration, '-B', $packageFolder)
  Remove-Item -Recurse -Force (Join-Path $packageFolder '_CPack_Packages') -ErrorAction SilentlyContinue
  Write-Host "Packaged $(Join-Path $packageFolder 'SuicideBarbie-Windows.zip')"
}

$cmake = Find-CMake (Find-VisualStudio)
Assert-VulkanSdk
Write-Host "Using $(& $cmake --version | Select-Object -First 1), Vulkan SDK: $env:VULKAN_SDK"
Build-Demo $cmake
if ($Package) {
  New-Package $cmake
}
$executable = Join-Path $buildFolder "bin\$Configuration\SuicideBarbie.exe"
Write-Host "Built $executable; run it from the BarbieData folder:"
Write-Host "  cd `"$(Join-Path $root 'BarbieData')`"; & `"$executable`""
