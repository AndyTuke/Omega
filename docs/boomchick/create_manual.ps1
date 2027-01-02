$ErrorActionPreference = "Stop"
# Builds "Omega Boom Chick User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/boomchick/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).boomchick.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.boomchick -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Analogue-Style Drum Machine")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -----------------------------------------------------------------
H1 "1. Introduction"
P "$name is a drum machine with a kick, a snare, two drums you can tune and bend into almost anything, and hi-hats. The sounds are made as they play, not from recordings, so every knob changes the drum itself."
P "Its sequencer has six tracks. Each can be as long as you like, up to 64 steps, and can run at its own speed, so a beat can shift against itself for a long time before it repeats. A step can come early or late, roll, or play only some of the time. The machine can also make up beats for you."
P "It has a patch bay, with an output for each voice and an input to strike each one, and it can play other drum plugins by MIDI."

Pic "The front panel." "boomchick.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has a main stereo output. In a DAW, its sounds can also have outputs of their own; see Separate Outputs. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A plain beat plays, in time with your song. In the Standalone, click the play key (the triangle) on the panel instead."
Bullet "Try the presets: click the > arrow at the top of the window. Each has its own sounds and its own beats."
Bullet "Click a drum key (K, S, D1, D2, CH or OH), then the numbered keys, to put that drum on steps or take it off."
Bullet "Turn PITCH, SWEEP and SHAPE under Drum 1 and Drum 2 to hear how far they go."
Bullet "For a new beat, click REC (the round key) so that it lights, then EDIT, then key 10 (GEN SEQ), then any numbered key. Click that key again for another one."
Bullet "To keep a beat, right-click SEQ, then click a numbered key. This saves it in that place."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. It is worth watching here, because the keys have many jobs. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "The knobs of the five voices: Kick, Snare, Drum 1, Drum 2 and Hats."
Bullet "To their right, VOLUME, TEMPO and the large VALUE knob; then the sockets and the four PAGE lights."
Bullet "The upper row of keys: EDIT, the six drums, STEP, LIVE, ROLL, SEQ, CLEAR, PAGE, stop (the square), play (the triangle) and REC (the circle)."
Bullet "The lower row: sixteen numbered keys, usually the steps of one drum."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "VALUE has no start or end. It sets whatever you are working on, and the status bar shows it."

H2 "EDIT and the Red Lettering"
P "The red words under the keys are a second layer. Click EDIT, and it lights; the next key you click does what is printed under it in red."
Bullet "For the upper row there is a short cut: right-click the key, or click it with Shift held. This does the same as EDIT and the key."
Bullet "Many of these jobs turn the numbered keys into something else, such as a length or a list of songs. STEP flashes while they do. Click STEP to go back to the steps."
Bullet "If you click EDIT by mistake, click it again and it goes out."

H2 "The Second Layer"
$layer = @(
    @("The six drums", "Mute", "The Sequencer"),
    @("STEP", "ALL: mute every drum, or none", "The Sequencer"),
    @("LIVE", "COPY", "The Sequencer"),
    @("ROLL", "CHANCE", "Steps That Vary"),
    @("SEQ", "SAVE", "Sequences and Songs"),
    @("CLEAR", "SONG", "Sequences and Songs"),
    @("PAGE", "LENGTH", "The Sequencer"),
    @("Stop", "EXTEND", "The Sequencer"),
    @("Play", "DIVISION", "The Sequencer"),
    @("REC", "CH: MIDI channel", "MIDI"),
    @("1, 2, 3", "HUMAN, SWING, QUANTIZE", "Steps That Vary"),
    @("5, 6", "D1 WAVE, D2 WAVE", "The Drums"),
    @("7", "OH LENGTH", "The Drums"),
    @("10, 11", "GEN SEQ, EUCLID", "Beats Made for You"),
    @("13", "TAP", "Playing and Tempo"),
    @("14, 15, 16", "INT, MIDI and EXT clock", "Playing and Tempo")
)
Table @("Key", "With EDIT", "Described in") $layer @(92, 180, 160)

H2 "Separate Outputs"
P "In a DAW, each of five sounds (Kick, Snare, Drum 1, Drum 2 and Hats) can have a stereo output of its own, so that you can mix it and give it effects by itself. The OUTPUTS button is in the bar above the panel, left of the preset name. Click it to change between two settings:"
Bullet "OUTPUTS: MIX: everything plays in the main stereo output. This is the default."
Bullet "OUTPUTS: SEPARATE: every sound whose own output is switched on in the DAW leaves the mix and plays there instead, as loud as it was in the mix and with the same pan."
P "Switch on or add the plugin's extra outputs in the way your DAW does it. With the VST3, a sound whose output is off in the DAW stays in the mix. With the CLAP, all the outputs are always on, so at SEPARATE every sound leaves the mix."
P "Any effect on the whole mix, such as a distortion or a filter, is not heard in the separate outputs. Any reverb or send effect stays in the main output."
P "Your project remembers the setting, and presets do not change it. Projects made before this button was there open at MIX."
P "The button is not in the Standalone or in Omega Rack. The rack has OWN OUT for each of its channels instead."

# -- 5. The Drums ----------------------------------------------------------------------
H1 "5. The Drums"
H2 "Kick"
Bullet "PITCH: 25 Hz to 200 Hz, default 52 Hz."
Bullet "DRIVE: from a clean, round kick to a hard, distorted one. 0 to 100%, default 20%."
Bullet "DECAY: how long it rings. 20 ms to 1.5 s, default 180 ms."
Bullet "LEVEL: 0 to 100%, default 75%."

H2 "Snare"
Bullet "TONE: to the left, fuller and darker; to the right, thinner and brighter. -100 to +100%, default 0%."
Bullet "NOISE: how much of the snares' rattle there is. 0 to 100%, default 60%."
Bullet "N. DECAY: how long the rattle lasts. 10 to 600 ms, default 70 ms."
Bullet "LEVEL: 0 to 100%, default 70%."

H2 "Drum 1 and Drum 2"
P "These two are the same, but start with different settings. Each can be a tom, a second kick, a zap, a bell or a siren."
Bullet "PITCH: 25 Hz to 2.5 kHz. Defaults 110 Hz and 330 Hz."
Bullet "SWEEP: how the pitch moves as the drum starts. To the left it falls from above, as a tom does; to the right it rises from below; in the middle it stays put. -100 to +100%, defaults -25% and 0%."
Bullet "SHAPE: from a smooth, pure wave to a buzzing square one. 0 to 100%, defaults 0% and 30%."
Bullet "DECAY: 10 ms to 2.0 s, defaults 150 ms and 100 ms."
Bullet "LEVEL: 0 to 100%, defaults 65% and 55%."
Bullet "FM DEPTH: how far a second wave bends the pitch, up to three octaves. 0 to 100%, defaults 0% and 30%."
Bullet "FM PITCH: how fast that wave is. Slow gives a wobble or a siren, and fast gives a clang. 1 Hz to 4.0 kHz, defaults 60 Hz and 300 Hz."
P "The second wave is set with D1 WAVE and D2 WAVE. Click EDIT, then key 5 for Drum 1 or key 6 for Drum 2, then a key from 1 to 7:"
Bullet "1 triangle, 2 saw, 3 square, 4 noise."
Bullet "5 triangle with noise, 6 saw with noise, 7 square with noise."
P "The four lights beside each drum show the choice. From the top they are noise, square, saw and triangle. Default triangle. You hear a difference only with FM DEPTH turned up."

H2 "Hats"
P "The closed and the open hi-hat share one voice, so a closed one cuts an open one short."
Bullet "PITCH: 0 to 100%, default 50%."
Bullet "FILTER: takes away the low part of the sound; higher is thinner and sharper. 800 Hz to 14.0 kHz, default 6.0 kHz."
Bullet "DECAY: how quickly either hat fades. 5 to 400 ms, default 30 ms."
Bullet "LEVEL: 0 to 100%, default 60%."
Bullet "OH LENGTH: how long the open hat stays open before it fades. Click EDIT, then key 7, then a key from 1 (shortest) to 16 (longest), or turn VALUE. 5 to 500 ms, default 120 ms."

H2 "Volume"
P "VOLUME sets the level of the whole machine. 0 to 100%, default 60%. High settings add some warm distortion."

# -- 6. The Sequencer ------------------------------------------------------------------
H1 "6. The Sequencer"
H2 "Writing Steps"
P "Click STEP, if it is not lit. Click a drum key to choose that drum, and its key lights. The numbered keys are now its steps: click one to switch it on or off. The step now playing shows against the others."
Bullet "PAGE turns to the next sixteen steps, when the track is longer than sixteen. The lights show which page you see."
Bullet "To make a step early or late, right-click it. It flashes. Turn VALUE, up to half a step either way, then right-click it again to let it go."

H2 "Length, Speed and Extend"
P "Each drum has its own. Click the drum's key first."
Bullet "LENGTH: click EDIT, PAGE, then the key for the last step. PAGE reaches the steps after 16. Or turn VALUE. 1 to 64, default 16."
Bullet "DIVISION: click EDIT, play, then a key from 1 to 16. The track runs that many times slower. At 1, the default, a step is a sixteenth note; at 4, a quarter note."
Bullet "EXTEND: click EDIT, then stop. The track gets twice as long, and the new half plays the same as the old, ready for you to change. 64 steps is the most."
P "Try a snare of 16 steps against a Drum 1 of 5. The two only meet again after 80 steps."

H2 "Muting"
Bullet "Right-click a drum key to mute that drum's track. The key goes grey. Do the same again to bring it back."
Bullet "Right-click STEP to mute every drum, or to bring them all back if they are all muted."
P "Muting stops the sequence from playing a drum. You can still play it by hand, by MIDI or through its socket."

H2 "Copy and Clear"
Bullet "To copy a drum's track: click EDIT, LIVE, the drum to copy, then the drum to copy to. The length and other settings go with it."
Bullet "To copy one step: click EDIT, LIVE, the step to copy, then the step to copy to."
Bullet "CLEAR: click it, then a step's key to empty that step, a drum key to empty that drum, or SEQ to empty all six. Click CLEAR again when you are done. Lengths and other settings stay."
P "There is no undo. Save a sequence before you try something drastic."

# -- 7. Steps That Vary ----------------------------------------------------------------
H1 "7. Steps That Vary"
H2 "Rolls"
P "With STEP lit, click ROLL. Click a step, and it flashes; then turn VALUE for how many times it sounds, from 1 to 8, spread over the step. Choose another step, or click ROLL again when you are done."

H2 "Chance"
P "Right-click ROLL (CHANCE), click a step and turn VALUE for how often it plays:"
Bullet "First comes a share of the time, from always down to 0%, in steps of 5%."
Bullet "After that come rounds: on time 1 of every 2, time 2 of every 2, time 1 of every 3, and so on up to 8. A step set to time 4 of every 4 plays once in four times round, which is good for a fill."
P "What is left to chance is the same each time you play a song from the same place, so an export sounds as you heard it."

H2 "Feel"
P "These work on the chosen drum. Click EDIT, then the numbered key, then a key from 1 to 16 for how much, or turn VALUE. Click the lit end of the row again for none. Default none."
Bullet "HUMAN (key 1): moves each step a little early or late at random, for a looser feel."
Bullet "SWING (key 2): holds back every second step, by up to half a step."
Bullet "QUANTIZE (key 3): pulls steps that are early or late back to the beat. All the way, they are exactly on it. The steps keep what you gave them, so turning it down brings the shifts back."

# -- 8. Beats Made for You -------------------------------------------------------------
H1 "8. Beats Made for You"
P "The machine can write a whole beat, or spread hits evenly over one track. What happens to it depends on REC:"
Bullet "With REC lit, or with the machine stopped, the new steps replace the old ones. While it plays, they start when the sequence next comes round."
Bullet "With REC dark, while it plays, the new steps are a fill. They play once round, and then your own beat goes on."

H2 "GEN SEQ"
P "Click EDIT, then key 10. Now each numbered key makes up a beat for all six drums, and a new one each time you click it. In each group of four, the beats get fuller from left to right."
$beats = @(
    @("1 to 4", "Straight: the kick and snare on the beat"),
    @("5 to 8", "Off the beat"),
    @("9 to 12", "Odd: hits in unexpected places"),
    @("13 to 16", "In threes, fives and sevens")
)
Table @("Keys", "Kind of beat") $beats @(92, 340)
P "It keeps the length and speed of each track. Give the tracks different lengths first for something stranger."

H2 "EUCLID"
P "Click the drum, then EDIT, then key 11. Click a numbered key for how many hits, and they are spread as evenly as they will go over the track. Three hits over eight steps, for example, give a well-known Latin rhythm. VALUE does the same, and goes down to none."

# -- 9. Playing by Hand ----------------------------------------------------------------
H1 "9. Playing by Hand"
P "Click LIVE. The drum keys now play the drums."
Bullet "REC: light it while the sequence plays, and what you play is written down, by the keys or by MIDI. It keeps your timing, early or late. Turn QUANTIZE up if you want it tighter."
Bullet "ROLL: hold it and the hi-hats roll, until you let go."
Bullet "CHANCE: right-click ROLL and hold it. About half the hits of every drum are left out, until you let go."
P "With REC lit, what ROLL and CHANCE do is written into the steps as they go by."

H2 "Changing What They Do"
Bullet "How fast ROLL is: click STEP, then ROLL, then turn VALUE without choosing a step. 1 to 8 a step, default 2."
Bullet "Which drums ROLL plays: now click LIVE. Each drum key you click joins the roll or leaves it. It also plays the drum. Click STEP when you are done, which switches LIVE off too. The hi-hats are in it to begin with."
Bullet "How much CHANCE leaves out: click STEP, right-click ROLL, then turn VALUE without choosing a step. Default 50%."

# -- 10. Sequences and Songs -----------------------------------------------------------
H1 "10. Sequences and Songs"
P "There is room for 64 sequences, on four pages of sixteen. What you hear and change is a copy of one of them. Your changes stay in the copy until you save it, so you can always go back."

H2 "Loading and Saving"
Bullet "To load: click SEQ, then a numbered key. PAGE reaches the others. The lit keys hold something. While one plays, the new one starts when the longest track comes back to its first step."
Bullet "To save: click EDIT, SEQ, then a numbered key. It replaces what was there."
Bullet "To go back to the saved version: click SEQ, then the number of the sequence you are on."
P "Loading another sequence throws away changes you have not saved. Your DAW project does keep the copy, as you left it."

H2 "Songs"
P "A song plays saved sequences one after another. There are sixteen, each of up to 32 sequences."
Bullet "To play a song: click EDIT, CLEAR, then a numbered key. CLEAR flashes while a song is chosen. Click the same number again to go back to the sequence."
Bullet "To put one together: click EDIT, CLEAR, then right-click the song's number. Each numbered key you click now adds that sequence to the end of the song, with PAGE for the others. The same one can go in many times. Click CLEAR to empty the song, and STEP when you are done."
Bullet "To play it once instead of round and round: while you are putting it together, click EDIT, then stop. Do it again to change back."
P "Songs use the saved sequences, so save your changes first. While a song plays, you hear no changes to the steps, and REC writes nothing down."
P "The starting beat and every factory preset have two sequences, 1 and 2, and a song 1 that plays them."

# -- 11. Playing and Tempo -------------------------------------------------------------
H1 "11. Playing and Tempo"
H2 "Play and Stop"
Bullet "Play starts it. While it plays, click play to go back to step 1."
Bullet "Stop, once: the drums drop out, but the sequence counts on in silence, and the two keys flash. Click play and they come back when the sequence is next at its first step; click play twice and they come back at once."
Bullet "Stop, twice: it stops."

H2 "In a DAW"
P "The sequence plays when the DAW plays. Click EDIT, then key 14, 15 or 16 to choose what it follows:"
Bullet "MIDI (key 15): the DAW's tempo and its place in the song. This is the default."
Bullet "INT (key 14): its own TEMPO. It starts and stops with the DAW, but always from step 1."
Bullet "EXT (key 16): there is nothing to switch. Put a cable in the CLOCK input and it moves a step at each pulse, whatever else is chosen."
P "If you stopped it with the stop key, click play and it falls in with the song."
P "MIDI clock, start and stop messages are followed at MIDI only. INT ignores them. MIDI notes play the drums at either."

H2 "In the Standalone"
P "Play starts it from step 1, at its own TEMPO. It always opens stopped."

H2 "Tempo"
Bullet "TEMPO: 60 to 185 BPM, default 120. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
Bullet "TAP: click EDIT, then click key 13 in time. It averages your last five clicks. If you wait more than a second and a half, it starts again. Click EDIT when you are done."
Bullet "FINE: click EDIT so that it is lit, then drag TEMPO. It moves in much finer steps. Click EDIT again when you are done."

# -- 12. The Sockets -------------------------------------------------------------------
H1 "12. The Sockets"
P "Inputs are lettered in red, and outputs in white. You need no cables to play."
Bullet "Drag from one socket to another to patch a cable."
Bullet "Drag a plug to move it. Drop it away from any socket to unplug it."
Bullet "An input takes up to four cables, added together. An output can feed any number of inputs."
Bullet "Right-click a socket to change a cable's colour or unplug it."
P "The two MIDI sockets are only for show: MIDI goes through your DAW, or the devices you choose in the Standalone."
$sockets = @(
    @("KICK, SNARE, DRUM 1, DRUM 2, HATS (red)", "A pulse of 1 V or more strikes the drum. HATS plays the closed one."),
    @("CLOCK (red)", "Moves the sequence on by one step at each pulse of 2.5 V or more, in place of any other clock. The machine still has to be playing."),
    @("RESET (red)", "A pulse of 1 V or more takes every track back to step 1."),
    @("KICK, SNARE, DRUM 1, DRUM 2, HATS (white)", "Each voice on its own, before VOLUME."),
    @("OUTPUT, PHONES", "The whole machine, after VOLUME."),
    @("CLOCK (white)", "A pulse for each sixteenth note."),
    @("RESET (white)", "A pulse when the longest track comes back to its first step.")
)
Table @("Socket", "What it does") $sockets @(170, 262)

# -- 13. MIDI --------------------------------------------------------------------------
H1 "13. MIDI"
P "The drums answer to these notes, on any MIDI channel. Velocity makes no difference."
$notes = @(
    @("Kick", "36", "35"),
    @("Snare", "38", "40"),
    @("Drum 1", "43", "41, 45, 61"),
    @("Drum 2", "48", "47, 50, 60"),
    @("Closed hat", "42", "82"),
    @("Open hat", "46", "44")
)
Table @("Drum", "Note", "Also answers to") $notes @(172, 100, 160)

H2 "Playing Other Instruments"
P "The plugin also sends notes. Each time a drum plays, from the sequence, by hand or by MIDI, it sends the drum's note in the middle column above. If your DAW can take notes from an instrument, you can layer another drum plugin with it, or record the notes. A drum struck through its socket sends none."
P "To choose the channel a drum is sent on, click the drum, then EDIT, REC, then a key from 1 to 16. Default 10. This has no effect on the notes it answers to."

# -- 14. Presets and Saving ------------------------------------------------------------
H1 "14. Presets and Saving"
P "Your DAW project saves everything: the sounds, the cables, the sequence as you left it, all 64 saved sequences and the songs. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this. It does not start or stop the sequence. Save your own work as a preset first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sounds and beat, Save as new, Delete, and Show preset folder."
Bullet "SAVE: saves the present settings as a preset, and asks for a name. This is not the same as SAVE in red under SEQ, which keeps one sequence inside the machine."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "The tempo is used only when the sequence is not following your DAW."
$presets = @(
    @("Thunder And Tweet", "118 BPM", "Heavy kick, low toms and a bird"),
    @("Five Against", "126 BPM", "Tracks of 5, 7 and 3 steps over a steady kick"),
    @("Low Ceiling", "140 BPM", "Long, deep kick, half-time snare and rolling hats"),
    @("Rubber Floor", "124 BPM", "Four to the floor, with a bouncing Drum 1"),
    @("Marching Ants", "110 BPM", "A snare drum march, with rolls"),
    @("Tin Opera", "104 BPM", "Ringing metal over a broken beat"),
    @("Slow Reptile", "82 BPM", "Slow and swung, with late kicks and snares"),
    @("Pocket Jungle", "168 BPM", "Fast, chopped-up drums over a low Drum 1"),
    @("Orbiting", "116 BPM", "Every track with a length or speed of its own"),
    @("Bent Toms", "108 BPM", "Two toms that fall in pitch"),
    @("Broken Lift", "132 BPM", "Hard kick, noise and one long rise"),
    @("Siren Street", "128 BPM", "A siren over four to the floor"),
    @("Woodpecker", "100 BPM", "Short, dry knocks with fast rolls"),
    @("Deep Diver", "72 BPM", "Very low, slow and spacious"),
    @("Fast Train", "152 BPM", "Snare on the off-beats, at speed"),
    @("Glass Marbles", "96 BPM", "Two small bells that come and go by chance")
)
Table @("Preset", "Tempo", "What it is") $presets @(120, 62, 250)

# -- 15. In Omega Rack -----------------------------------------------------------------
H1 "15. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "MIDI clock (EDIT and key 15) follows the rack's tempo, in the Standalone too. With INT it keeps its own TEMPO, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "The notes it sends do not reach the other slots. Use cables for that."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "For example, patch the white CLOCK to another sequencer's clock input to keep the two in step. Or patch the white SNARE to an instrument with an audio input, to put the snare through its filter."
P "See the Omega Rack manual for everything else."

# -- 16. Automation Reference ----------------------------------------------------------
H1 "16. Automation Reference"
P "Your DAW can automate these. The ranges and defaults are in the chapters above."
Bullet "Kick Pitch, Kick Drive, Kick Decay and Kick Level. Snare Tone, Snare Noise, Snare Noise Decay and Snare Level."
Bullet "For Drum 1 and Drum 2: FM Pitch, FM Depth, FM Wave, Decay, Pitch, Sweep, Shape and Level, for example Drum 1 Sweep."
Bullet "Hats Pitch, Hats Filter, Hats Decay, Hats Level and Open Hat Length."
Bullet "Volume and Tempo."
Bullet "Sequence (1 to 64): a change waits until the longest track comes round. Song (Off, or 1 to 16)."
Bullet "Play / Stop, Drop Out, Sync To Host, Record, Live Roll, Live Chance and Live Mode."
Bullet "Selected Drum, Page, and a Mute for each drum."
Bullet "The first cable of each input, for example KICK IN cable."
P "The steps, and the length and feel of each track, cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
