# Build a standalone, single-source Windows application with the project's GUI library.
[CmdletBinding()]
param(
    [Parameter(Position=0)]
    [string]$Source = (Join-Path $PSScriptRoot 'examples\Hello.cpp'),
    [switch]$BuildOnly,
    [switch]$LowMemory
)

$ErrorActionPreference = 'Stop'
$file = Get-Item -LiteralPath $Source
if ($file.Extension -ne '.cpp') { throw 'Expected a .cpp file containing main().' }
$lib = Join-Path $PSScriptRoot 'KswordFrame3.0\fltk\Release\lib'
if ($LowMemory -or !(Test-Path -LiteralPath (Join-Path $lib 'fltk.lib'))) {
    $lib = & (Join-Path $PSScriptRoot 'tools\Build-FLTK.ps1') -LowMemory:$LowMemory
}

$builder = Get-Command MSBuild.exe -ErrorAction SilentlyContinue
if ($builder) {
    $msbuild = $builder.Source
} else {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $vswhere) {
        $msbuild = & $vswhere -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' |
            Select-Object -First 1
    }
    if (-not $msbuild) { throw 'Install Visual Studio C++ Build Tools with the v143 toolset.' }
}

$solution = Join-Path $PSScriptRoot 'KswordFrame3.0.sln'
& $msbuild $solution /nologo /m /v:minimal /p:Configuration=Release /p:Platform=x64 `
    "/p:KSwordAppSource=$($file.FullName)" "/p:KSwordFltkLibDir=$lib"
if ($LASTEXITCODE -ne 0) { throw "MSBuild failed ($LASTEXITCODE)." }
$app = Join-Path $PSScriptRoot "x64\Release\apps\$($file.BaseName).exe"
if (-not (Test-Path -LiteralPath $app)) { throw "Missing application output $app" }
if (-not $BuildOnly) {
    & $app
}
