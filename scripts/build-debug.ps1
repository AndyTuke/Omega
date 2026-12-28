# One Debug build of the devices named, and nothing else. Each device has its own version (versions.json); the last number
# of those built goes up by exactly 1.
#   scripts/build-debug.ps1 rd8, rd9          the plugins of these two in every format, their previews and tests
#   scripts/build-debug.ps1 omega-rd9-preview one target; a preview or a test program leaves the version alone
#   scripts/build-debug.ps1 all               everything
#   scripts/build-debug.ps1 all -RaiseOnly   only the versions, for a release, which GitHub builds
#   scripts/build-debug.ps1 rd8 -Release     a Release build of the plugins alone, only when the owner asks; no version goes up
param([Parameter(Mandatory, Position = 0, ValueFromRemainingArguments)] [string[]] $Target, [switch] $RaiseOnly, [switch] $Release, [string] $Log = "$PSScriptRoot/../build/build-debug.log")

Push-Location "$PSScriptRoot/.."
try
{
    $env:OMEGA_BUILD_ID = [guid]::NewGuid().ToString() # shared by every target of this build; see cmake/BuildStamp.cmake
    $text = Get-Content versions.json -Raw
    $devices = ($text | ConvertFrom-Json).PSObject.Properties.Name
    $wanted = @($Target -split ',' | ForEach-Object Trim | Where-Object { $_ }) # from bash the list comes as one string
    $all = $wanted -contains 'all'
    foreach ($w in $wanted) { if ($w -ne 'all' -and $w -notlike 'omega-*' -and $w -notin $devices) { "No such device: $w (versions.json has $($devices -join ', '))"; exit 1 } }

    # The versions go up before CMake reads them, so the one a host shows is this build's.
    $raised = $devices | Where-Object { $all -or $_ -in $wanted -or ($wanted -match "^omega-${_}_(VST3|CLAP|Standalone)$") }
    foreach ($d in $raised) { $text = [regex]::Replace($text, "(`"$d`":\s*`"\d+\.\d+\.\d+\.)(\d+)", { param($m) $m.Groups[1].Value + ([int] $m.Groups[2].Value + 1) }) }
    if ($Release) { $raised = @() }
    if ($raised) { [IO.File]::WriteAllText("$PWD/versions.json", $text) }
    if ($RaiseOnly) { "Raised: $($raised -join ', ')"; exit 0 }

    cmake -B build *> $Log
    if ($LASTEXITCODE -ne 0) { Get-Content $Log -Tail 20; exit 1 }

    $targets = foreach ($w in $wanted) {
        if ($w -like 'omega-*') { $w }
        elseif ($w -ne 'all') { (Get-ChildItem "build/omega-$w/omega-$w*.vcxproj").BaseName -match "^omega-$w(_VST3|_CLAP|_Standalone$(if (-not $Release) { '|-.*tests|-preview' }))$" }
    }
    $options = if ($all) { @() } else { @('--target') + @($targets) }
    # Four at once and at the lowest priority: the owner is using this PC (2026-12-27). The programs it starts inherit that.
    # Whole-family tests run on GitHub instead (.github/workflows/ci.yml).
    (Get-Process -Id $PID).PriorityClass = 'Idle'
    $env:MSBUILDDISABLENODEREUSE = '1'
    cmake --build build --config $(if ($Release) { 'Release' } else { 'Debug' }) --parallel 4 @options *>> $Log
    $result = $LASTEXITCODE

    Select-String -Path $Log -Pattern ' error |warning C' | Select-Object -First 20 | ForEach-Object Line
    $now = Get-Content versions.json -Raw | ConvertFrom-Json
    "Build $(if ($result) { 'FAILED' } else { 'succeeded' }): $(if ($raised) { ($raised | ForEach-Object { "$_ $($now.$_)" }) -join ', ' } else { $wanted -join ', ' }) (log: $Log)"
    exit $result
}
finally
{
    $env:OMEGA_BUILD_ID = $null
    Pop-Location
}
