$ErrorActionPreference = "Stop"
# Builds "Omega Rack User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/rack/create_manual.ps1
$word = New-Object -ComObject Word.Application
$word.Visible = $false
$doc = $word.Documents.Add()
$doc.PageSetup.TopMargin    = $word.InchesToPoints(1.0)
$doc.PageSetup.BottomMargin = $word.InchesToPoints(1.0)
$doc.PageSetup.LeftMargin   = $word.InchesToPoints(1.25)
$doc.PageSetup.RightMargin  = $word.InchesToPoints(1.25)

$sel = $word.Selection

function H1($t)  { $sel.Style = $doc.Styles("Heading 1");  $sel.TypeText($t); $sel.TypeParagraph() }
function H2($t)  { $sel.Style = $doc.Styles("Heading 2");  $sel.TypeText($t); $sel.TypeParagraph() }
function H3($t)  { $sel.Style = $doc.Styles("Heading 3");  $sel.TypeText($t); $sel.TypeParagraph() }
function P($t)   { $sel.Style = $doc.Styles("Normal");      $sel.TypeText($t); $sel.TypeParagraph() }
function Br()    { $sel.InsertBreak(7) }   # wdPageBreak
function Bullet($t) { $sel.Style = $doc.Styles("List Bullet"); $sel.TypeText($t); $sel.TypeParagraph() }

# Screenshot: when an image file is given and exists in the images folder next to this script, it is
# inserted (full text width) with its caption underneath. Otherwise an italic, centred placeholder
# is written, distinct so it can be located via Find ("[Screenshot:") and replaced by artwork later.
function Pic($caption, $image = "") {
    $path = ""
    if ($image) { $path = Join-Path $PSScriptRoot ("images\" + $image) }
    $sel.Style = $doc.Styles("Normal")
    $sel.ParagraphFormat.Alignment = 1   # wdAlignParagraphCenter
    if ($path -and (Test-Path $path)) {
        $shape = $sel.InlineShapes.AddPicture($path, $false, $true)
        $shape.LockAspectRatio = -1
        if ($shape.Width -gt 432) { $shape.Width = 432 }     # text width in points (6 inches)
        if ($shape.Height -gt 340) { $shape.Height = 340 }   # keep tall crops on the page
        $sel.EndKey(5) | Out-Null   # wdLine: move past the picture
        $sel.TypeParagraph()
        $sel.Font.Italic = $true
        $sel.TypeText($caption)
        $sel.Font.Italic = $false
    } else {
        $sel.Font.Italic = $true
        $sel.TypeText("[Screenshot: $caption]")
        $sel.Font.Italic = $false
    }
    $sel.ParagraphFormat.Alignment = 0   # wdAlignParagraphLeft
    $sel.TypeParagraph()
}

# The rack's own version, major and minor only: the build number changes too often to print.
$versions = Get-Content (Join-Path $PSScriptRoot "..\..\versions.json") -Raw | ConvertFrom-Json
$version = ($versions.rack -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText("Omega Rack")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Eight-Slot Instrument Rack")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by Moog Music, Simmons, Behringer or any other instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -----------------------------------------------------------------
H1 "1. Introduction"
P "Omega Rack holds up to eight Omega instruments in one window, in any mix: drum machines, synths and sequencers. You can load the same instrument more than once. Each instrument looks and works exactly as it does in its own plugin, and you can patch cables from one instrument to another, so a DFAM can clock a Mother-32 or one instrument can frequency-modulate another."
P "Every instrument feeds a mixer channel on the rack's own panel. In a DAW you can also send any channel to its own output, so each instrument can have its own track."
P "Omega Rack holds Omega instruments only. It cannot load other plugins."

Pic "The Omega Rack window with two instruments loaded (the second one folded), the ADD DEVICE row and the rack panel at the bottom." "two-instruments.png"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "Omega Rack runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy Omega Rack.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy Omega Rack.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy Omega Rack.exe anywhere and run it."
P "The Standalone has only a main stereo output, to your sound card. Separate outputs per channel (OWN OUT) are in the plugin only."

# -- 3. The Window ---------------------------------------------------------------------
H1 "3. The Window"
P "The window has four parts, top to bottom:"
Bullet "Rack bar: the rack's preset selector in the middle, then the zoom controls, with the version and build at the right end."
Bullet "Slot stack: the loaded instruments, one under another, slot 1 at the top, then the ADD DEVICE row. Only this part scrolls."
Bullet "Rack panel: the eight OUT jacks and the mixer. It always stays in view at the bottom."
Bullet "Status bar: one line at the foot of the window. Point at any control, jack or button and it says what it is, its value and what a click does."

Pic "The window's four parts: rack bar, slot stack, rack panel and status bar."

H2 "Zoom and Scrolling"
P "Use the controls in the rack bar to size the whole window's content: - makes it smaller, + makes it bigger, and FIT picks the largest size that fills the width and shows one whole instrument. FIT is the default and follows the window as you resize it; zooming by hand leaves FIT until you click it again. Click the readout for a menu of sizes, or scroll the wheel over it to step. The zoom runs from 50% up to the width of the window (at most 200%)."
Bullet "Ctrl and = zooms in, Ctrl and - zooms out, Ctrl and 0 fits."
Bullet "Ctrl and the mouse wheel zooms around the pointer, anywhere in the window."
Bullet "The mouse wheel over a knob or switch turns it. Anywhere else it scrolls the slot stack. Once a scroll has started it keeps scrolling until the wheel has been still for a moment, so a knob passing under the pointer is never turned by accident."
P "The window can be resized freely, from 750 x 600 up to 3000 x 2400. The rack remembers its zoom, scroll position, folded slots and window size with your project."

# -- 4. Slots --------------------------------------------------------------------------
H1 "4. Slots"
P "The rack has eight slots. It shows only the slots that hold an instrument, in slot order, then one ADD DEVICE row. Empty slots are not shown."

H2 "Adding an Instrument"
P "The ADD DEVICE row has one button, CHOOSE A DEVICE. Click it for a list of every instrument, in three groups:"
Bullet "Drum machines: DFAM, SDS-3, Tea Dance, LmDrum, BMX, RD-78, RD-6, RD-8 and RD-9."
Bullet "Synths: Mother-32, Subharmonicon, Labyrinth, Pro-1, SY-1, MonoPoly, TD-3 and TD-3-MO."
Bullet "Sequencers: 1601, BQ-10 and RS-9."
P "Pick one to load it, at its starting settings, into the lowest empty slot. The status bar confirms it, for example Slot 3: DFAM loaded. When all eight slots are full, the ADD DEVICE row is gone."

Pic "The ADD DEVICE row with its CHOOSE A DEVICE button." "add.png"

H2 "The Slot Rail"
P "Each loaded slot starts with a rail that holds, left to right:"
Bullet "The fold arrow: click to hide the instrument's panel and show only its rail; click again to show it. A folded instrument keeps playing and keeps its cables. While you drag a cable, resting it on a folded slot's rail for a moment opens that slot."
Bullet "The slot number and the instrument's name."
Bullet "MIDI: the MIDI channel this slot listens to. Click for a menu of All and 1 to 16, or scroll the wheel over it to step. Each slot starts on its own number, so slot 1 listens to channel 1."
Bullet "CHANGE: puts a different instrument in this slot. It opens the same list as CHOOSE A DEVICE, with the current instrument ticked."
Bullet "REMOVE: empties the slot. The status bar then says, for example, Slot 3 emptied."
Bullet "The preset selector: chooses and saves presets for this instrument only. It is hidden while the slot is folded. See Presets and Saving."
P "CHANGE and REMOVE always ask first, because the instrument's settings and its cables to other slots are lost. Save a preset for that instrument first if you want to keep its settings. Adding an instrument does not ask, since nothing is lost."

Pic "A slot rail: fold arrow, slot number, name, MIDI, CHANGE, REMOVE and the preset selector." "rail.png"

H2 "The Instruments' Own Panels"
P "Each panel in the rack is the instrument's own panel, with its preset selector on the rail above it. Its knobs, switches, sequencer and patch bay work exactly as in the instrument's own plugin, and its presets are the same ones: a preset saved in the rack can be loaded in the instrument's own plugin, and the other way round."

# -- 5. Patch Cables -------------------------------------------------------------------
H1 "5. Patch Cables"
P "Patch cables work the same inside one instrument and between two. Drag from a jack on one panel to a jack on any other panel. If the other slot is scrolled out of view, drag towards the top or bottom of the stack and it scrolls. A cable to a slot out of view runs off the edge towards it; a cable to a folded slot ends on its rail."
Bullet "A cable always joins an output to an input. Dropping a plug on the wrong kind of jack does nothing: a new cable is not made, and a cable you moved goes back where it was. The status bar says why, for example Can't patch into an output: drop it on an input."
Bullet "An input takes up to four cables, and their signals add together; an output can feed any number of inputs. The total is held within a safe limit (12 volts), so stacking loud signals rounds them off instead of overloading. Drag the plug under the pointer to move one of them, or click the input and untick a source to take it out."
Bullet "To take the same signal to another input, Ctrl-drag from a patched input. The new cable is stacked on that input's plug and reads the same output."
Bullet "To move a cable, drag its plug. Ctrl-drag an output's plug to move that cable. Drop a plug away from any jack to unplug it."
Bullet "Right-click an output to see, recolour or unplug the cables it feeds."
P "While you drag, the status bar says what a drop on the jack under the pointer will do."
P "Every instrument in the rack runs in step with the others. A cable between two instruments arrives a tiny fraction of a millisecond late, whatever slots they are in, so audio-rate patching and feedback loops between instruments work, and an instrument sounds the same in any slot."

Pic "A cable from the DFAM's trigger output to an input on the Mother-32 below it." "cable.png"

# -- 6. The Rack Panel and Mixer -----------------------------------------------------------
H1 "6. The Rack Panel and Mixer"
P "The rack panel at the bottom has eight channel strips, one per slot, and a master level. Under each strip the panel prints the name of the instrument in that slot (a dash when the slot is empty). Every mixer control can be automated from your DAW."

Pic "The rack panel: eight channel strips, the master level and the OMEGA RACK title." "panel.png"

H2 "A Channel Strip"
P "Each strip has two columns. On the left: the OUT jack, LEVEL and MUTE. On the right: OWN OUT (plugin only), PAN and SOLO."
Bullet "OUT n (jack): what the channel plays. With no cable, it plays slot n's main output, the same sound the instrument's own plugin would give. Patch any output into it to play that instead."
Bullet "LEVEL: the channel's volume, from -inf dB (silent) up to +6 dB. Default 0 dB."
Bullet "PAN: places the channel in the stereo field, from L100 (full left) through C (centre) to R100 (full right). Default C."
Bullet "MUTE: silences the channel. Default off."
Bullet "SOLO: while any channel's SOLO is on, you hear only the soloed channels. Default off."
Bullet "OWN OUT: sends the channel to its own output instead of the main out. See Separate Outputs below. Plugin only; it is not shown in the Standalone."

H2 "Master"
P "MASTER LEVEL sets the volume of the main stereo out, from -inf dB up to +6 dB. Default 0 dB. It does not affect channels playing on their own outputs."

H2 "Separate Outputs (OWN OUT)"
P "In the plugin, Omega Rack has a main stereo output and eight extra (aux) outputs, one per channel. A channel plays in the main out or on its own output, never both."
Bullet "OWN OUT off (the default): the channel plays in the main out, and its own output is silent."
Bullet "OWN OUT on: the channel leaves the main out and plays only on its own output. It still follows its LEVEL, PAN, MUTE and SOLO, but not MASTER LEVEL. If your DAW gives that output as mono, it takes the level but not the pan."
Bullet "If that output is switched off in your DAW, the channel stays in the main out whatever OWN OUT says, so it never goes silent. The status bar tells you, for example Channel 3 Own Out: On, but output 3 is off in the host, so channel 3 plays in the main out."
P "Switching OWN OUT fades over 20 milliseconds, so it never clicks, even while playing. It can be automated as Channel n Own Out."
P "The extra outputs are off by default, so a single Omega Rack on one track behaves like any other instrument."
H3 "Example: Each Instrument on Its Own Track in Bitwig"
Bullet "Load Omega Rack on an instrument track and add your instruments."
Bullet "In Bitwig, turn on the plugin's extra outputs, so each one gets its own track or chain."
Bullet "Switch OWN OUT on for each channel you want on its own track. Channels left off stay in the main out on the rack's own track."

# To add once captured in Bitwig: Pic "OWN OUT switched on for channels 1 and 2, with their own tracks in Bitwig."

# -- 7. Clock and MIDI -----------------------------------------------------------------
H1 "7. Clock and MIDI"
P "In a DAW, every instrument in the rack follows the DAW's transport and tempo. In the Standalone, each instrument runs on its own clock, as in its own Standalone. You can also clock one instrument's sequencer from another instrument's clock or trigger output with a cable."
P "The rack has one MIDI input. Each slot plays the notes on its own MIDI channel, set on its rail (see The Slot Rail), or on all channels."

# -- 8. Presets and Saving -------------------------------------------------------------
H1 "8. Presets and Saving"
P "Your DAW project, or a rack preset, saves the whole rack: the instrument in each slot with all its settings, the cables between instruments and the mixer. A project also reopens the window as you left it."
P "The rack bar and every slot rail have the same preset selector, in the same place:"
Bullet "The < and > arrows step to the previous or next preset."
Bullet "The preset's name: click it for the list of presets, and to save as new or delete."
Bullet "SAVE: saves the current settings as a preset, and asks for a name."
P "The selector in the rack bar works on whole-rack presets, kept in Documents\Omega\Presets\Omega Rack. The selector on a slot's rail works on that instrument's presets, which live in its own folder and are shared with its own plugin."

# -- 9. Automation Reference -------------------------------------------------------------
H1 "9. Automation Reference"
P "Omega Rack shows the same list of parameters to your DAW whatever is loaded in the slots. For each channel n from 1 to 8:"
Bullet "Channel n Level: -inf dB to +6 dB, default 0 dB."
Bullet "Channel n Pan: L100 to R100, default C."
Bullet "Channel n Mute: Off or On, default Off."
Bullet "Channel n Solo: Off or On, default Off."
Bullet "Channel n Own Out: Off or On, default Off (has an effect in the plugin only)."
P "Then Master Level (-inf dB to +6 dB, default 0 dB) and Macro 1 to Macro 16. The macros are planned and do nothing yet. The instruments' own knobs are not in the DAW's list in this version."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "Omega Rack User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
