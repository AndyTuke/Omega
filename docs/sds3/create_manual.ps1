$ErrorActionPreference = "Stop"
# Builds "Omega SDS-3 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/sds3/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).sds3.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.sds3 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Four-Channel Drum Synthesizer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is an electronic drum kit with four channels, after a famous one of the late 1970s. It makes falling toms, noisy snares, gongs, and thunder. It has no patterns of its own: you play it from a MIDI keyboard or electronic pads, from your DAW, or from a drum machine or sequencer in Omega Rack."
P "The four channels are the same, side by side. Whatever this manual says about one is true for the others."
P "The sounds it comes with are our own."

Pic "The front panel." "sds3.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has a main stereo output. In a DAW, its sounds can also have outputs of their own; see Separate Outputs. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track. In the Standalone, choose your keyboard under Options, Audio/MIDI Settings."
Bullet "Click the small HIT button of each channel. You hear a kick, a snare and two toms."
Bullet "On your keyboard, C, C#, D and D# play channels 1 to 4, in any octave. The harder you play, the louder the drum is, and the further its pitch falls."
Bullet "Turn PITCH, BEND LEVEL and DECAY TIME."
Bullet "Turn the knob between noise and tone."
Bullet "Click the > arrow at the top of the window to hear the presets."

H2 "One Mouse Instead of Two Hands"
P "Nothing on this panel needs two controls at once. To turn a knob while you hear the sound, loop a few notes in your DAW, or turn DECAY TIME up, click HIT, and turn the knob while the drum rings."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Four channels. In each, the sockets and HIT are at the top. The blue knobs shape the hit, the red ones the pitch and the effects, and the fader at the bottom is the volume."
Bullet "At the right: OVERALL PITCH, the LFO, RUN TIME and OUTPUT LEVEL, for all channels together."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Faders and switches: drag them, or click the place you want."
Bullet "HIT: click."
P "The MIDI IN socket is only for show."

H2 "Separate Outputs"
P "In a DAW, each of the four channels can have a stereo output of its own, so that you can mix it and give it effects by itself. The OUTPUTS button is in the bar above the panel, left of the preset name. Click it to change between two settings:"
Bullet "OUTPUTS: MIX: everything plays in the main stereo output. This is the default."
Bullet "OUTPUTS: SEPARATE: every sound whose own output is switched on in the DAW leaves the mix and plays there instead, as loud as it was in the mix and with the same pan."
P "Switch on or add the plugin's extra outputs in the way your DAW does it. With the VST3, a sound whose output is off in the DAW stays in the mix. With the CLAP, all the outputs are always on, so at SEPARATE every sound leaves the mix."
P "Any effect on the whole mix, such as a distortion or a filter, is not heard in the separate outputs. Any reverb or send effect stays in the main output."
P "Your project remembers the setting, and presets do not change it. Projects made before this button was there open at MIX."
P "The button is not in the Standalone or in Omega Rack. The rack has OWN OUT for each of its channels instead."

# -- 5. The Controls of a Channel ------------------------------------------------------
H1 "5. The Controls of a Channel"
$table1 = @(
    @("PITCH", "How high the drum is. 15 Hz to 30 kHz. It moves noise and tone alike"),
    @("noise / tone", "At noise there is only noise. From the middle, the drum begins to ring, and at tone it is a pure note. In between, the noise takes on the pitch"),
    @("DECAY TIME", "How long the drum sounds. 50 ms to 7 s"),
    @("IMPACT CLICK", "Kicks the pitch up for a moment at the start, like a stick on the skin. 0 to 100%"),
    @("BEND LEVEL", "How far the pitch moves with each hit. 0 to 100%"),
    @("up / down", "Which way it goes. At down, the default, the drum starts high and falls to its pitch, up to four octaves. At up, it starts low and rises"),
    @("EFFECT RANGE", "How far the LFO and RUN move the pitch, up to four octaves. 0 to 100%, default 0"),
    @("LFO, RUN", "Which of the two effects this channel uses. Default off"),
    @("CHANNEL LEVEL", "The volume. 0 to 100%, default 80%")
)
Table @("Control", "What it does") $table1 @(120, 312)
P "The bend lasts as long as the sound. So a long DECAY TIME gives a slow fall."
P "The four channels begin as a small kit:"
$table2 = @(
    @("1, a kick", "48 Hz", "100%", "0.25 s", "25%", "15%"),
    @("2, a snare", "2.2 kHz", "20%", "0.16 s", "15%", "15%"),
    @("3, a low tom", "100 Hz", "95%", "0.4 s", "30%", "10%"),
    @("4, a high tom", "165 Hz", "95%", "0.32 s", "30%", "10%")
)
Table @("Channel", "PITCH", "tone", "DECAY", "BEND", "CLICK") $table2 @(122, 62, 62, 62, 62, 62)

# -- 6. The Controls for All Channels --------------------------------------------------
H1 "6. The Controls for All Channels"
Bullet "OVERALL PITCH: moves all four up or down, by up to 2 octaves. Default 0, the middle."
Bullet "OUTPUT LEVEL: 0 to 100%, default 70%."

H2 "The LFO"
P "The LFO moves the pitch up and down again and again. To hear it, set the LFO switch of a channel to LFO, and turn up its EFFECT RANGE."
Bullet "LFO RATE: how fast. Default 50%. The light blinks along."
Bullet "RANGE: slow is 0.1 to 20 Hz, for wobbles and sirens. fast is 20 Hz to 4.3 kHz, for metal and bells. Default slow."
Bullet "SHAPE: sine glides, and square jumps between two pitches. Default sine."
Bullet "LFO: turns it off for all channels at once. Default on."

H2 "Runs"
P "A run makes a drum fill step down in pitch. Set the RUN switch of the channels you want, and turn up EFFECT RANGE. The first hit starts high, and each hit after it is lower, until RUN TIME is over. Then the drums are at the pitch of their knobs, and the next hit starts a new run. All channels share the same run, so you can play it across the four drums."
Bullet "RUN TIME: how long a run lasts. 20 ms to 5 s, default 1 s."
Bullet "The RUN TIME switch turns runs off for all channels. Default on."

# -- 7. Playing From MIDI --------------------------------------------------------------
H1 "7. Playing From MIDI"
P "Every note plays a drum. C, C#, D and D# are channels 1 to 4, E, F, F# and G are channels 1 to 4 again, and so on. It answers to every MIDI channel."
P "How hard you play sets how loud the drum is, how far its pitch bends and how much it clicks. How long you hold the note makes no difference."
P "While the sustain pedal is down, every drum is cut very short."

# -- 8. The Sockets --------------------------------------------------------------------
H1 "8. The Sockets"
$table3 = @(
    @("MIC IN", "An input. A sound here plays the channel: a drum, or a trigger from another instrument. The louder it is, the harder the hit"),
    @("MIC OUT", "An output: what comes in at MIC IN, after MIC SENS."),
    @("CHANNEL", "An output: this channel alone, after its fader"),
    @("MIX", "An output: all four together"),
    @("PITCH PEDAL", "An input: moves the pitch of all four, 1 volt for an octave")
)
Table @("Socket", "What it does") $table3 @(100, 332)
P "MIC SENS. sets how easily MIC IN hears a hit. 0 to 100%, default 50%. If soft hits are missed, turn it up. The MIC switch beside it, at off, makes the channel ignore the socket."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments."

# -- 9. Presets and Saving -------------------------------------------------------------
H1 "9. Presets and Saving"
P "Your DAW project saves everything: the knobs, faders, switches and cables. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, the factory presets and Init too. Save your own work as a preset first if you want to keep it. Play all four channels of each one."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table4 = @(
    @("Disco Toms", "Four toms that fall"),
    @("Studio Kit", "A kick, a snare and two hats"),
    @("Laser Toms", "Two fall, and two rise"),
    @("Bells and Gongs", "Metal, made with the fast LFO"),
    @("Vibes", "Four soft notes with a slow wobble"),
    @("Tom Runs", "A run. Play a quick fill across all four"),
    @("Falling Skies", "A long run"),
    @("Thunder and Jets", "Long, slow noise")
)
Table @("Preset", "What it is") $table4 @(110, 322)

# -- 10. In Omega Rack -----------------------------------------------------------------
H1 "10. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables from a drum machine or a sequencer to its MIC IN sockets."
P "See the Omega Rack manual for everything else."

# -- 11. Automation Reference ----------------------------------------------------------
H1 "11. Automation Reference"
P "Your DAW can automate every knob, fader and switch:"
Bullet "For each channel, with Channel 1 to Channel 4 in front: Impact Click, Decay Time, Bend Level, Bend (up or down), Pitch, Noise / Tone, Effect Range, LFO, Run, Mic Sensitivity, Mic Trigger and Level."
Bullet "Channel 1 Hit (press) and so on: one hit each time you switch it on."
Bullet "For all: Overall Pitch, LFO Rate, LFO Range, LFO Shape, LFO, Run Time, Run and Output Level."
Bullet "The first cable of each input socket."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
