# One Debug build: everything, or just the targets named. The build number goes up by exactly 1.
#   scripts/build-debug.ps1
#   scripts/build-debug.ps1 omega-dfam_VST3, omega-dfam_CLAP
param([string[]] $Target = @(), [string] $Log = "$PSScriptRoot/../build/build-debug.log")

Push-Location "$PSScriptRoot/.."
try
{
    # Shared by every target of this build; see cmake/IncrementBuildNumber.cmake. The number goes up before
    # CMake reads it, so the version a host shows is this build's too.
    $env:OMEGA_BUILD_ID = [guid]::NewGuid().ToString()
    cmake -DBUILD_CONFIG=Debug -P cmake/IncrementBuildNumber.cmake *> $Log
    if ($LASTEXITCODE -eq 0) { cmake -B build *>> $Log }
    if ($LASTEXITCODE -ne 0) { Get-Content $Log -Tail 20; exit 1 }

    $Target = @($Target -split ',' | ForEach-Object Trim | Where-Object { $_ }) # from bash the list comes as one string
    $options = if ($Target) { @('--target') + $Target } else { @() }
    # Eight at once: with all sixteen the compilers ran out of memory (C1060) once the family had eleven instruments.
    cmake --build build --config Debug --parallel 8 @options *>> $Log
    $result = $LASTEXITCODE

    Select-String -Path $Log -Pattern ' error |warning C' | Select-Object -First 20 | ForEach-Object Line
    "Build $(if ($result) { 'FAILED' } else { 'succeeded' }), number $(Get-Content build_number.txt) (log: $Log)"
    exit $result
}
finally
{
    $env:OMEGA_BUILD_ID = $null
    Pop-Location
}
