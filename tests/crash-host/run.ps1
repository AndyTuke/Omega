# Builds the crash host and closes each plugin's window while its preset list is open: the old crash in Bitwig.
#   tests/crash-host/run.ps1                 the Debug CLAPs
#   tests/crash-host/run.ps1 -Config Release
#   tests/crash-host/run.ps1 -Seconds 40     and then a random session with all of them in one process
param([string] $Config = 'Debug', [int] $Seconds = 0)
$root = Resolve-Path "$PSScriptRoot/../.."
$out = "$root/build/crash-host"
New-Item -ItemType Directory -Force $out | Out-Null
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -property installationPath
$include = "$root\ThirdParty\clap-juce-extensions\clap-libs\clap\include"
cmd /c "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul 2>&1 && cd /d `"$out`" && cl /nologo /std:c++20 /EHsc /O2 /Zi /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /I `"$include`" `"$PSScriptRoot\host.cpp`" /Fe:host.exe"
if ($LASTEXITCODE -ne 0) { 'The crash host did not build'; exit 1 }

$claps = Get-ChildItem "$root/build/omega-*/omega-*_artefacts/$Config/CLAP/*.clap"
if (-not $claps) { "No $Config CLAPs found"; exit 1 }
$failed = 0
function Invoke-Session([string] $name, [string[]] $arguments)
{
    $text = & "$out/host.exe" @arguments 2>&1
    $code = $LASTEXITCODE
    if ($code -ne 0) { $script:failed++; "FAIL  $name (exit $code)"; $text | Select-String -NotMatch 'set_size' | Select-Object -Last 30 | ForEach-Object Line }
    else { "ok    $name" }
}
$env:PROBE = '0'; $env:PROBE2 = '1'
foreach ($clap in $claps) { Invoke-Session "list open, window closed: $($clap.BaseName)" @('1', '5', $clap.FullName) }
$env:PROBE = $null; $env:PROBE2 = $null
if ($Seconds -gt 0)
{
    $env:BAR = '1'; $env:AUTO = '1'
    Invoke-Session 'random session, all together' (@("$(Get-Random)", "$Seconds") + $claps.FullName)
    $env:BAR = $null; $env:AUTO = $null
}
if ($failed) { "$failed failed"; exit 1 }
'All survived'
