$ErrorActionPreference = "Stop"
# Builds "Omega Mini Pops 7 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/minipops7/create_manual.ps1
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
# A paragraph that leads up to a list or table (it ends in a colon) stays on the same page as its start.
function KeepWithNext() { $sel.Paragraphs.Item(1).Previous().KeepWithNext = -1 }
function P($t)   { $sel.Style = $doc.Styles("Normal");      $sel.TypeText($t); $sel.TypeParagraph(); if ($t.EndsWith(":")) { KeepWithNext } }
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
    KeepWithNext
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).minipops7.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.minipops7 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Programmable Rhythm Box")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -----------------------------------------------------------------
H1 "1. Introduction"
P "$name is a rhythm box in the style of the sixties: thirteen small, warm percussion sounds, the sort that sat on top of a home organ. The sounds are made as they play, not from recordings."
P "Its twenty old rhythms, from Waltz to Latin Swing, are already in. Unlike the old boxes, this one lets you change them and write your own, and it has a distortion pedal after the mix for when Bossa Nova is too polite."

Pic "The front panel." "minipops7.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has a main stereo output. In a DAW, its sounds can also have outputs of their own; see Separate Outputs. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A plain beat plays, in time with your song. In the Standalone, click START / STOP on the panel instead."
Bullet "For the old rhythms, click the words PLAY PATTERN beside the MODE knob, then the key under PATTERN GROUP so that light II comes on. Now click the step keys (the sixteen pale keys). Key 2 is Bossa Nova."
Bullet "To write a beat of your own, go back to group I, click step key 2, which is empty, and then the word WRITE under PLAY."
Bullet "Click BD in the red lettering round the INSTRUMENT knob, then the step keys, to put the bass drum on steps or take it off. Then click SD, HH and the others, and do the same."
Bullet "Push the DISTORTION switch up, and turn the DISTORTION and TONE knobs."
Bullet "Click the > arrow at the top of the window to hear the presets."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Top row: knobs for the quijada, guiro and tambourine, and BALANCE; the five sockets; and the three distortion knobs."
Bullet "Middle row: TEMPO, DRUM VARIANT, INSTRUMENT, MODE, the DISTORTION switch and VOLUME."
Bullet "Lower left: CLEAR and START / STOP. Lower right: PATTERN GROUP and TAP."
Bullet "Lower middle: SCALE with FUNCTION below it, and the sixteen step keys with a light over each. The green bars above show where the beats fall for each place of SCALE."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "INSTRUMENT and MODE: you can also click the names round them."
Bullet "Some of the printed words are buttons too: RAND, SYNC, LAST STEP, and the BAR row at the foot. Its 5 to 9, 0, 100, 200 and INS are for tracks."

H2 "Lettering That Does Nothing Here"
P "STEP RESET is only for show."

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
$sounds = @(
    @("1", "BD", "Bass drum", "Soft and round"),
    @("2", "SD", "Snare", "A burst of noise, with no drum under it"),
    @("3", "CY", "Cymbal", "A longer burst of bright noise"),
    @("4", "LB", "Low bongo", "Short and round"),
    @("5", "SB", "High bongo", "The same, higher"),
    @("6", "CO", "Conga", "Lower than the bongos, and rings longer"),
    @("7", "CL", "Claves", "A high wooden click"),
    @("8", "CB", "Cowbell", "Two notes at once"),
    @("9", "HH", "Hi-hat", "A tick of bright noise"),
    @("10", "RS", "Rimshot", "Very short and dry"),
    @("11", "QUI", "Quijada", "A rattle that dies away"),
    @("12", "TAM", "Tambourine", "A short jingle"),
    @("13", "GUI", "Guiro", "A scrape")
)
Table @("Number", "On the panel", "Sound", "What it is like") $sounds @(52, 80, 90, 210)

H2 "Their Knobs"
Bullet "QUIJADA PITCH and GUIRO PITCH: how fast the rattle or scrape goes, from separate clicks to a buzz. 0 to 100%, default 50%."
Bullet "QUIJADA LEVEL, GUIRO LEVEL and TAMBOURINE: how loud each is. 0 to 100%, default 60%."
Bullet "BALANCE: to the left, the cymbal and hi-hat get quieter; to the right, the bass drum does. In the middle all three are at full level. The other sounds stay as they are. 0 to 100%, default 50%."
Bullet "DRUM VARIANT: a short snare (1) or a longer one (2). Default 1. Some of the old rhythms already use the longer one, or both, and there the switch swaps the two."
Bullet "VOLUME: 0 to 100%, default 70%."

H2 "Distortion"
P "A pedal after the whole mix. The DISTORTION switch puts it in (up) or takes it out (down, the default)."
Bullet "DISTORTION: from a little warmth to a thick, flat fuzz. 0 to 100%, default 40%."
Bullet "TONE: takes away the top. 475 Hz to 20 kHz, default 6 kHz."
Bullet "LEVEL: how loud the pedal is. 0 to 100%, default 50%."

# -- 6. Patterns -----------------------------------------------------------------------
H1 "6. Patterns"
P "There are 32 patterns, in two groups of sixteen: I-1 to I-16 and II-1 to II-16. The key under PATTERN GROUP goes from one group to the other. I-1 starts with a plain beat, I-2 to I-12 are empty, and the rest are the old rhythms. You can change any of them, and whatever you change is kept at once."

H2 "MODE: Play or Write"
Bullet "PATTERN PLAY: the step keys choose a pattern. While one plays, the new one starts when it comes to its end."
Bullet "PATTERN WRITE: the step keys are the steps of the chosen instrument. This is the default."

H2 "Writing Steps"
Bullet "Choose an instrument with the INSTRUMENT knob, or click its name."
Bullet "Click a step key to put it on that step, and again to take it off. The lights show its steps, and the step playing now shows against them."
Bullet "TAP plays the chosen instrument. In PATTERN WRITE, while the pattern plays, it also puts it on the nearest step."
P "A few of the old rhythms use a second, shorter cymbal. A step you put in yourself always has the long one."

H2 "Length"
P "Click FUNCTION, or the words LAST STEP, then the step key the pattern should end on. 1 to 64 steps; an empty pattern has 16. For more than 16, click 2, 3 or 4 in the BAR row between the two."
P "The keys show sixteen steps at a time. In a longer pattern, click 1 to 4 in the BAR row for the others, or turn the mouse wheel over the step keys. The number in view has its own colour."

H2 "SCALE: How Long a Step Is"
P "Each pattern has its own. The numbers go from the bottom of the switch to the top. An empty pattern is on 1."
$scales = @(
    @("1", "Sixteenth notes", "4"),
    @("2", "Thirty-second notes", "8"),
    @("3", "Eighth note triplets", "3"),
    @("4", "Sixteenth note triplets", "6")
)
Table @("Place", "Each step is", "Steps to a beat") $scales @(60, 212, 160)

H2 "Copying, Clearing and Random"
Bullet "CPY remembers this pattern. Go to another one and click PST to put it there."
Bullet "CLEAR twice empties this pattern and keeps its length. DEL empties it and goes back to 16 steps."
Bullet "In PATTERN PLAY, CLEAR and then a step key empties the pattern on that key."
Bullet "RAND makes up a new rhythm in this pattern, at its present length. CLEAR and then START / STOP does the same."
P "There is no undo. Copy a pattern to an empty place first if you want to keep it."

H2 "The Old Rhythms"
$rhythms = @(
    @("I-13", "Waltz", "II-7", "Jazz Waltz"),
    @("I-14", "Samba", "II-8", "Meringue"),
    @("I-15", "Mambo", "II-9", "Cha-Cha"),
    @("I-16", "Rumba", "II-10", "Beguine"),
    @("II-1", "Tango", "II-11", "Habanera"),
    @("II-2", "Bossa Nova", "II-12", "Slow Rock"),
    @("II-3", "Rock 1", "II-13", "Rock 2"),
    @("II-4", "Rock 3", "II-14", "Rock 4"),
    @("II-5", "March 2/4", "II-15", "March 6/8"),
    @("II-6", "Swing", "II-16", "Latin Swing")
)
Table @("Pattern", "Rhythm", "Pattern", "Rhythm") $rhythms @(62, 154, 62, 154)
P "A rhythm loses its name as soon as you change it. Loading Init brings them all back, but it replaces everything else too."

H2 "Tracks: Patterns in a Row"
P "A track is a whole song: a list of up to 250 bars, each playing one pattern. There are 13, and the INSTRUMENT knob chooses between them. They are kept with your project, and loading a preset leaves them alone."
P "To write one:"
Bullet "Turn MODE to TRACK WRITE, and INSTRUMENT to the track you want."
Bullet "Choose the first pattern with PATTERN GROUP and a step key, then click TAP, which is WRITE / NEXT here. The pattern goes into bar 1 and you move on to bar 2. Carry on to the end of the song."
Bullet "To check it, click CLEAR, which is D.C. / BAR RESET here, to go back to bar 1. Then keep clicking WRITE / NEXT to step through. Nothing changes unless you choose another pattern."
Bullet "To go to a bar, click FUNCTION and type its number on the keys, such as 1, 2 for bar 12 or 100, 3 for bar 103. The lights show the number."
Bullet "In the BAR row, CPY remembers this bar's pattern and PST puts it in another bar. DEL takes the bar out, and INS puts one in before it."
P "To play it, turn MODE to TRACK PLAY. The track goes round and round. In a DAW it follows the place in your project. In the Standalone it starts from bar 1, or from the bar you typed after FUNCTION while it was stopped."
P "To repeat a part as you play, mark where it begins: in TRACK WRITE, go to that bar, click FUNCTION and then the key under PATTERN GROUP. In TRACK PLAY, D.S. (the TAP key) then goes back to that bar as soon as the bar playing ends."
P "The status bar always says which bar you are on and how long the track is."

# -- 7. Tempo and Sync -----------------------------------------------------------------
H1 "7. Tempo and Sync"
Bullet "TEMPO: 40 to 300 BPM, default 120. It is used only when there is nothing else to follow. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
Bullet "START / STOP: its light blinks on the beat while the pattern plays."

H2 "In a DAW"
P "The pattern plays when the DAW plays, at its tempo and its place in the song. START / STOP rests it while the song goes on, and brings it back in time."

H2 "In the Standalone"
P "START / STOP starts the pattern from its first step, at its own TEMPO, and stops it. It always opens stopped."

H2 "The SYNC Settings"
P "Click the word SYNC, and the red words over the first eight step keys come into use. Click a key to choose, and click SYNC again when you are done."
$sync = @(
    @("1", "INT", "Its own TEMPO. In a DAW it still starts and stops with the song, but always from the first step"),
    @("2", "MIDI", "Follows the DAW. This is the default"),
    @("3", "USB", "The same as MIDI here"),
    @("4", "TRIG", "Steps only when pulses come in at SYNC IN"),
    @("5", "1PPS", "SYNC IN takes one pulse for each step. This is the default"),
    @("6 to 8", "2PPQ, 24PPQ, 48PPQ", "SYNC IN takes 2, 24 or 48 pulses for each beat")
)
Table @("Key", "Word", "What it does") $sync @(48, 120, 264)
P "If MIDI clock arrives, the pattern follows it instead of the DAW or TEMPO."

# -- 8. The Sockets --------------------------------------------------------------------
H1 "8. The Sockets"
P "The cables are for Omega Rack, where they lead to the other instruments. In the plugin on its own there is nothing useful to patch to."
Bullet "SYNC IN: pulses here move the pattern on. While a cable is in it, it is used in place of any other clock, whatever SYNC says. The pattern still has to be playing."
Bullet "QUIJADA, GUIRO and TAMB: each of these sounds on its own, after its LEVEL knob and before the distortion. It stays in the mix too."
Bullet "PHONES: the whole sound."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it."

# -- 9. MIDI ---------------------------------------------------------------------------
H1 "9. MIDI"
P "The sounds answer to these notes, on any MIDI channel. Harder notes are louder."
$notes = @(
    @("Bass drum", "36", "35", "Claves", "75", ""),
    @("Snare 1", "38", "", "Cowbell", "56", ""),
    @("Snare 2", "40", "", "Hi-hat", "42", "44, 46"),
    @("Cymbal", "49", "57", "Rimshot", "37", ""),
    @("Short cymbal", "51", "59", "Quijada", "58", ""),
    @("Low bongo", "61", "", "Tambourine", "54", ""),
    @("High bongo", "60", "", "Guiro", "73", "74"),
    @("Conga", "63", "62, 64", "", "", "")
)
Table @("Sound", "Note", "Or", "Sound", "Note", "Or") $notes @(86, 60, 70, 86, 60, 70)
Bullet "The guiro scrapes for as long as you hold the note. The other sounds play to their end."
Bullet "Notes are not written into the pattern. To record by hand, use TAP."

# -- 10. Presets and Saving ------------------------------------------------------------
H1 "10. Presets and Saving"
P "Your DAW project saves everything: the sounds, the cables and all 32 patterns and the songs. A preset holds the same things, so you can use them in another project."
P "The factory presets set the sounds and choose a pattern. Your patterns and songs stay as they are. Loading a preset of your own, or Init, replaces everything, your patterns and songs too, so save your work as a preset first if you want to keep it. Loading does not start or stop the pattern."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sounds and patterns, Save as new, Delete, and Show preset folder."
Bullet "SAVE: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "The tempo is used only when the pattern is not following your DAW."
$presets = @(
    @("Sunday Bossa", "132 BPM", "Bossa Nova, as it comes"),
    @("Rock and Fuzz", "118 BPM", "Rock 1 through the distortion"),
    @("Slow Dance", "72 BPM", "Slow Rock"),
    @("Beguine at Dusk", "112 BPM", "Beguine, with softer hi-hats"),
    @("Crushed Box", "126 BPM", "The plain beat, badly distorted")
)
Table @("Preset", "Tempo", "What it is") $presets @(110, 62, 260)

# -- 11. In Omega Rack -----------------------------------------------------------------
H1 "11. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With SYNC on MIDI or USB it follows the rack's tempo, in the Standalone too. With INT it keeps its own TEMPO, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "For example, patch GUIRO to an instrument with an audio input, to put the scrape through its filter. Or patch SYNC OUT on the SQ-1 to SYNC IN, and the pattern takes a step each time the SQ-1 does."
P "See the Omega Rack manual for everything else."

# -- 12. Automation Reference ----------------------------------------------------------
H1 "12. Automation Reference"
P "Your DAW can automate these. The ranges and defaults are in the chapters above."
Bullet "Quijada Pitch, Quijada Level, Guiro Pitch, Guiro Level, Tambourine Level, Balance and Volume."
Bullet "Distortion, Distortion Tone, Distortion Level and Distortion Switch."
Bullet "Tempo, Sync, Sync In Rate and Start / Stop."
Bullet "Pattern: a change waits for the end of the pattern now playing."
Bullet "Instrument, Drum Variant, Mode and Tap (press)."
Bullet "The first cable of SYNC IN, as SYNC IN cable."
P "The steps cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
