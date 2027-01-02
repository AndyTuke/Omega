$ErrorActionPreference = "Stop"
# Builds "Omega Volca Sample User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/volcasample/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).volcasample.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.volcasample -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Lo-Fi Sample Drum Machine")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -----------------------------------------------------------------
H1 "1. Introduction"
P "$name is a drum machine that plays samples: short recordings of drums, basses, chords, voices and noises. It has ten parts, a hundred sounds of its own and room for yours, and a sequencer of up to 64 steps that can remember where every knob was on every step."
P "It has the rough sound of an early sampler. Samples play at 31.25 kHz, and nothing smooths them when you change their speed. Slow one down and it gets dull and buzzy; speed one up and it gets harsh. Use that as much as the sounds themselves."
P "Its own hundred sounds are ours, made for this instrument."

Pic "The front panel." "volcasample.jpg"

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
Bullet "Try the presets: click the > arrow at the top of the window. Each has its own sounds, two sequences and a song."
Bullet "Click PART < or PART > to choose a part, and turn SPEED, LENGTH and HI CUT to change its sound."
Bullet "Turn SAMPLE for another sound, or click the display for the list."
Bullet "With STEP MODE lit, click the keys to put the part on steps or take it off."
Bullet "Click REC, turn a knob while the beat plays, and the movement is recorded."
Bullet "Drop a sound file from your computer on one of the keys 1 to 10. That part now plays it."

H2 "One Mouse Instead of Two Hands"
P "On the hardware you often hold one thing down while you press or turn another. With one mouse you never have to. What you would hold stays down by itself here:"
$hands = @(
    @("Hold FUNC and press a button", "Right-click the button. Or click FUNC, which lights, and then the button"),
    @("Hold FUNC and press a key", "Click FUNC, then the key. FUNC goes out by itself after that one use"),
    @("Hold a step and turn a knob", "With STEP MODE lit, right-click the step. It stays held, and the knobs set that step alone. Right-click it again to let go"),
    @("Hold a place in a song and turn SAMPLE", "With the song chosen and STEP MODE lit, right-click the place, and SAMPLE chooses its sequence. Right-click it again to let go"),
    @("Hold MEMORY and press a key", "Click MEMORY, then the key of the sequence or song"),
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
Bullet "Top left: the ANALOGUE ISOLATOR, with BASS and TREBLE. Below it is the display."
Bullet "Middle: twelve knobs for the chosen part, in three rows. They belong to the sample, its pitch and its loudness."
Bullet "Right: TEMPO, SWING, REVERB MIX and VOLUME, and eight buttons below them."
Bullet "Foot: sixteen keys. The small lights under them are about the chosen part, as the lettering beside them says."
P "The power button, the DC 9V and USB connectors and the MIDI IN socket are only for show."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "The display shows a knob's value as you turn it: 0 to 127, or -63 to 63 for one with a middle. The status bar shows the same as a percentage."

H2 "FUNC"
P "Many buttons and keys have a second job, printed under them. Click FUNC, and it lights; the next button or key you click does its second job, and FUNC goes out."
P "For the buttons there is a short cut: right-click the button, or click it with Shift held. The keys always need FUNC, because a right-click on a key holds its step (see Steps with Their Own Settings)."
$func = @(
    @("PART <", "REVERSE: the part plays backwards"),
    @("PART >", "REVERB: the part goes through the reverb"),
    @("MUTE", "SOLO: the part of the key you click next, alone"),
    @("MEMORY", "WRITE: copies the sequence or song"),
    @("STEP MODE", "STEP JUMP: a key makes the sequence jump to that step"),
    @("Play", "ACTIVE STEP: the keys leave steps out"),
    @("REC", "STEP REC: writes one step after another"),
    @("Keys 1 to 10", "Choose a part without playing it"),
    @("Key 11", "LOOP, on or off, for the chosen part"),
    @("Key 12", "MOTION SEQ, on or off, for the chosen part"),
    @("Key 13", "MOTION SEQ CLEAR: forgets the chosen part's recorded knobs"),
    @("Key 14", "CLEAR ACT.STEP: brings back every step left out"),
    @("Key 15", "CLEAR PART: the chosen part's steps and recorded knobs"),
    @("Key 16", "CLEAR ALL: every part's steps and recorded knobs")
)
Table @("After FUNC", "What it does") $func @(110, 322)

H2 "Separate Outputs"
P "In a DAW, each of the ten parts can have a stereo output of its own, so that you can mix it and give it effects by itself. The OUTPUTS button is in the bar above the panel, left of the preset name. Click it to change between two settings:"
Bullet "OUTPUTS: MIX: everything plays in the main stereo output. This is the default."
Bullet "OUTPUTS: SEPARATE: every sound whose own output is switched on in the DAW leaves the mix and plays there instead, as loud as it was in the mix and with the same pan."
P "Switch on or add the plugin's extra outputs in the way your DAW does it. With the VST3, a sound whose output is off in the DAW stays in the mix. With the CLAP, all the outputs are always on, so at SEPARATE every sound leaves the mix."
P "Any effect on the whole mix, such as a distortion or a filter, is not heard in the separate outputs. Any reverb or send effect stays in the main output."
P "Your project remembers the setting, and presets do not change it. Projects made before this button was there open at MIX."
P "The button is not in the Standalone or in Omega Rack. The rack has OWN OUT for each of its channels instead."

# -- 5. The Parts ----------------------------------------------------------------------
H1 "5. The Parts"
P "There are ten parts, and up to eight can sound at once. If a ninth starts, the one that has played longest gives way. Parts 9 and 10 cut each other off, as the line marked ALT shows, so they suit a closed and an open hi-hat."
P "PART < and PART > choose the part that the knobs and steps are for. A light under the keys shows it. FUNC and a key from 1 to 10 does the same."

H2 "Sample"
Bullet "SAMPLE: which of the hundred sounds the part plays. The display shows its number, and the status bar its name."
Bullet "START POINT: skips the beginning of the sample. 0 to 90%, default 0%."
Bullet "LENGTH: how much of the sample plays. Short lengths make clicks and stutters. 1 to 100%, default 100%."
Bullet "HI CUT: takes away the high part of the sound. Fully right, it does nothing. 0 to 100%, default 100%."

H2 "Pitch"
Bullet "SPEED: plays the sample faster and higher, or slower and lower. -48 to +48 semitones, default 0."
Bullet "EG INT: how far an envelope moves the pitch, up or down, up to 48 semitones. -100 to +100%, default 0%."
Bullet "ATTACK: how long the pitch takes to get there. 0 to 100%, from at once to 3 seconds. Default 0%."
Bullet "DECAY: how long it takes to come back. 0 to 100%, from 12 milliseconds to 10 seconds. Default 50%."

H2 "Amp"
Bullet "LEVEL: 0 to 100%, default 100%."
Bullet "PAN: left to right. -100 to +100%, default 0%."
Bullet "ATTACK: how long the sound takes to fade in. 0 to 100%, from at once to 3 seconds. Default 0%."
Bullet "DECAY: how long it takes to fade out. 0 to 100%, from 12 milliseconds to 10 seconds. Fully right, the default, it does not fade, and the sample plays to its end."

H2 "Reverse, Loop and Reverb"
Bullet "REVERSE: right-click PART <. Default off."
Bullet "LOOP: click FUNC, then key 11. The sample goes round and round. It stops when the sequence stops, or fades out if you turn AMP DECAY down. Default off."
Bullet "REVERB: right-click PART >. The part goes through the reverb. Default off."
P "The status bar shows whether each is on."

H2 "The Whole Sound"
Bullet "REVERB MIX: how much reverb the parts sent to it have. To the left there is none, in the middle both are at full level, and to the right you hear only the reverb. It does nothing to the other parts. 0 to 100%, default 40%."
Bullet "BASS and TREBLE: an isolator, as on a DJ mixer. All the way down takes that end of the sound right out; all the way up makes it 6 dB louder. -100 to +100%, default 0% (no change)."
Bullet "VOLUME: 0 to 100%, default 50%. High settings add some distortion."

# -- 6. The Sounds ---------------------------------------------------------------------
H1 "6. The Sounds"
P "Click the display for the list, in groups of ten. The mouse wheel over the display steps through them."
$sounds = @(
    @("1 to 12", "Kicks", "Punch, Deep, Boom, Tight, Hard, House, Old Box, Acoustic, Room, Knock, Crush, Sub"),
    @("13 to 22", "Snares", "Crack, Fat, Snappy, Box, Brush, Dirty, Piccolo, Gate, Rattle, Noise"),
    @("23 to 28", "Claps and rims", "Clap, Clap Big, Clap Dry, Rim, Side Stick, Finger Snap"),
    @("29 to 40", "Hi-hats", "Closed, Tight, Box Closed, Crisp, Foot, Trash, Open, Box Open, Half Open, Sizzle, Dark Open, Long"),
    @("41 to 46", "Toms", "Low, Mid, High, Synth Low, Synth High, Noise"),
    @("47 to 58", "Percussion", "Conga Open, Conga Slap, Conga Low, Bongo, Wood Block, Claves, Cowbell, Shaker, Tambourine, Triangle, Agogo, Maracas"),
    @("59 to 64", "Cymbals", "Crash, Ride, Ride Bell, Splash, China, Crash Reversed"),
    @("65 to 70", "Basses", "Saw, Square, Sub, Pluck, Acid, Organ"),
    @("71 to 78", "Stabs and chords", "Stab Minor, Stab Major, Stab Seventh, Stab Rave, Organ Chord, Dub Chord, Pad Fifth, Hoover"),
    @("79 to 84", "Keys", "Electric Piano, Bell, Glass, Pluck, Marimba, Kalimba"),
    @("85 to 90", "Voices", "Ah, Ooh, Yeah, Hey, Low, Huh"),
    @("91 to 100", "Effects", "Zap, Laser, Siren, Blip, Riser, Fall, Scratch, Noise Burst, Vinyl, Robot")
)
Table @("Numbers", "Kind", "Sounds") $sounds @(62, 90, 280)
P "The basses, keys and stabs are on the note C, all but Dub Chord, which is on G, so they fit together. Move them to other notes with SPEED, one semitone at a time."

H2 "Loading Your Own"
P "There are three ways:"
Bullet "Drop a sound file on a key from 1 to 10. It goes to that part."
Bullet "Drop it anywhere else on the panel. It goes to the chosen part. If you drop several, the others go to the parts after it."
Bullet "Click the display, or right-click SAMPLE, and choose Load a sound file into place, which is followed by the number."
P "Your sound takes the place of the one the part was using, among the hundred. Every other part and sequence that uses that number plays your sound too. To avoid that, choose a number you do not need first."
Bullet "It reads WAV, AIFF, FLAC, MP3 and Ogg files, up to 65 seconds long."
Bullet "Stereo files become mono, and the sound is brought down to the machine's own rate."
Bullet "All your sounds together can take up to 4 MB. If one does not fit, the display shows Err and the status bar says why."
Bullet "They are saved inside your project and your presets, so you do not need to keep the files."
P "To go back, click the display and choose Put the original sound back there."

# -- 7. Sequences ----------------------------------------------------------------------
H1 "7. Sequences"
P "There are ten sequences of 1 to 64 steps, each a sixteenth note. A new one has sixteen. Every sequence has its own ten sounds, with their knobs, as well as its steps. Whatever you change is kept at once; there is no need to save it."

H2 "Choosing and Copying"
Bullet "To choose: click MEMORY, then a key from 1 to 10. While one plays, the new one starts when it comes to its end."
Bullet "To copy: right-click MEMORY (WRITE), then the key to copy to. It replaces what was there, and you go on in the copy."
P "A new instrument has a plain beat in sequence 1. The others are empty."

H2 "Writing Steps"
P "Click STEP MODE so that it lights; the display shows StEP. The sixteen keys are now the steps of the chosen part, a page of sixteen at a time. Click a key to switch its step on or off. The step now playing shows against the others."

H2 "Recording"
P "Click REC while the sequence plays. With STEP MODE dark, keys 1 to 10 play the parts, and what you play goes on the nearest step. You can play by MIDI too. New hits are added to what is there. Click REC again when you are done."

H2 "Longer Sequences"
P "The keys under the sixteen are for sequences longer than one page. The original machine has sixteen steps; this one has up to 64, and recorded knob movements reach all of them."
Bullet "LENGTH: click it, go to a page with < and >, then click the key of the last step. The display shows L. and the number of steps."
Bullet "DOUBLE: right-click LENGTH. The sequence is now twice as long, and the second half starts as a copy of the first, movements included. Good for a variation. It does nothing over 64 steps."
Bullet "< and >: choose the page, steps 1 to 16, 17 to 32, 33 to 48 or 49 to 64. The light under its number shows it. The page that is playing blinks."
Bullet "Right-click < or >: the page follows the step that is playing. Right-click again, or click an arrow, to stay on one page."

H2 "Step Recording"
P "With the sequence stopped, right-click REC (STEP REC). The display shows r. and the number of the step."
Bullet "Keys 1 to 10: put that part on this step, and go to the next."
Bullet "PART >: goes to the next step and leaves this one as it is. PART <: goes back."
Bullet "REC: takes the chosen part off this step, and goes to the next."
Bullet "FUNC: ends."

H2 "Leaving Steps Out"
P "Right-click play (ACTIVE STEP). The keys show which steps play, and a click leaves one out. The sequence closes over the gap and gets shorter, so with two steps left out it is fourteen long. Right-click play again when you are done."
P "FUNC and key 14 bring every step back."

H2 "Jumping"
P "Right-click STEP MODE (STEP JUMP), then click keys while the sequence plays. It jumps to that step and goes on from there. Right-click STEP MODE again when you are done."

H2 "Mute and Solo"
Bullet "MUTE: click it, then keys 1 to 10. A lit key is heard, and a dark one is silent. Key 16 lets them all back in. Click MUTE again when you are done."
Bullet "SOLO: right-click MUTE, then the key of the part to hear alone. This mutes the others; use MUTE and key 16 to bring them back."
P "A muted part is silent however you play it."

# -- 8. Knobs That Move ----------------------------------------------------------------
H1 "8. Knobs That Move"
P "The sequence can remember eleven of the twelve knobs, all but SAMPLE, for every part and every step. This is called motion."

H2 "Recording Movements"
Bullet "Choose a part, click REC and let the sequence play."
Bullet "Turn a knob. Its movement is written down for once round the sequence, from where you began."
Bullet "Listen, and do the same with another knob if you like."
Bullet "Click REC again so that nothing more is recorded."
P "LEVEL, PAN and SPEED move smoothly. The others change from step to step."

H2 "Steps with Their Own Settings"
P "With STEP MODE lit, right-click a step. The display shows St. and its number, and the knobs are now for that step alone. Turn any of them, then right-click the step again to let it go. Use SPEED in this way to write a bass line."

H2 "Switching Off and Clearing"
Bullet "MOTION SEQ ON/OFF: click FUNC, then key 12, for the chosen part. With it off, the knobs stay where you set them, and the movements are kept for later. Default on."
Bullet "MOTION SEQ CLEAR: click FUNC, then key 13, to forget the part's movements. The light under key 13 shows that there are some."
P "There is no undo. Copy the sequence with WRITE before you try something drastic."

# -- 9. Songs --------------------------------------------------------------------------
H1 "9. Songs"
P "A song plays up to sixteen sequences one after another, and then begins again. There are six."
Bullet "To play one: click MEMORY, then a key from 11 to 16. The display shows SonG. To go back to sequences, click MEMORY and a key from 1 to 10."
Bullet "To put one together: choose the song, with STEP MODE lit. The keys are now its sixteen places. Click one to fill it or empty it. It gets the sequence you had last."
Bullet "To pick another sequence for a place: right-click its key, turn SAMPLE, then right-click it again."
Bullet "To copy a song: while it is chosen, right-click MEMORY, then a key from 11 to 16."
P "Empty places are skipped. While a song plays, the knobs do not follow it, and nothing is recorded. To change a sound, choose its sequence."
P "Every factory preset has a song in place 1 (key 11)."

# -- 10. Playing and Tempo -------------------------------------------------------------
H1 "10. Playing and Tempo"
H2 "In a DAW"
P "The sequence plays when the DAW plays, at its tempo and its place in the song. Click play to rest it while the song goes on, and again to bring it back in time."
P "To use the machine's own TEMPO instead, click the display and untick Follow the DAW's tempo. It then still starts and stops with the DAW, but always from the first step."

H2 "In the Standalone"
P "Play starts the sequence from its first step, at its own TEMPO, and stops it. It always opens stopped."

H2 "Tempo and Swing"
Bullet "TEMPO: 10 to 600 BPM, default 120. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
Bullet "SWING: to the right, every second step comes late; to the left, early. By up to half a step. -100 to +100%, default 0%."
P "If MIDI clock arrives, the sequence follows it instead of the DAW or TEMPO."

H2 "What the Display Says"
P "Seven bars make rough letters, so here is what they mean:"
$display = @(
    @("StEP; LIUE", "The keys are steps; the keys play the parts"),
    @("LoAd; SAUE", "Waiting for a key, after MEMORY; after WRITE"),
    @("Sq. or SG., and a number", "The sequence or song you have chosen"),
    @("SonG", "A song is chosen"),
    @("nnut; SoLo", "MUTE; SOLO"),
    @("Act; JunP", "ACTIVE STEP; STEP JUMP"),
    @("L. and a number", "The sequence's length, in steps"),
    @("St. and a number", "The knobs are for this step alone"),
    @("r. and a number", "Step recording, at this step"),
    @("CLr", "Cleared"),
    @("Err", "Your sound could not be loaded")
)
Table @("Display", "Meaning") $display @(140, 292)

# -- 11. The Sockets -------------------------------------------------------------------
H1 "11. The Sockets"
Bullet "SYNC IN: a pulse moves the sequence on, in place of any other clock. The machine still has to be playing."
Bullet "SYNC OUT: gives pulses while the sequence plays, to keep another instrument in step. They are always even, without the swing."
Bullet "PHONES: the whole sound, in mono."
P "Both SYNC sockets use one pulse for every second step. If the other instrument needs a pulse for every step, click the display and choose it under SYNC sockets."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments."

# -- 12. MIDI --------------------------------------------------------------------------
H1 "12. MIDI"
P "Ten notes play the ten parts, on any MIDI channel. The first is C2 when middle C is C4; some DAWs call it C1, so go by the number."
$notes = @(
    @("1", "36 (C2)", "6", "41 (F2)"),
    @("2", "37 (C#2)", "7", "42 (F#2)"),
    @("3", "38 (D2)", "8", "43 (G2)"),
    @("4", "39 (D#2)", "9", "44 (G#2)"),
    @("5", "40 (E2)", "10", "45 (A2)")
)
Table @("Part", "Note", "Part", "Note") $notes @(72, 144, 72, 144)
Bullet "Any other note plays a part too, if it comes on MIDI channels 2 to 10: channel 2 plays part 2, and so on. On other channels it does nothing."
Bullet "Velocity makes no difference. Use LEVEL, on single steps if you like. A sound always plays to its end, however short the note."

# -- 13. Presets and Saving ------------------------------------------------------------
H1 "13. Presets and Saving"
P "Your DAW project saves everything: the ten sequences with their sounds and movements, the songs, the mutes and your own samples. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, except that the factory presets and Init leave your own samples where they are. If a factory preset uses a number that holds your sample, it plays yours. A preset you saved brings back its own samples, and takes away any others. Loading does not start or stop the sequence. Save your own work as a preset first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sounds and beat, Save as new, Delete, and Show preset folder."
Bullet "SAVE: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "Each has a sequence 1, a variation in sequence 2, and a song of the two. The tempo is used only when the sequence is not following your DAW."
$presets = @(
    @("Basement Tape", "92 BPM", "Dusty, swung drums with an electric piano and vinyl noise"),
    @("Warehouse Door", "126 BPM", "Four to the floor, with a rave stab"),
    @("Tape Dust", "82 BPM", "Slow, soft and slowed down, with a seventh chord"),
    @("Steel Yard", "134 BPM", "Hard kick and slowed-down metal"),
    @("Paper Lanterns", "98 BPM", "Kalimba and marimba over a light beat"),
    @("Half Speed", "140 BPM", "Half-time, with hats and bells played two octaves down"),
    @("Quick Feet", "168 BPM", "Fast, broken drums and a dark bass"),
    @("Night Bus", "132 BPM", "Shuffling beat with a dub chord and a reversed voice"),
    @("Box Of Toys", "112 BPM", "Small percussion, congas and an organ"),
    @("Iron Lung", "88 BPM", "Heavy and slow, with reversed noise that breathes"),
    @("Seven Steps", "118 BPM", "Fourteen steps, with a plucked tune"),
    @("Chopped Choir", "122 BPM", "One voice cut into a melody with START POINT and SPEED"),
    @("Water Clock", "74 BPM", "Slow drips of wood and blips, with a bell"),
    @("Shaken Loose", "104 BPM", "Tambourine, bongos and a plucked bass, with scratches"),
    @("Acid Rain", "128 BPM", "A bass line with HI CUT moving on every note"),
    @("Broken Radio", "108 BPM", "Robot voices, lasers and static")
)
Table @("Preset", "Tempo", "What it is") $presets @(110, 62, 260)

# -- 14. In Omega Rack -----------------------------------------------------------------
H1 "14. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "Follow the DAW's tempo, in the menu behind the display, means the rack's tempo, in the Standalone too. With it off, the machine keeps its own TEMPO, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot, and only notes 36 to 45 play its parts. With the slot at All, other notes on channels 2 to 10 play a part as well, as described in MIDI."
Bullet "It plays in stereo through its slot's mixer channel."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 15. Automation Reference ----------------------------------------------------------
H1 "15. Automation Reference"
P "Your DAW can automate these. The ranges and defaults are in the chapters above."
Bullet "Isolator Bass, Isolator Treble, Tempo, Swing, Reverb Mix and Volume."
Bullet "Sequence (1 to 10): a change waits for the end of the one now playing. Song (Off, or 1 to 6)."
Bullet "Play / Stop, Sync To Host, Record, Step Mode, Selected Part and Sync Pulse Every (Step or 2 Steps)."
Bullet "For each part n from 1 to 10: Part n Sample, Start Point, Length, Hi Cut, Speed, Pitch EG Int, Pitch Attack, Pitch Decay, Level, Pan, Amp Attack, Amp Decay, Loop, Reverse, Reverb, Motion Sequence and Mute. These are the settings of the sequence shown on the panel."
Bullet "The first cable of SYNC IN."
P "The steps and the recorded movements cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
