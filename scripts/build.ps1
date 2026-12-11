param(
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug',
    [switch]$Test
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$install = & $vswhere -latest -products Microsoft.VisualStudio.Product.Community -property installationPath
if ($LASTEXITCODE -ne 0 -or -not $install) { throw 'Visual Studio Community non trovato' }
$vcvars = Join-Path $install 'VC\Auxiliary\Build\vcvars64.bat'
# cmd necessario per importare l'ambiente del batch ufficiale MSVC.
$environment = & cmd.exe /s /c "`"$vcvars`" >nul && set"
if ($LASTEXITCODE -ne 0) { throw 'vcvars64 non riuscito' }
foreach ($line in $environment) {
    if ($line -match '^([^=]+)=(.*)$') { [Environment]::SetEnvironmentVariable($matches[1], $matches[2], 'Process') }
}
$build = Join-Path $root "build/$Configuration"
& cmake -S $root -B $build -G Ninja "-DCMAKE_BUILD_TYPE=$Configuration" -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl
if ($LASTEXITCODE -ne 0) { throw 'Configurazione CMake fallita' }
& cmake --build $build --parallel 4
if ($LASTEXITCODE -ne 0) { throw 'Build fallita' }
if ($Test) {
    & ctest --test-dir $build --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw 'Test falliti' }
}
