# Build from the exact FLTK release used by the bundled headers. Return the
# library directory on stdout, keeping build messages out of the pipeline.
[CmdletBinding()]
param(
    [switch]$LowMemory,
    [ValidateSet('Release', 'Debug')][string]$Configuration = 'Release'
)

$ErrorActionPreference = 'Stop'
$revision = '9c70ea95a176933ffd575022d145c284d1fc9ef7'
$root = Join-Path (Split-Path $PSScriptRoot) 'x64\fltk-1.4.4'
$source = Join-Path $root 'src'
$patch = Join-Path $PSScriptRoot 'fltk-1.4.4-small-width-cache.patch'
$driver = if ($LowMemory) { 'gdi' } else { 'gdiplus' }
$plus = if ($LowMemory) { 'OFF' } else { 'ON' }
$build = Join-Path $root $driver
$lib = Join-Path $build "lib\$Configuration"
$suffix = if ($Configuration -eq 'Debug') { 'd' } else { '' }
$libraries = 'fltk','fltk_forms','fltk_gl','fltk_images','fltk_jpeg','fltk_png','fltk_z'

function Test-FltkLibraries {
    foreach ($name in $libraries) {
        if (!(Test-Path -LiteralPath (Join-Path $lib "$name$suffix.lib"))) { return $false }
    }
    return $true
}

$stamp = Join-Path $lib 'ksword-build.txt'
$key = "$revision $driver $((Get-FileHash $patch).Hash) $((Get-FileHash $PSCommandPath).Hash)"
if ((Test-FltkLibraries) -and (Test-Path $stamp) -and (Get-Content $stamp) -eq $key) {
    return $lib
}
if (!(Test-Path -LiteralPath $source)) {
    & git clone -c core.autocrlf=false --depth 1 --branch release-1.4.4 https://github.com/fltk/fltk.git $source | Out-Host
    if ($LASTEXITCODE) { throw 'Failed to clone FLTK 1.4.4 from GitHub.' }
}
if ((& git -C $source rev-parse HEAD) -ne $revision) {
    throw "Expected FLTK $revision in $source. Existing source left untouched."
}
& git -C $source apply --reverse --check --quiet $patch
if ($LASTEXITCODE) {
    & git -C $source apply $patch
    if ($LASTEXITCODE) { throw "Cannot apply $patch to $source." }
}
# The Windows SDK already supplies GL/glu.h. Avoid adding MinGW headers
# ahead of the MSVC runtime on machines with MSYS2 on PATH.
& cmake -S $source -B $build -G 'Visual Studio 17 2022' -A x64 -T v143 `
    '-DFLTK_OPENGL_GLU_INCLUDE_DIR:PATH=' `
    "-DFLTK_GRAPHICS_GDIPLUS=$plus" -DFLTK_BUILD_TEST=OFF -DFLTK_BUILD_FLUID=OFF `
    -DFLTK_BUILD_FLTK_OPTIONS=OFF -DFLTK_BUILD_HTML_DOCS=OFF -DFLTK_BUILD_PDF_DOCS=OFF | Out-Host
if ($LASTEXITCODE) { throw 'FLTK configuration failed.' }
& cmake --build $build --config $Configuration --parallel 8 --target fltk fltk_forms fltk_images fltk_gl | Out-Host
if ($LASTEXITCODE -or !(Test-FltkLibraries)) { throw "Failed to build the FLTK libraries in $lib." }
Set-Content -LiteralPath $stamp -Value $key -Encoding Ascii
return $lib
