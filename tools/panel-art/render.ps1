# Renders the panel artwork into omega-core/UI/Art (needs Blender 2.83 or later and Python with Pillow
# and numpy). Samples: 48 for a quick look, 300 for the pictures that ship. Only: name prefixes, comma separated.
param([int] $Samples = 300, [string] $Only = '', [string] $Out = "$PSScriptRoot/../../omega-core/UI/Art",
      [string] $Blender = 'C:/Program Files/Blender Foundation/Blender 2.83/blender.exe')

New-Item -ItemType Directory -Force $Out | Out-Null
(Get-Process -Id $PID).PriorityClass = 'Idle' # Blender inherits it; the PC stays usable
$work = Join-Path ([IO.Path]::GetTempPath()) "panel-art-$PID"
New-Item -ItemType Directory $work | Out-Null
try
{
    $arguments = @('-b', '--factory-startup', '--python-exit-code', '1', '--python', "$PSScriptRoot/render.py", '--', $work, $Samples)
    if ($Only) { $arguments += $Only }

    # Blender 2.83 crashes at random on some PCs, so run it again until it gets to the end; it skips
    # the pictures it has already made. Three runs that add nothing mean a real fault.
    $idle = 0
    do
    {
        $before = (Get-ChildItem $work).Count
        $log = & $Blender @arguments 2>&1
        $code = $LASTEXITCODE
        $idle = (Get-ChildItem $work).Count -gt $before ? 0 : $idle + 1
    } while ($code -ne 0 -and $idle -lt 3)
    if ($code -ne 0)
    {
        $log | Select-Object -Last 15
        Write-Host "Blender failed ($code); no picture was changed."
        exit 1
    }
    if (-not $Only) { python "$PSScriptRoot/paint.py" "$work/paint.png" }
    if ($LASTEXITCODE -ne 0) { exit 1 }

    Remove-Item "$work/unfinished.png" -ErrorAction Ignore
    if (-not $Only) { Remove-Item "$Out/*.png" } # a part that is no longer made leaves no picture behind
    # A whole front panel is a photograph with no see-through parts: a tenth of the size as a JPEG.
    foreach ($face in Get-ChildItem "$work/face-*.png")
    {
        python -c "import sys; from PIL import Image; Image.open(sys.argv[1]).convert('RGB').save(sys.argv[2], quality=92, subsampling=0, optimize=True)" $face.FullName (Join-Path $Out "$($face.BaseName).jpg")
        if ($LASTEXITCODE -ne 0) { exit 1 }
    }
    Copy-Item "$work/*.png" $Out -Exclude 'face-*'
    Write-Host "$((Get-ChildItem "$work/*.png").Count) pictures rendered."
}
finally { Remove-Item -Recurse -Force $work }
