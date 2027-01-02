$ErrorActionPreference = "Stop"
# Builds "Omega TD-3-MO User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/td3mo/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).td3mo.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.td3mo -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Modified Bass Line Synthesizer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a bass line synthesizer with a sequencer in it, after the famous little silver box of 1981. It has one oscillator and one filter, and its knobs work on one another while a pattern goes round."
P "This is the version with more on it: a second oscillator an octave below, its own knobs for ordinary and accented notes, longer slides, overdrive, and thirteen sockets."
P "Its sequencer is unusual. You write the notes first and their timing afterwards, as two separate lists. It takes a few minutes to learn, and often gives you something you did not plan. This manual goes through it with an example."
P "The sound is worked out from the circuit of 1981. The patterns and sounds it comes with are our own."

Pic "The front panel." "td3mo.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A bass line plays, in time with your song. In the Standalone, click START / STOP instead."
Bullet "Turn CUTOFF, RESONANCE and ENVELOPE slowly while it plays."
Bullet "Turn ACCENT up and listen to the notes that stand out."
Bullet "Click the red SUB OSC button. A second, deeper note joins in."
Bullet "Click the white keys, 1 to 8, for other patterns. The keys marked A and B at the right, also called ACCENT and SLIDE, choose the other eight."
Bullet "Try the presets: click the > arrow at the top of the window. They change the sound and choose a pattern, and never change what you have written."
Bullet "When you want to write a pattern, go to Writing a Pattern. For a quick one, choose an empty pattern, turn MODE to PATTERN WRITE and click the word RAND."

H2 "One Mouse Instead of Two Hands"
P "You never have to hold one key and press another. Click the two in turn."
$table1 = @(
    @("Hold FUNCTION and press a key", "Click FUNCTION, so that NORMAL MODE blinks, then the key"),
    @("Hold PITCH MODE and press a key, to move a pattern", "Click PITCH MODE, then the key"),
    @("Press ACCENT, SLIDE, UP or DOWN together with a note", "Click the note, then the mark. It goes on the note you have just written"),
    @("Hold one pattern key and press another, for several in a row", "Click the first, then right-click the last"),
    @("Press CLEAR and START / STOP together", "Click the word RAND between them"),
    @("Press BACK and WRITE / NEXT together", "Click the word SYNC between them")
)
Table @("With two hands", "With one mouse") $table1 @(182, 250)

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Top: the thirteen sockets, inputs at the left and in the middle, outputs at the right."
Bullet "First row of knobs: the six for the basic sound, and at the right SOFT ATTACK, the two DECAY knobs for the filter, FILTER TRACKING and OVERDRIVE."
Bullet "Second row: SUB OSC and its LEVEL, TEMPO, WAVE, the TRACK and PATTERN GROUP selector, MODE, SLIDE TIME, the two SWEEP switches, FILTER FM, VOLUME, MUFFLER and the ACCENT button."
Bullet "Foot: a keyboard of thirteen keys, with the control keys on both sides of it. Most keys have several jobs, printed above and below them."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Selectors: turn them, or click the word or number you want."
Bullet "Keys: click. The lights show where you are. NORMAL MODE is lit when you are not writing anything."
P "The CH key does nothing here. The face is only there to cheer you up."

# -- 5. The Sound ----------------------------------------------------------------------
H1 "5. The Sound"
P "Unless it says otherwise, a knob goes from 0 to 100%."

H2 "The Oscillators"
$table2 = @(
    @("WAVE", "Saw (up) is bright and full, square (down) is hollow. OFF, the middle, leaves only the sub oscillator", "Saw"),
    @("TUNE", "Tunes it, up to 12 semitones down or up", "0"),
    @("SUB OSC", "The red button. Adds a square one octave below", "Off"),
    @("LEVEL", "How loud the sub oscillator is: LOW, MID or HIGH", "MID"),
    @("SLIDE TIME", "How long a slide takes. At 0% it is as quick as on the machine of 1981, and at 100% six times as slow", "0%")
)
Table @("Control", "What it does", "Default") $table2 @(90, 282, 60)

H2 "The Filter"
$table3 = @(
    @("CUTOFF", "How bright the sound is", "35%"),
    @("RESONANCE", "Makes the edge of the filter ring, for the squelch", "60%"),
    @("ENVELOPE", "How far each note opens the filter", "50%"),
    @("DECAY NORMAL", "How long the filter takes to close after an ordinary note, from 0.03 to 3 seconds", "55%"),
    @("DECAY ACCENT", "The same, after an accented note", "41%"),
    @("FILTER TRACKING", "Higher notes open the filter further", "0%"),
    @("FILTER FM", "The sound shakes its own filter, for a rough, torn edge", "0%"),
    @("OVERDRIVE", "Drives the filter harder, for a thicker, dirtier sound", "0%")
)
Table @("Control", "What it does", "Default") $table3 @(90, 282, 60)

H2 "The Volume"
$table4 = @(
    @("DECAY", "The knob in the first group. How long a note takes to die away, from a click to over three seconds", "40%"),
    @("SOFT ATTACK", "Ordinary notes begin more slowly. Accented notes always start at once", "0%"),
    @("VOLUME", "How loud it is. High settings add a little distortion", "70%"),
    @("MUFFLER", "Takes the edge off the whole sound: 0 off, 1 soft, 2 softer and darker", "0")
)
Table @("Control", "What it does", "Default") $table4 @(90, 282, 60)

H2 "Accents"
$table5 = @(
    @("ACCENT, the knob", "How much the accented notes stand out", "60%"),
    @("ACCENT, the red button", "Every step has an accent", "Off"),
    @("SWEEP SPEED", "How fast the filter opens and closes again with a row of accents: SLOW, NORM or FAST", "NORM"),
    @("ACCENT SWEEP", "2 is as on the machine of 1981. 1 makes RESONANCE ring harder, until it whistles. 0 stops accents from opening the filter further", "2")
)
Table @("Control", "What it does", "Default") $table5 @(90, 282, 60)
P "The lights under SOFT ATTACK, NORMAL and ACCENT show the gate and the filter opening for an ordinary and for an accented note."

H2 "How They Work Together"
Bullet "ENVELOPE also lowers where the filter settles. Turn it up and each note opens wider, but the sound gets darker between the peaks. Turn CUTOFF up a little to make up for it."
Bullet "An accent is more than a louder note. It also opens the filter further. RESONANCE shapes this: the higher it is, the more slowly the filter opens, so it goes from a click to a round wow."
Bullet "Accents add up. Some of one is still left when the next arrives, so several close together climb, each brighter than the last. SWEEP SPEED at SLOW makes the most of this."

# -- 6. Choosing and Playing Patterns --------------------------------------------------
H1 "6. Choosing and Playing Patterns"
P "There are 64 patterns, in four groups of sixteen. A new one has sixteen steps, each a sixteenth note; you can make it shorter, or put it in triplets."
Bullet "Turn MODE to PATTERN PLAY. This is where it starts."
Bullet "Choose the group, I to IV, with the TRACK and PATTERN GROUP selector. Numbers 1 and 2 are group I, 3 and 4 group II, 5 and 6 group III, and 7 is group IV."
Bullet "Click A or B (the ACCENT and SLIDE keys) for the first or second half of the group."
Bullet "Click a white key, 1 to 8. If a pattern is playing, the new one starts when it comes to its end."
P "Group I is full of our patterns, and group II has four in triplets, in 1A to 4A. The rest are empty."

H2 "Several in a Row"
P "Click a white key, then right-click another. All the patterns from the lower number to the higher play one after another, round and round. They have to be in the same half, A or B. A plain click on a white key ends it."

H2 "In Another Key"
P "Click PITCH MODE, then a key of the keyboard. The pattern moves up to that key; the low C, or choosing another pattern, puts it back where it was written."

# -- 7. Writing a Pattern --------------------------------------------------------------
H1 "7. Writing a Pattern"
P "A pattern is two lists:"
Bullet "The notes, in order, each with its octave, accent and slide."
Bullet "The timing: for every step, whether a new note starts, the last one goes on, or there is silence."
P "The machine puts them together as it plays. The first step that says new note plays the first note of the list, the second such step plays the second note, and so on. So you can change the timing and keep the notes, or the other way round. Moving one rest gives the whole line another feel."
P "Whatever you write is kept at once; there is no need to save it. There is no undo, so copy a pattern before you change it a lot (see Length, Copying and Emptying)."

H2 "The Keys for Notes"
P "Turn MODE to PATTERN WRITE, choose a pattern, and click PITCH MODE."
$table6 = @(
    @("The keyboard", "Writes that note and goes to the next. While the pattern stands still, you hear it"),
    @("DOWN, UP", "Moves the note you have just written one octave down or up. Click again to put it back"),
    @("ACCENT", "Accents the note you have just written, or takes the accent off"),
    @("SLIDE", "Makes the note you have just written slide into the next, or not"),
    @("WRITE / NEXT", "Goes to the next note and leaves it as it is"),
    @("BACK", "Goes back one, to write that note again"),
    @("FUNCTION", "Finished: back to NORMAL MODE")
)
Table @("Key", "In PITCH MODE") $table6 @(122, 310)
P "DOWN and UP stay on for the notes after it, as their lights show. To come back to the middle, write the next note and click the same key again."
P "Writing a note again takes away its accent and slide."

H2 "The Keys for Timing"
P "Click TIME MODE. Now each click is one step. The signs over the keys show what they mean."
$table7 = @(
    @("DOWN", "A new note starts"),
    @("UP", "The last note goes on"),
    @("ACCENT", "A rest"),
    @("WRITE / NEXT", "Leaves this step as it is and goes to the next"),
    @("BACK", "Goes back one step")
)
Table @("Key", "In TIME MODE") $table7 @(122, 310)
P "When you have done the last step, it goes back to NORMAL MODE by itself."

H2 "An Example"
P "This is a line of eight steps with four notes: C, D#, G and a high C. The D# is accented and lasts for two steps, and the G slides up into the high C."
Bullet "Stop the pattern: in the Standalone with START / STOP, or stop your DAW."
Bullet "Turn MODE to PATTERN WRITE and the selector to 3 (group II). Click A, then white key 5. This pattern is empty."
Bullet "Make it eight steps long: click FUNCTION, then DOWN (STEP) eight times."
Bullet "The notes: click PITCH MODE, then C, D#, ACCENT, G, SLIDE, and the C at the right end of the keyboard."
Bullet "The timing: click TIME MODE, then the eight keys in this table."
Bullet "Start it: START / STOP in the Standalone, or play in your DAW."
$table8 = @(
    @("1", "DOWN, a new note", "C"),
    @("2", "ACCENT, a rest", "Silence"),
    @("3", "DOWN, a new note", "D#, accented"),
    @("4", "UP, it goes on", "The same D#"),
    @("5", "DOWN, a new note", "G"),
    @("6", "DOWN, a new note", "High C, reached by a slide from the G"),
    @("7", "ACCENT, a rest", "Silence"),
    @("8", "ACCENT, a rest", "Silence")
)
Table @("Step", "Click", "You hear") $table8 @(60, 150, 222)
P "Now click TIME MODE and give the same four notes another timing, for example DOWN, DOWN, ACCENT, DOWN, UP, ACCENT, DOWN, ACCENT. The tune is the same, but the line is new."
P "A slide needs its next note on the very next step, or after steps where the note goes on. A rest in between breaks it."

H2 "Tapping the Timing"
P "You can play the timing instead of writing it. Write the notes first."
Bullet "With MODE at PATTERN WRITE and the pattern playing, click CLEAR. This empties the timing, keeps the notes, and starts a metronome."
Bullet "Click WRITE / NEXT (TAP) in the rhythm you want. Each tap starts the next note of your list. Hold it down for a longer note."
Bullet "Click FUNCTION to end the metronome."

H2 "Length, Copying and Emptying"
P "In PATTERN WRITE, click FUNCTION first; NORMAL MODE blinks. Click it again when you are done."
$table9 = @(
    @("DOWN (STEP)", "Sets the length: click it once for every step the pattern should have, 1 to 16"),
    @("UP (3)", "Triplets, on or off: three steps to a beat in place of four. Twelve steps make one bar"),
    @("DEL, the C# key", "Empties the pattern, and makes it sixteen plain steps again"),
    @("COPY, the G# key", "Copies the pattern"),
    @("PASTE, the A# key", "Pastes the copied pattern over this one")
)
Table @("After FUNCTION", "What it does") $table9 @(150, 282)
P "To copy a pattern: click FUNCTION, then COPY. Click FUNCTION again, choose another pattern, click FUNCTION and then PASTE."
P "CLEAR, while the pattern stands still, empties the notes and the timing too, but keeps the length. While it plays, it empties only the timing."

H2 "A Random Pattern"
P "In PATTERN WRITE, click the word RAND, between CLEAR and START / STOP. It writes a new line over the chosen pattern, at its present length. Click it again until you like one."

# -- 8. Tracks -------------------------------------------------------------------------
H1 "8. Tracks"
P "A track is a list of patterns that play one after another, up to 255 of them, called bars. There are seven. A track can use only the patterns of its own group: tracks 1 and 2 those of group I, 3 and 4 group II, 5 and 6 group III, and 7 group IV. Tracks 1 and 2 come with eight bars each."
P "To play one, turn MODE to TRACK PLAY and the selector to its number. It goes round and round."

H2 "Writing a Track"
Bullet "Turn MODE to TRACK WRITE and the selector to the track."
Bullet "With the machine stopped, click CLEAR (BAR RESET), to begin at the first bar."
Bullet "Choose a pattern, and click WRITE / NEXT. It is now the first bar."
Bullet "Do the same for every bar. You can start the machine and hear each pattern as you choose it."
Bullet "If the track was longer before, mark its end: with the machine playing, click CLEAR, then choose the last pattern and click WRITE / NEXT."
P "To put a pattern in another key, click PITCH MODE and a key before you click WRITE / NEXT. It holds for that bar only."

H2 "Changing a Track"
P "In TRACK WRITE, click FUNCTION, then the number of the bar: 1 to 8 on the white keys, DOWN for 9 and UP for 0. For higher numbers click ACCENT for 100 or SLIDE for 200, and then the rest. Bar 12 is 1, 2."
Bullet "To replace it: click FUNCTION again, choose a pattern and click WRITE / NEXT."
Bullet "DEL takes the bar out."
Bullet "INS puts the chosen pattern in before it. Choose the pattern before you click FUNCTION."
P "While FUNCTION is on, the lamps show the number of the bar: hundreds and tens stay lit, and the last digit flashes. CLEAR then shows the number of the last bar, and BACK the bar with the sign."

H2 "Checking a Track"
Bullet "Turn MODE to TRACK WRITE and click START / STOP. The first bar plays, over and over."
Bullet "Click WRITE / NEXT to go on to the next bar. This changes nothing, and after the last bar you are at the first again."
Bullet "To change the bar you hear, choose another pattern, or another key with PITCH MODE, and click WRITE / NEXT. To use the pattern that is already chosen, click its key again."

H2 "Starting from a Bar, and the Sign"
Bullet "To start somewhere else, stop, turn MODE to TRACK PLAY, click FUNCTION and the number of the bar. Click FUNCTION again and then START / STOP. CLEAR goes back to the first bar. If the machine follows your DAW, the place in the song decides instead."
Bullet "To repeat a part, go to its first bar in TRACK WRITE and click BACK. That puts the sign on it; a track has one, and BACK on the same bar takes it off."
Bullet "While the track plays, click WRITE / NEXT (D.S.). When the bar ends, the track goes back to the sign and on from there."

# -- 9. Playing and Tempo --------------------------------------------------------------
H1 "9. Playing and Tempo"
P "In a DAW, the pattern plays when the DAW plays, at its tempo and its place in the song. START / STOP rests it while the song goes on, and brings it back in time. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
P "In the Standalone, START / STOP starts and stops it, at its own TEMPO: 30 to 300 BPM, default 125. It always opens stopped."

H2 "The SYNC Settings"
P "Click the word SYNC, then a white key. The small words over the first eight white keys show what each one chooses. A few seconds later the keys go back to their usual jobs."
$table10 = @(
    @("1", "INT", "Its own TEMPO. In a DAW it still starts and stops with the song, but from the first step"),
    @("2", "MIDI", "Only MIDI clock moves it on"),
    @("3", "USB", "Follows the DAW, or MIDI clock when that arrives. This is the default"),
    @("4", "TRIG", "Steps only when pulses come in at SYNC IN"),
    @("5", "1PPS", "SYNC IN takes one pulse for each step"),
    @("6, 7, 8", "2PPQ, 24PPQ, 48PPQ", "SYNC IN takes 2, 24 or 48 pulses for each beat. The default is 24")
)
Table @("Key", "Word", "What it does") $table10 @(48, 120, 264)

# -- 10. The Sockets -------------------------------------------------------------------
H1 "10. The Sockets"
P "The inputs:"
Bullet "FILTER IN: sound from another instrument, through this filter. You hear it only while a note plays."
Bullet "FILTER FM IN: sound from another instrument that shakes the filter."
Bullet "FILTER CV IN: opens the filter further, 1 volt for an octave."
Bullet "ACCENT IN: while there is a voltage here, notes are accented."
Bullet "SLIDE IN: while there is a voltage here, every new note is reached by a slide."
Bullet "GATE IN: plays a note for as long as the voltage lasts."
Bullet "CV IN: the pitch, 1 volt for an octave. While a cable is in it, the pattern's own notes are not used."
Bullet "SYNC IN: the pulses that move the pattern on. Set SYNC to TRIG to use them."
P "The outputs:"
Bullet "ACCENT OUT: 5 volts during an accented note."
Bullet "GATE OUT: 5 volts while a note lasts."
Bullet "CV OUT: the pitch, 1 volt for an octave."
Bullet "FILTER OUT: the sound straight after the filter, before the volume. It never falls silent."
Bullet "PHONES: the whole sound."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments: with CV OUT and GATE OUT, a pattern can play another synth."

# -- 11. Playing It from a Keyboard ----------------------------------------------------
H1 "11. Playing It from a Keyboard"
P "Notes on any MIDI channel work. Middle C is C4, note 60. What they do depends on whether a pattern is playing."
Bullet "While it stands still, you play the sound yourself, one note at a time. Play hard, with a velocity of 100 or more, for an accent. Hold one key while you press the next for a slide."
Bullet "While a pattern plays, a key moves the pattern to another key. The C below middle C (C3, note 48) puts it back where it was written. Some DAWs call that note C2, so go by the number."
Bullet "The pitch wheel bends by up to 2 semitones."
P "To play it from your DAW's notes only, click START / STOP so that its light is out."

# -- 12. Presets and Saving ------------------------------------------------------------
H1 "12. Presets and Saving"
P "Your DAW project saves everything: the 64 patterns, the seven tracks, the knobs and the cables. A preset holds the same things, so you can use them in another project."
P "A factory preset changes only the sound and which pattern plays: your patterns and tracks stay. Init, or a preset you saved yourself, replaces everything, so save your work first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "The tempo is used only when it is not following your DAW."
$table11 = @(
    @("Modded Squelch", "125", "The famous sound, with the sub oscillator under it"),
    @("Sub Marine", "125", "Dark, with the sub oscillator loud"),
    @("Slow Motion Slides", "125", "Long slides"),
    @("Overcooked", "125", "A lot of OVERDRIVE, with the MUFFLER on"),
    @("Shaken Filter", "125", "FILTER FM past the middle"),
    @("Rising Accents", "125", "SWEEP SPEED at SLOW and ACCENT full: the accents climb"),
    @("High Ring", "125", "ACCENT SWEEP at 1, for the extra ring"),
    @("Soft Shoes", "125", "The square wave with a soft start"),
    @("Only the Sub", "125", "WAVE at OFF: the sub oscillator alone"),
    @("Keyboard Player", "125", "High notes open the filter more"),
    @("Everything Loud", "125", "Every step accented, with OVERDRIVE"),
    @("Triplet Rubber", "136", "A pattern in triplets, with longer slides")
)
Table @("Preset", "Tempo", "What it is") $table11 @(110, 62, 260)

# -- 13. In Omega Rack -----------------------------------------------------------------
H1 "13. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With SYNC on USB it follows the rack's tempo, in the Standalone too. With INT it keeps its own TEMPO, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 14. Automation Reference ----------------------------------------------------------
H1 "14. Automation Reference"
P "Your DAW can automate these. The ranges and defaults are in the chapters above."
Bullet "The sound: Tune, Cutoff, Resonance, Envelope, Decay, Accent, Volume and Waveform."
Bullet "Soft Attack, Decay Normal, Decay Accent, Filter Tracking, Overdrive, Slide Time and Filter FM."
Bullet "Sub Osc, Sub Osc Level, Accent Sweep Speed, Accent Sweep, Muffler and Accent Every Step."
Bullet "The sequencer: Tempo, Track / Pattern Group, Mode, Pattern, Pattern Chain End, Clock Source, Clock Rate and Start/Stop (press)."
Bullet "The first cable of each input socket."
P "The steps and the bars of the tracks cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
