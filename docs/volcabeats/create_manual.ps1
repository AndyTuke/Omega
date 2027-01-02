$ErrorActionPreference = "Stop"
# Builds "Omega Volca Beats User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/volcabeats/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).volcabeats.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.volcabeats -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Ten-Part Drum Machine with a Stutter")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a drum machine with ten parts and a stutter. Six of its drums are made like those of an analogue machine: a kick, a snare, two toms and two hi-hats, with their own knobs. The other four, a clap, claves, an agogo and a crash, are short, rough recordings that you can play faster or slower."
P "The stutter repeats a sound quickly, louder or softer each time. It makes rolls, echoes and buzzes, and it can be different for every part and every step."
P "Its recordings are ours, made for this instrument."

Pic "The front panel." "volcabeats.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has a main stereo output. In a DAW, its sounds can also have outputs of their own; see Separate Outputs. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A plain beat plays, in time with your song. In the Standalone, click the play button (the triangle) on the panel instead."
Bullet "Try the presets: click the > arrow at the top of the window."
Bullet "Turn the knobs marked KICK, SNARE, TOM and HAT to change those drums."
Bullet "Click PART < or PART > to choose a part. With STEP MODE lit, click the keys to put it on steps or take it off."
Bullet "Turn DEPTH up. The chosen part stutters; TIME sets how fast."
Bullet "Click REC and turn TIME while the beat plays, and the movement is recorded."

H2 "One Mouse Instead of Two Hands"
P "On the hardware you often hold one thing down while you press or turn another. With one mouse you never have to. What you would hold stays down by itself here:"
$hands = @(
    @("Hold FUNC and press a button", "Right-click the button. Or click FUNC, which lights, and then the button"),
    @("Hold FUNC and press a key", "Click FUNC, then the key. FUNC goes out by itself after that one use"),
    @("Hold a step and turn a knob", "With STEP MODE lit, right-click the step. It stays held, and TIME, DEPTH and PCM SPEED set that step alone. Right-click it again to let go"),
    @("Hold MEMORY and press a key", "Click MEMORY, then the key of the sequence"),
    @("Hold MUTE and press parts", "Click MUTE, then the keys of the parts, as many as you like. Key 16 brings them all back. Click MUTE again when you have finished"),
    @("Hold FUNC and MUTE, and press a part", "Right-click MUTE (SOLO), then click the part. Click MUTE again when you have finished")
)
Table @("With two hands", "With one mouse") $hands @(162, 270)
P "Only one step can be held at a time. It is also let go when you turn to another page or give the keys another job. Wherever this manual says right-click a button or a key, a click with your computer's Shift key held does the same."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Left: the STUTTER, with two large knobs, TIME and DEPTH. Below them is the display."
Bullet "Middle: the knobs of the kick, snare, toms and hi-hats. The lights flash when those drums sound."
Bullet "Right: PCM SPEED, TEMPO, PART LEVEL and VOLUME, and eight buttons."
Bullet "Foot: sixteen keys. The small lights under them show the chosen part and what is switched on."
P "The power button, the DC 9V and USB connectors and the MIDI IN socket are only for show."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "The display shows a knob's value as you turn it: 0 to 127, or -63 to 63 for PCM SPEED. The status bar shows it as a percentage, or in its own units."
Bullet "The mouse wheel over the display chooses another part. A click on the display opens a menu with the settings for tempo and the SYNC sockets."

H2 "FUNC"
P "Many buttons and keys have a second job, printed by them. Click FUNC, and it lights; the next button or key you click does its second job, and FUNC goes out."
P "For the buttons there is a short cut: right-click the button. The keys always need FUNC, because a right-click on a key holds its step (see Steps with Their Own Settings)."
$table1 = @(
    @("MUTE", "SOLO: the part of the key you click next, alone"),
    @("MEMORY", "WRITE: copies the sequence"),
    @("STEP MODE", "STEP JUMP: a key makes the sequence jump to that step"),
    @("Play", "ACTIVE STEP: the keys leave steps out"),
    @("REC", "STEP REC: writes one step after another"),
    @("LENGTH", "DOUBLE: makes the sequence twice as long"),
    @("Keys 1 to 10", "Choose a part without playing it"),
    @("Key 11", "MOTION REC STUTTER, on or off: whether REC records TIME and DEPTH. Default on"),
    @("Key 12", "MOTION REC SPEED, on or off: whether REC records PCM SPEED. Default on"),
    @("Key 13", "GLOBAL STUTTER, on or off"),
    @("Key 14", "CLEAR ACT.STEP: brings back every step left out"),
    @("Key 15", "CLEAR PART: the chosen part's steps and recorded knobs"),
    @("Key 16", "CLEAR ALL: every part's steps and recorded knobs")
)
Table @("After FUNC", "What it does") $table1 @(110, 322)

H2 "Separate Outputs"
P "In a DAW, each of the ten parts can have a stereo output of its own, so that you can mix it and give it effects by itself. The OUTPUTS button is in the bar above the panel, left of the preset name. Click it to change between two settings:"
Bullet "OUTPUTS: MIX: everything plays in the main stereo output. This is the default."
Bullet "OUTPUTS: SEPARATE: every sound whose own output is switched on in the DAW leaves the mix and plays there instead, as loud as it was in the mix and with the same pan."
P "Switch on or add the plugin's extra outputs in the way your DAW does it. With the VST3, a sound whose output is off in the DAW stays in the mix. With the CLAP, all the outputs are always on, so at SEPARATE every sound leaves the mix."
P "Any effect on the whole mix, such as a distortion or a filter, is not heard in the separate outputs. Any reverb or send effect stays in the main output."
P "Your project remembers the setting, and presets do not change it. Projects made before this button was there open at MIX."
P "The button is not in the Standalone or in Omega Rack. The rack has OWN OUT for each of its channels instead."

# -- 5. The Drums ----------------------------------------------------------------------
H1 "5. The Drums"
P "All these knobs go from 0 to 100%."
$table2 = @(
    @("KICK", "CLICK", "40%", "The knock at the start"),
    @("KICK", "PITCH", "30%", "How high it is"),
    @("KICK", "DECAY", "50%", "How long it rings"),
    @("SNARE", "SNAPPY", "60%", "How much of the wires' noise there is"),
    @("SNARE", "PITCH", "40%", "How high the drum is"),
    @("SNARE", "DECAY", "45%", "How long it rings"),
    @("TOM", "HI PITCH", "50%", "How high the high tom is"),
    @("TOM", "LO PITCH", "40%", "How high the low tom is"),
    @("TOM", "DECAY", "45%", "How long both ring"),
    @("HAT", "CLOSED DECAY", "35%", "How long the closed hi-hat rings"),
    @("HAT", "OPEN DECAY", "50%", "How long the open hi-hat rings"),
    @("HAT", "GRAIN", "70%", "How fine the hi-hats' noise is: rough to the left, smooth to the right")
)
Table @("Drum", "Knob", "Default", "What it does") $table2 @(82, 110, 60, 180)
P "The closed hi-hat cuts off the open one, as on a real pair."

H2 "The Four Recordings"
P "PCM SPEED plays the clap, claves, agogo or crash faster and higher, or slower and lower. Each has its own setting. -24 to +24 semitones, default 0. The knob is for whichever of the four you chose last, and does nothing to the other drums. Recorded step by step, it plays a tune."

H2 "Loudness"
Bullet "PART LEVEL: how loud the chosen part is. 0 to 100%. The kick starts at 80%, the snare at 75%, the toms and clap at 70%, and the rest at 60%."
Bullet "VOLUME: how loud everything is. 0 to 100%, default 42%."

# -- 6. The Stutter --------------------------------------------------------------------
H1 "6. The Stutter"
P "Each part has its own stutter, set by the two large knobs for the part you have chosen."
Bullet "DEPTH: how loud each repeat is, compared with the one before. Fully left, the default, there is no stutter. In the middle it dies away like an echo, and fully right it goes on and on. 0 to 100%."
Bullet "TIME: the gap between the repeats. 0 to 100%, from 12 milliseconds, which is a buzz, to 0.72 seconds. Default 50%, about 93 milliseconds."
P "A new setting is heard from the part's next hit."
P "GLOBAL STUTTER (FUNC, then key 13) is one more stutter, for all the parts at once, with a TIME and DEPTH of its own. While it is on, the two knobs are for it. Default off."

# -- 7. Sequences ----------------------------------------------------------------------
H1 "7. Sequences"
P "There are eight sequences. Each holds the steps of all ten parts and their recorded knobs. The drums' own knobs are the same for all eight. Whatever you change is kept at once; there is no need to save it."

H2 "Choosing and Copying"
Bullet "To choose: click MEMORY, then a key from 1 to 8. While one plays, the new one starts when it comes to its end."
Bullet "To copy: right-click MEMORY (WRITE), then the key to copy to. It replaces what was there, and you go on in the copy."
P "A new instrument has a plain beat in sequence 1. The others are empty."

H2 "Writing Steps"
P "Click STEP MODE so that it lights; the display shows StEP. The sixteen keys are now the steps of the chosen part, a page of sixteen at a time. Click a key to switch its step on or off. The step now playing shows against the others."

H2 "Recording"
P "Click REC while the sequence plays. With STEP MODE dark, keys 1 to 10 play the parts, and what you play goes on the nearest step. You can play by MIDI too. New hits are added to what is there. Click REC again when you are done."

H2 "Up to 64 Steps"
P "A sequence is one run of 1 to 64 steps, each a sixteenth note. A new one has sixteen. The sixteen keys show sixteen of its steps at a time, which is called a page. A sequence of 64 steps is four pages long, but it is still one sequence: it plays from step 1 to step 64 before it comes round again, and every step has its own notes and its own knob movements. The original machine has sixteen steps; the controls below are for the longer ones."
Bullet "LENGTH: click it, go to a page with < and >, then click the key of the last step. The display shows L. and the number of steps. Shorter works too: any length from 1 to 64."
Bullet "DOUBLE: right-click LENGTH. The sequence is now twice as long, and the second half starts as a copy of the first, knob movements included. Good for a variation. If that would be more than 64, it does nothing, and the display shows FuLL."
Bullet "< and >: choose the page, steps 1 to 16, 17 to 32, 33 to 48 or 49 to 64. The light under its number shows it. The page that is playing blinks."
Bullet "Right-click < or >: the page follows the step that is playing. Right-click again, or click an arrow, to stay on one page."

H2 "Step Recording"
P "With the sequence stopped, right-click REC (STEP REC). The display shows r. and the number of the step."
Bullet "Keys 1 to 10: put that part on this step, and go to the next."
Bullet "PART >: goes to the next step and leaves this one as it is. PART <: goes back."
Bullet "REC: takes the chosen part off this step, and goes to the next."
Bullet "FUNC: ends."

H2 "Leaving Steps Out and Jumping"
P "Right-click play (ACTIVE STEP). The keys show which steps play, and a click leaves one out. The sequence closes over the gap and gets shorter, so with two steps left out of sixteen it is fourteen long. Right-click play again when you are done. FUNC and key 14 bring every step back."
P "For a jump, right-click STEP MODE (STEP JUMP), then click keys while the sequence plays. It goes to that step and on from there. Right-click STEP MODE again when you are done."

H2 "Mute and Solo"
Bullet "MUTE: click it, then keys 1 to 10. A lit key is heard, and a dark one is silent. Key 16 lets them all back in. Click MUTE again when you are done."
Bullet "SOLO: right-click MUTE, then the key of the part to hear alone. This mutes the others; use MUTE and key 16 to bring them back."

# -- 8. Knobs That Move ----------------------------------------------------------------
H1 "8. Knobs That Move"
P "The sequence can remember three knobs for every step: TIME and DEPTH, for each part and for the global stutter, and PCM SPEED for each of the four recordings. This is called motion."

H2 "Recording Movements"
Bullet "Click REC and let the sequence play."
Bullet "Turn a knob. Its movement is written down for once round the whole sequence, up to 64 steps, from where you began."
Bullet "Listen, and do the same with another knob if you like."
Bullet "Click REC again so that nothing more is recorded."
P "Knobs jump from step to step, except PCM SPEED, which glides. To record steps without the knobs, switch off MOTION REC STUTTER (FUNC, then key 11) or MOTION REC SPEED (FUNC, then key 12)."
P "A step that has nothing recorded for a knob leaves it where you set it. If you turn a knob while its movement plays, you hear your hand until the next step that has something recorded."

H2 "Steps with Their Own Settings"
P "With STEP MODE lit, right-click a step. The display shows St. and its number, and the knobs are now for that step alone. Turn any of them, then right-click the step again to let it go. Use PCM SPEED in this way to write a tune for the agogo."

H2 "Clearing"
P "Recorded movements go with the steps: CLEAR PART (FUNC, then key 15) forgets the chosen part's steps and movements, and CLEAR ALL (FUNC, then key 16) those of every part. There is no undo. Copy the sequence with WRITE before you try something drastic."

# -- 9. Playing and Tempo --------------------------------------------------------------
H1 "9. Playing and Tempo"

H2 "In a DAW"
P "The sequence plays when the DAW plays, at its tempo and its place in the song. Click play to rest it while the song goes on, and again to bring it back in time."
P "To use the machine's own TEMPO instead, click the display and untick Follow the DAW's tempo. It then still starts and stops with the DAW, but always from the first step."

H2 "In the Standalone"
P "Play starts the sequence from its first step, at its own TEMPO, and stops it. It always opens stopped."

H2 "Tempo"
P "TEMPO: 10 to 600 BPM, default 120. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
P "If MIDI clock arrives, the sequence follows it instead of the DAW or TEMPO."

H2 "What the Display Says"
P "Seven bars make rough letters, so here is what they mean:"
$table3 = @(
    @("StEP; LIUE", "The keys are steps; the keys play the parts"),
    @("LoAd; SAUE", "Waiting for a key, after MEMORY; after WRITE"),
    @("Sq. and a number", "The sequence you have chosen"),
    @("nnut; SoLo", "MUTE; SOLO"),
    @("Act; JunP", "ACTIVE STEP; STEP JUMP"),
    @("L. and a number; FuLL", "The sequence's length, in steps; it cannot be longer"),
    @("St. and a number", "The knobs are for this step alone"),
    @("r. and a number", "Step recording, at this step"),
    @("CLr", "Cleared")
)
Table @("Display", "Meaning") $table3 @(140, 292)

# -- 10. The Sockets -------------------------------------------------------------------
H1 "10. The Sockets"
Bullet "SYNC IN: a pulse moves the sequence on, in place of any other clock. The machine still has to be playing."
Bullet "SYNC OUT: gives pulses while the sequence plays, to keep another instrument in step. They are always even, without any swing."
Bullet "PHONES: the whole sound, in mono."
P "Both SYNC sockets use one pulse for every second step. If the other instrument needs a pulse for every step, click the display and choose it under SYNC sockets."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments."

# -- 11. MIDI --------------------------------------------------------------------------
H1 "11. MIDI"
P "These notes play the parts, on any MIDI channel. C2 is note 36 when middle C is C4; some DAWs call it C1, so go by the number."
$table4 = @(
    @("1 Kick", "36 (or 35)", "6 Open hat", "46"),
    @("2 Snare", "38 (or 40)", "7 Clap", "39"),
    @("3 Low tom", "43 (or 41, 45)", "8 Claves", "75"),
    @("4 High tom", "50 (or 47, 48)", "9 Agogo", "67 (or 68)"),
    @("5 Closed hat", "42 (or 44)", "10 Crash", "49 (or 57)")
)
Table @("Part", "Note", "Part", "Note") $table4 @(96, 120, 96, 120)
P "A harder key makes a louder drum. Steps always play at full strength; use PART LEVEL for them."

# -- 12. Presets and Saving ------------------------------------------------------------
H1 "12. Presets and Saving"
P "Your DAW project saves everything: the eight sequences with their movements, the drums and the mutes. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, every sequence included. It does not start or stop the sequence. Save your own work as a preset first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sound and sequence, Save as new, Delete, and Show preset folder."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "Five of them have a variation in sequence 2: Plain Speaking, Rolling Stock, Slow Crash, Machine Shop and Cowbells At Noon. The tempo is used only when the sequence is not following your DAW."
$table5 = @(
    @("Plain Speaking", "118 BPM", "A plain beat to start from"),
    @("Rolling Stock", "124 BPM", "Hi-hats that roll"),
    @("Tin Roof Rain", "96 BPM", "A tune on the agogo"),
    @("Slow Crash", "84 BPM", "A crash that slows down"),
    @("Ladder Of Toms", "132 BPM", "Toms up and down, over 48 steps"),
    @("Machine Shop", "130 BPM", "Hard, with rough hi-hats"),
    @("Echo Chamber", "90 BPM", "Echoes on the claves, clap and agogo"),
    @("Quick Silver", "170 BPM", "Fast, broken drums"),
    @("Long Way Down", "140 BPM", "A long, low kick"),
    @("Cowbells At Noon", "108 BPM", "An agogo tune"),
    @("Glass Elevator", "126 BPM", "Claves that rise"),
    @("Half Asleep", "76 BPM", "Slow and sparse"),
    @("Seven Up", "122 BPM", "In sevens, over 56 steps"),
    @("Stutter Step", "120 BPM", "The global stutter winds up over four bars"),
    @("Paper Boats", "112 BPM", "Like a waltz, over 48 steps"),
    @("Last Orders", "128 BPM", "A kick roll at the end")
)
Table @("Preset", "Tempo", "What it is") $table5 @(110, 62, 260)

# -- 13. In Omega Rack -----------------------------------------------------------------
H1 "13. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "Follow the DAW's tempo, in the menu you get from the display, means the rack's tempo, in the Standalone too. With it off, the machine keeps its own tempo, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 14. Automation Reference ----------------------------------------------------------
H1 "14. Automation Reference"
P "These can be automated from your DAW, by their names on the panel:"
Bullet "The drums: the twelve knobs, from Kick Click to Hat Grain, and a Level and a Mute for each part."
Bullet "The stutter: a Time and a Depth for each part, Global Stutter with its own Time and Depth, and a Speed for each of the four recordings."
Bullet "The sequence: Sequence, Play / Stop, Record, Step Mode, Selected Part, Sync To Host, Sync Pulse Every, Tempo, and Motion Record Stutter and Speed."
Bullet "Volume."
P "Movements recorded on the panel (Knobs That Move) are another way to do this. They belong to the sequence, so they work in the Standalone too."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
