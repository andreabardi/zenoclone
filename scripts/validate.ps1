param(
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug',
    [string]$Pluginval = ''
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (-not $Pluginval) {
    $command = Get-Command pluginval.exe -ErrorAction SilentlyContinue
    if (-not $command) { throw 'pluginval non in PATH: specificare -Pluginval <percorso.exe>' }
    $Pluginval = $command.Source
}
$plugin = Join-Path $root "build/$Configuration/Zenoclone_artefacts/$Configuration/VST3/Zenoclone.vst3"
$log = Join-Path $root "build/$Configuration/pluginval"
New-Item -ItemType Directory -Path $log -Force | Out-Null
$nativeArgs = @('--strictness-level', '10', '--validate', $plugin, '--output-dir', $log)
$psi = [System.Diagnostics.ProcessStartInfo]::new()
$psi.FileName = $Pluginval
$psi.UseShellExecute = $false
$psi.RedirectStandardOutput = $true
$psi.RedirectStandardError = $true
foreach ($arg in $nativeArgs) { $psi.ArgumentList.Add($arg) }
$process = [System.Diagnostics.Process]::Start($psi)
$stdout = $process.StandardOutput.ReadToEndAsync()
$stderr = $process.StandardError.ReadToEndAsync()
$process.WaitForExit()
$stdout.Result | Set-Content -LiteralPath (Join-Path $log 'stdout.txt') -Encoding utf8
$stderr.Result | Set-Content -LiteralPath (Join-Path $log 'stderr.txt') -Encoding utf8
$stdout.Result
$stderr.Result
if ($process.ExitCode -ne 0) { throw "pluginval fallito ($($process.ExitCode)), vedere $log" }
