# Renders the panel artwork: the parts into omega-core/UI/Art, a whole face into its product's Source/UI/Art (needs Blender
# 2.83 or later and Python with Pillow and numpy). Samples: 48 for a quick look, 300 for the pictures that ship. Only: name
# prefixes, comma separated. Out: one folder for everything, to try things out.
param([int] $Samples = 300, [string] $Only = '', [string] $Out = '',
      [string] $Blender = 'C:/Program Files/Blender Foundation/Blender 2.83/blender.exe')

$root = (Resolve-Path "$PSScriptRoot/../..").Path
$parts = $Out ? $Out : "$root/omega-core/UI/Art"
New-Item -ItemType Directory -Force $parts | Out-Null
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
    if (-not $Only) { Remove-Item "$parts/*.webp" } # a part that is no longer made leaves no picture behind
    # A whole front panel is a photograph with no see-through parts: a tenth of the size as a JPEG.
    foreach ($face in Get-ChildItem "$work/face-*.png")
    {
        $id = $face.BaseName -replace '^face-'
        if (-not $Out -and -not (Test-Path "$root/omega-$id")) { Write-Host "No product omega-$id for $($face.Name)."; exit 1 }
        $folder = $Out ? $Out : (New-Item -ItemType Directory -Force "$root/omega-$id/Source/UI/Art").FullName
        python -c "import sys; from PIL import Image; Image.open(sys.argv[1]).convert('RGB').save(sys.argv[2], quality=92, subsampling=0, optimize=True)" $face.FullName (Join-Path $folder "$($face.BaseName).jpg")
        if ($LASTEXITCODE -ne 0) { exit 1 }
    }
    # The parts, to the last pixel, in half the size of a PNG.
    python -c "import glob, os, sys; from PIL import Image; [Image.open(f).convert('RGBA').save(os.path.join(sys.argv[2], os.path.basename(f)[:-4] + '.webp'), lossless=True, quality=100, method=6) for f in glob.glob(sys.argv[1] + '/*.png') if not os.path.basename(f).startswith('face-')]" $work $parts
    if ($LASTEXITCODE -ne 0) { exit 1 }
    Write-Host "$((Get-ChildItem "$work/*.png").Count) pictures rendered."
}
finally { Remove-Item -Recurse -Force $work }
