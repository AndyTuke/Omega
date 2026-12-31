$ErrorActionPreference = "Stop"
# Builds "Omega SY-1 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/sy1/create_manual.ps1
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

# Screenshot: when an image file is given and exists in docs/images, it is
# inserted (full text width) with its caption underneath. Otherwise an italic, centred placeholder
# is written, distinct so it can be located via Find ("[Screenshot:") and replaced by artwork later.
function Pic($caption, $image = "") {
    $path = ""
    if ($image) { $path = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot ("..\images\" + $image))) }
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

# A compact table the width of the text: small type, a bold heading row that repeats on each page, and no row
# split across two pages. $widths are in points and add up to 432.
function Table($headings, $rows, $widths) {
    $sel.Style = $doc.Styles("Normal")
    $t = $doc.Tables.Add($sel.Range, $rows.Count + 1, $headings.Count)
    $t.Borders.Enable = 1
    $t.AllowAutoFit = $false
    $t.Range.Font.Size = 9
    $t.Range.ParagraphFormat.SpaceAfter = 0
    $t.Range.ParagraphFormat.SpaceBefore = 0
    $t.TopPadding = 2
    $t.BottomPadding = 2
    $t.Rows.AllowBreakAcrossPages = 0
    for ($c = 0; $c -lt $headings.Count; $c++) {
        $t.Columns.Item($c + 1).Width = $widths[$c]
        $t.Cell(1, $c + 1).Range.Text = $headings[$c]
        for ($r = 0; $r -lt $rows.Count; $r++) { $t.Cell($r + 2, $c + 1).Range.Text = $rows[$r][$c] -replace "(?<=\s)-(?=\d)", [string][char]30 }   # 30: a minus that stays with its number
    }
    $t.Rows.Item(1).Range.Font.Bold = 1
    $t.Rows.Item(1).HeadingFormat = -1
    $sel.EndKey(6) | Out-Null   # wdStory: move below the table
    $sel.TypeParagraph()
}

# The name people see and the device's own version, major and minor only: the build number changes too often to print.
$root = Join-Path $PSScriptRoot "..\.."
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).sy1.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.sy1 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Two-Channel Percussion Synthesizer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is an electronic drum with two channels, after a famous one of 1979. It is the sound of falling disco toms, zaps, bells and sirens. It has no patterns of its own: you play it from a MIDI keyboard, from your DAW, or from a drum machine or sequencer in Omega Rack."
P "The two channels are the same, side by side. Whatever this manual says about one is true for the other."
P "The sounds it comes with are our own."

Pic "The front panel." "sy1.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track. In the Standalone, choose your keyboard under Options, Audio/MIDI Settings."
Bullet "Click the small button at CH 1 TRIG. A tom falls in pitch. CH 2 TRIG gives a snare drum."
Bullet "On your keyboard, C1 (note 36) plays channel 1 and D1 (note 38) channel 2."
Bullet "Click the > arrow at the top of the window and try the presets, with both buttons."
Bullet "Move SWEEP RANGE up, and the sound falls from higher. Move SWEEP SPEED down, and it takes longer."

H2 "One Mouse Instead of Two Hands"
P "Nothing on this panel needs two controls at once. To move a fader while you hear the sound, loop a few notes in your DAW, or turn DECAY up, click TRIG, and move the fader while it rings."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Faders and levers: drag them, or click the place you want. Double-click a fader for its default."
Bullet "TRIG buttons: click."
P "The status bar shows the real value of whatever you touch. The MIDI IN socket is only for show."

# -- 5. The Controls of a Channel ------------------------------------------------------
H1 "5. The Controls of a Channel"

H2 "Osc Mode"
P "This knob chooses what makes the sound:"
$table1 = @(
    @("A", "One tone. For toms and kicks"),
    @("B", "A second tone bends the first: bells and metal"),
    @("C", "Both tones side by side"),
    @("D", "Both, and a harder hit throws one of them higher"),
    @("E", "As B, with noise. For snares"),
    @("F", "Only noise. For hats, waves and wind")
)
Table @("Mode", "What you hear") $table1 @(60, 372)
P "Channel 1 begins at A and channel 2 at E."

H2 "The Faders"
$table2 = @(
    @("TUNE", "The pitch, 20 Hz to 8 kHz. FINE below it adds up to 2 semitones down or up", "95 Hz", "190 Hz"),
    @("DECAY", "How long the sound takes to die away. 6 ms to 2.5 s", "0.45 s", "0.22 s"),
    @("WIDTH", "Takes away the highs above this point. 60 Hz to 18 kHz", "9 kHz", "12 kHz"),
    @("SWEEP SPEED", "How quickly the pitch reaches its note. Higher is quicker. 0 to 100%", "55%", "70%"),
    @("SWEEP RANGE", "How far away it starts, up to 3 octaves. 0 to 100%", "35%", "20%"),
    @("LFO SPEED", "How fast the pitch wobbles. 0.4 to 50 Hz. The light by it blinks along", "5 Hz", "5 Hz"),
    @("LFO DEPTH", "How far it wobbles, up to 2 octaves. 0 to 100%", "0%", "0%"),
    @("OUTPUT", "How loud this channel is. 0 to 100%", "70%", "70%")
)
Table @("Fader", "What it does", "CH 1", "CH 2") $table2 @(90, 222, 60, 60)

H2 "The Levers"
Bullet "Below SWEEP: at DOWN, the default, each hit starts high and falls to its note. At UP it starts low and rises. OFF turns the sweep off."
Bullet "Below LFO: a square wave jumps between two pitches, for sirens. A triangle glides between them. OFF, the default, is in the middle."
Bullet "S/H: at ON, the pitch jumps to a new random place with each round of the LFO. LFO DEPTH sets how far. It works with the LFO's own lever at OFF too. Default OFF."
P "Mode F has no pitch, so only DECAY, WIDTH and OUTPUT change it."

# -- 6. Playing From MIDI --------------------------------------------------------------
H1 "6. Playing From MIDI"
P "The MIDI NOTES switch at the bottom decides what a note does. This switch is ours."
Bullet "DRUMS, the default: note 36 (C1) plays channel 1 and note 38 (D1) channel 2. The other notes play one or the other. The pitch is always that of TUNE."
Bullet "PITCH: you play tunes. MIDI channel 2 plays channel 2, and every other MIDI channel plays channel 1. The notes from 21 to 84 have their own pitch. FINE and the sweep still count."
P "How hard you play sets how loud the hit is. How long you hold a note makes no difference."
P "MIDI controllers 80 and 81 make the DECAY of channel 1 and of channel 2 shorter or longer. The middle, 64, leaves it where the fader is."

# -- 7. The Sockets --------------------------------------------------------------------
H1 "7. The Sockets"
$table3 = @(
    @("TUNE", "Moves the pitch of the channel, 1 volt for an octave"),
    @("TRIG", "Strikes the channel. Use a trigger from another instrument, or the sound of a drum"),
    @("MUTE", "While there is a voltage here, both channels are cut very short"),
    @("OUTPUT", "An output: this channel alone"),
    @("PHONES", "An output: both channels together")
)
Table @("Socket", "What it does") $table3 @(100, 332)
P "The first three are inputs. SENSE, beside each channel's sockets, sets how easily TRIG hears a hit: turn it up if quiet hits are missed. 0 to 100%, default 50%."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments."

# -- 8. Presets and Saving -------------------------------------------------------------
H1 "8. Presets and Saving"
P "Your DAW project saves everything: the knobs, faders, levers and cables. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, the factory presets and Init too. Save your own work as a preset first if you want to keep it. Play both channels of each one: they are usually a pair."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table4 = @(
    @("Falling Toms", "Two toms that fall"),
    @("Disco Drums", "The famous falling sound of the disco years"),
    @("Kick And Snare", "A plain pair"),
    @("Zaps", "One falls, the other rises"),
    @("Bells", "Two bells that ring"),
    @("Noise Tops", "A short and a long hat"),
    @("Two Notes At Once", "Two tones in each channel"),
    @("Hit It Harder", "Mode D: play soft and hard notes"),
    @("Random Robots", "A chattering run of random pitches"),
    @("Alarm", "Sirens"),
    @("Surf And Thunder", "Long, slow noise"),
    @("Metal Sheet", "Clanging metal")
)
Table @("Preset", "What it is") $table4 @(110, 322)

# -- 9. In Omega Rack ------------------------------------------------------------------
H1 "9. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "It answers to the MIDI channel set on its slot. The slot hands the notes on as channel 1, so in PITCH mode they play channel 1 of the drum. To play tunes on both, set the slot to All."
Bullet "You can patch cables from a drum machine or a sequencer to its TRIG sockets, and from any voltage to TUNE."
P "See the Omega Rack manual for everything else."

# -- 10. Automation Reference ----------------------------------------------------------
H1 "10. Automation Reference"
P "Your DAW can automate every knob, fader and lever. The names begin with Channel 1 or Channel 2:"
Bullet "Tune, Fine Tune, Decay, Width, Sweep Speed, Sweep Range, LFO Speed, LFO Depth, Output and Sense."
Bullet "Osc Mode, Sweep, LFO Wave, and Sample and Hold (S/H)."
Bullet "Trig (press): one hit each time it is switched on."
P "Without a channel in the name there are MIDI Notes, and the first cable of each input socket."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
