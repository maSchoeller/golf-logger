# Baut die Tests und führt sie auf dem PC aus. Es wird keine Hardware gebraucht.
#   .\run.ps1          Tests
#   .\run.ps1 -Demo    zeigt zusätzlich eine typische Sitzung
# Voraussetzung: Visual Studio mit "Desktopentwicklung mit C++".
param([switch]$Demo)

$ErrorActionPreference = 'Stop'
$source = $PSScriptRoot
$build = Join-Path $source 'build'

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere)) { throw 'Visual Studio wurde nicht gefunden.' }
# -prerelease findet auch "Insiders". Nur Installationen mit vollständigem C++ zählen.
$vs = & $vswhere -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'In Visual Studio fehlt "Desktopentwicklung mit C++".' }

# VsDevCmd.bat setzt den Compiler und die mitgelieferten Programme CMake und Ninja in den Pfad.
$devCmd = Join-Path $vs 'Common7\Tools\VsDevCmd.bat'
$steps = @(
    "set `"PATH=%PATH%;$(Split-Path $vswhere)`""
    "call `"$devCmd`" -arch=x64 -host_arch=x64 -no_logo"
    'chcp 65001 >nul'
    "cmake -S `"$source`" -B `"$build`" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo"
    "cmake --build `"$build`""
    "ctest --test-dir `"$build`" --output-on-failure"
)
if ($Demo) { $steps += "`"$build\demo.exe`"" }

$batch = Join-Path ([IO.Path]::GetTempPath()) "golf-logger-host-test-$PID.cmd"
try {
    Set-Content -Path $batch -Encoding oem -Value (@('@echo off') + ($steps | ForEach-Object { "$_ || exit /b 1" }))
    & $env:ComSpec /c $batch
    exit $LASTEXITCODE
} finally {
    Remove-Item $batch -ErrorAction SilentlyContinue
}
