$ErrorActionPreference = "Stop"
# Builds "Omega RD-6 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/rd6/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).rd6.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.rd6 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Small Analogue-Style Drum Machine")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a small, simple drum machine in an early eighties style: a short bass drum, a snappy snare, two toms and thin, grainy hats. No recordings are used. Every sound is worked out as the circuits of the original would make it, except the clap, which was made by ear."
P "It has eight sounds and 32 patterns of up to 64 steps. There are tracks, which are whole songs made of patterns, and a distortion pedal after the mix."
P "The patterns are our own."

Pic "The front panel." "rd6.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has a main stereo output. In a DAW, its sounds can also have outputs of their own; see Separate Outputs. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A beat plays, in time with your song. In the Standalone, click START / STOP on the panel instead."
Bullet "Click step keys 1 to 8 (the pale keys along the bottom) to hear the beats that are already in. Each one starts when the last comes to its end."
Bullet "To write a beat of your own, click step key 9, which is empty, and then the word WRITE under PLAY, beside the MODE knob."
Bullet "Click BD beside the INSTRUMENT knob, then the step keys, to put the bass drum on steps or take it off. Then click SD, CH and the others, and do the same."
Bullet "Slide the DISTORTION switch to ON, and turn the DISTORTION and TONE knobs."
Bullet "Click the > arrow at the top of the window to hear the presets."

H2 "One Mouse Instead of Two Hands"
P "You never need to hold one key and press another. Click the two in turn. The first key stays lit until you have clicked the second."
$table1 = @(
    @("Hold FUNCTION and press a step key, for the last step", "Click FUNCTION, then the step key"),
    @("Hold CLEAR and press START / STOP, for a random pattern", "Click the word RAND. Or click CLEAR, then START / STOP"),
    @("Hold PATTERN GROUP and press TAP, for the sync settings", "Click the word SYNC, then a step key"),
    @("Hold CLEAR and press a step key, to empty that pattern", "In PATTERN PLAY, click CLEAR, then the step key")
)
Table @("With two hands", "With one mouse") $table1 @(162, 270)

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Top row: ACCENT and the levels; the five sockets; and the three distortion knobs."
Bullet "Middle row: TEMPO, SELECT, INSTRUMENT, MODE, the DISTORTION switch and VOLUME."
Bullet "Lower left: CLEAR and START / STOP. Lower right: PATTERN GROUP and TAP."
Bullet "Lower middle: SCALE with FUNCTION below it, and the sixteen step keys with a light over each. The dark bars above show where the beats fall for each place of SCALE."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "INSTRUMENT and MODE: you can also click the names round them."
Bullet "Some of the printed words are buttons too: RAND, SYNC, LAST STEP, and the BAR row at the foot."

H2 "Separate Outputs"
P "In a DAW, each sound can have a stereo output of its own, so that you can mix it and give it effects by itself. The OUTPUTS button is in the bar above the panel, left of the preset name. Click it to change between two settings:"
Bullet "OUTPUTS: MIX: everything plays in the main stereo output. This is the default."
Bullet "OUTPUTS: SEPARATE: every sound whose own output is switched on in the DAW leaves the mix and plays there instead, as loud as it was in the mix and with the same pan."
P "Switch on or add the plugin's extra outputs in the way your DAW does it. With the VST3, a sound whose output is off in the DAW stays in the mix. With the CLAP, all the outputs are always on, so at SEPARATE every sound leaves the mix."
P "Any effect on the whole mix, such as a distortion or a filter, is not heard in the separate outputs. Any reverb or send effect stays in the main output."
P "Your project remembers the setting, and presets do not change it. Projects made before this button was there open at MIX."
P "The button is not in the Standalone or in Omega Rack. The rack has OWN OUT for each of its channels instead."

# -- 5. The Sounds ---------------------------------------------------------------------
H1 "5. The Sounds"
$table2 = @(
    @("1", "AC", "Accent", "No sound of its own. The steps it is on are louder"),
    @("2", "BD", "Bass drum", "Short and round"),
    @("3", "SD", "Snare", "Tight, with bright noise"),
    @("4", "LT", "Low tom", "A falling note, with a rumble under it"),
    @("5", "HT", "High tom", "The same, higher"),
    @("6", "CY or CP", "Cymbal or clap", "A grainy wash, or a clap of hands"),
    @("7", "OH", "Open hi-hat", "Lasts half a beat, so it is longer at a slow tempo"),
    @("8", "CH", "Closed hi-hat", "A short tick. It ends the open one")
)
Table @("Number", "On the panel", "Sound", "What it is like") $table2 @(52, 60, 90, 230)
P "SELECT chooses what place 6 is: the cymbal (CY, left, the default) or the clap (CP, right). It matters only for writing and for TAP. A pattern can have both, and plays both wherever the switch is."

H2 "The Knobs"
P "All these go from 0 to 100%."
Bullet "BASS DRUM, SNARE DRUM, L.H. TOM, CYMBAL/CLAP and O.C. HI HAT: the levels. Default 50% each. The two toms share one knob, and so do the cymbal and the clap, and the two hi-hats."
Bullet "ACCENT: how much louder the accented steps are. Default 50%. At 0% they are still a little louder than the others."
Bullet "VOLUME: the volume of everything. Default 70%."

H2 "Distortion"
P "A pedal after the whole mix. The DISTORTION switch puts it in (ON) or takes it out (OFF, the default)."
Bullet "DISTORTION: from a little warmth to a thick fuzz. 0 to 100%, default 35%."
Bullet "TONE: takes away the top. 500 Hz to 8 kHz, default 3 kHz."
Bullet "LEVEL: how loud the pedal is. 0 to 100%, default 50%."

# -- 6. Patterns -----------------------------------------------------------------------
H1 "6. Patterns"
P "There are 32 patterns, in two groups of sixteen: I-1 to I-16 and II-1 to II-16. The key under PATTERN GROUP goes from one group to the other. The first eight have beats in them and the rest are empty. You can change any of them, and whatever you change is kept at once."
$table3 = @(
    @("I-1", "Silver Box", "I-5", "Tom Ladder"),
    @("I-2", "Night Bus", "I-6", "Broken"),
    @("I-3", "Post Punk", "I-7", "Half Light"),
    @("I-4", "Tin Foil", "I-8", "Triplets")
)
Table @("Pattern", "Beat", "Pattern", "Beat") $table3 @(48, 168, 48, 168)
P "A beat loses its name as soon as you change it."

H2 "MODE: Play or Write"
Bullet "PATTERN PLAY: the step keys choose a pattern. While one plays, the new one starts when it comes to its end. This is the default."
Bullet "PATTERN WRITE: the step keys are the steps of the chosen instrument."

H2 "Writing Steps"
Bullet "Choose an instrument with the INSTRUMENT knob, or click its name."
Bullet "Click a step key to put it on that step, and again to take it off. The lights show its steps, and the step playing now shows against them."
Bullet "TAP plays the chosen instrument. In PATTERN WRITE, while the pattern plays, it also puts it on the nearest step."
P "In PATTERN PLAY, while the pattern plays, TAP is STEP RESET: the pattern starts again from its first step."

H2 "Length"
P "Click FUNCTION, or the words LAST STEP, then the step key the pattern should end on. 1 to 64 steps; an empty pattern has 16. For more than 16, click 2, 3 or 4 in the BAR row between the two."
P "The keys show sixteen steps at a time. In a longer pattern, click 1 to 4 in the BAR row for the others, or turn the mouse wheel over the step keys. The number in view has its own colour."

H2 "SCALE: How Long a Step Is"
P "Each pattern has its own. The numbers go from the bottom of the switch to the top. An empty pattern is on 1."
$table4 = @(
    @("1", "Sixteenth notes", "4"),
    @("2", "Thirty-second notes", "8"),
    @("3", "Eighth note triplets", "3"),
    @("4", "Sixteenth note triplets", "6")
)
Table @("Place", "Each step is", "Steps to a beat") $table4 @(60, 212, 160)

H2 "Copying, Clearing and Random"
Bullet "CPY remembers this pattern. Go to another one and click PST to put it there."
Bullet "CLEAR twice empties this pattern and keeps its length. DEL empties it and goes back to 16 steps."
Bullet "In PATTERN PLAY, CLEAR and then a step key empties the pattern on that key."
Bullet "RAND makes up a new rhythm in this pattern, at its present length. CLEAR and then START / STOP does the same."
P "There is no undo. Copy a pattern to an empty place first if you want to keep it."

# -- 7. Tracks: Patterns in a Row ------------------------------------------------------
H1 "7. Tracks: Patterns in a Row"
P "A track is a whole song: a list of up to 250 bars, each playing one pattern. There are 8, and the INSTRUMENT knob chooses between them."

H2 "Writing a Track"
Bullet "Turn MODE to TRACK WRITE, and INSTRUMENT to the track you want."
Bullet "Choose the first pattern with the key under PATTERN GROUP and a step key, then click TAP, which is WRITE / NEXT here. The pattern goes into bar 1 and you move on to bar 2. Carry on to the end of the song."
Bullet "To check it, click CLEAR, which is D.C. / BAR RESET here, to go back to bar 1. Then keep clicking WRITE / NEXT to step through. Nothing changes unless you choose another pattern."
Bullet "To go to a bar, click FUNCTION and type its number on the keys, such as 1, 2 for bar 12 or 100, 3 for bar 103. The lights show the number."
Bullet "In the BAR row, CPY remembers this bar's pattern and PST puts it in another bar. DEL takes the bar out, and INS puts one in before it."
P "The status bar always says which bar you are on and how long the track is."

H2 "Playing a Track"
P "Turn MODE to TRACK PLAY. The track goes round and round. In a DAW it follows the place in your project. In the Standalone it starts from bar 1, or from the bar you typed after FUNCTION while it was stopped."
P "To repeat a part as you play, mark where it begins: in TRACK WRITE, go to that bar, click FUNCTION and then the key under PATTERN GROUP. In TRACK PLAY, D.S. (the TAP key) then goes back to that bar as soon as the bar playing ends."

# -- 8. Tempo and Sync -----------------------------------------------------------------
H1 "8. Tempo and Sync"
Bullet "TEMPO: 40 to 300 BPM, default 120. It is used only when there is nothing else to follow. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
Bullet "START / STOP: the light over it blinks on the beat while the pattern plays."

H2 "In a DAW"
P "The pattern plays when the DAW plays, at its tempo and its place in the song. START / STOP rests it while the song goes on, and brings it back in time."

H2 "In the Standalone"
P "START / STOP starts the pattern from its first step, at its own TEMPO, and stops it. It always opens stopped."

H2 "The SYNC Settings"
P "Click the word SYNC, and the words over the first eight step keys come into use. Click a key to choose, and click SYNC again when you are done."
$table5 = @(
    @("1", "INT", "Its own TEMPO. In a DAW it still starts and stops with the song, but always from the first step"),
    @("2", "MIDI", "Follows the DAW. This is the default"),
    @("3", "USB", "The same as MIDI here"),
    @("4", "TRIG", "Steps only when pulses come in at SYNC IN"),
    @("5", "1PPS", "SYNC IN takes one pulse for each step. This is the default"),
    @("6 to 8", "2PPQ, 24PPQ, 48PPQ", "SYNC IN takes 2, 24 or 48 pulses for each beat")
)
Table @("Key", "Word", "What it does") $table5 @(48, 120, 264)
P "If MIDI clock arrives, the pattern follows it instead of the DAW or TEMPO."

# -- 9. The Sockets --------------------------------------------------------------------
H1 "9. The Sockets"
P "The cables are for Omega Rack, where they lead to the other instruments. In the plugin on its own there is nothing useful to patch to."
Bullet "SYNC IN: pulses here move the pattern on. While a cable is in it, it is used in place of any other clock, whatever SYNC says. The pattern still has to be playing."
Bullet "SYNC OUT: a pulse for every step, to keep another instrument in step."
Bullet "LT and HT TRIGGER OUT: a short pulse each time the low or the high tom plays. Use them to set off another instrument. The toms still sound; turn L.H. TOM down if you want only the pulses."
Bullet "PHONES: the whole sound."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it."

# -- 10. MIDI --------------------------------------------------------------------------
H1 "10. MIDI"
P "The sounds answer to these notes, on any MIDI channel."
$table6 = @(
    @("Bass drum", "36, 35"),
    @("Snare", "38, 40"),
    @("Low tom", "45, 41, 43"),
    @("High tom", "50, 47, 48"),
    @("Cymbal", "49, 51, 57"),
    @("Clap", "39"),
    @("Open hi-hat", "46"),
    @("Closed hi-hat", "42, 44")
)
Table @("Sound", "Notes") $table6 @(160, 272)
Bullet "Velocity 100 is a plain hit. Softer notes are quieter, and harder ones go towards an accent, as far as the ACCENT knob is turned up."
Bullet "The sounds play to their end, however short the note."
Bullet "Notes are not written into the pattern. To record by hand, use TAP."

# -- 11. Presets and Saving ------------------------------------------------------------
H1 "11. Presets and Saving"
P "Your DAW project saves everything: the sounds, the cables, all 32 patterns and the 8 tracks. A preset holds the same things, so you can use them in another project."
P "The factory presets are different. They set the knobs and switches, and choose a pattern. Your patterns and tracks stay as they are. If MODE was on one of the TRACK places, it goes back to PATTERN PLAY. Each preset takes its own beat from the first eight patterns, so if you have changed one of those, you hear yours."
P "Loading a preset of your own, or Init, replaces everything, your patterns and tracks too. Save your work as a preset first if you want to keep it. Loading does not start or stop the pattern."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sounds and patterns, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "The tempo is used only when the pattern is not following your DAW."
$table7 = @(
    @("Silver Box", "128", "The plain kit"),
    @("Night Bus", "112", "More bass drum, softer hats"),
    @("Post Punk", "152", "Fast, with a loud snare"),
    @("Acid Crunch", "134", "The first beat through the distortion"),
    @("Tin Foil", "124", "Hats in front, with SELECT on the clap"),
    @("Tom Ladder", "118", "Loud toms and strong accents"),
    @("Broken Radio", "98", "Dark, heavy distortion"),
    @("Half Light", "84", "Slow, with a loud bass drum"),
    @("Triplets", "96", "A beat in triplets")
)
Table @("Preset", "Tempo", "What it is") $table7 @(110, 62, 260)

# -- 12. In Omega Rack -----------------------------------------------------------------
H1 "12. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With SYNC on MIDI or USB it follows the rack's tempo, in the Standalone too. With INT it keeps its own TEMPO, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "For example, patch LT TRIGGER OUT to the trigger socket of a synth, and it plays each time the low tom does."
P "See the Omega Rack manual for everything else."

# -- 13. Automation Reference ----------------------------------------------------------
H1 "13. Automation Reference"
P "Your DAW can automate these. The ranges and defaults are in the chapters above."
Bullet "Accent, Bass Drum, Snare Drum, Low and High Tom, Cymbal and Clap, Hi-Hat, and Volume."
Bullet "Distortion, Tone, Distortion Level and Distortion On."
Bullet "Tempo, Sync, Sync In Rate and Start / Stop."
Bullet "Pattern: a change waits for the end of the pattern now playing."
Bullet "Instrument, Select, Mode and Tap (press)."
P "The steps and the bars of the tracks cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
