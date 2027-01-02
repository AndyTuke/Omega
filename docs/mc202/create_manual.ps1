$ErrorActionPreference = "Stop"
# Builds "Omega MC-202 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/mc202/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).mc202.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.mc202 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("MicroComposer Synthesizer and Sequencer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a synthesizer that plays one note at a time, with a sequencer in it that plays two tunes at once. It follows the little grey machine of 1983. One oscillator, a sub oscillator under it and a filter that rings make its basses and leads."
P "You do not write on a grid of sixteen steps. You give it a list of notes, and say for each one how long it is and how long it sounds. So a tune can be of any length, with any rhythm, triplets included. You can also play it in from a keyboard, or tap its rhythm."
P "The sequencer has two channels. One plays the synthesizer you see. The other plays any other instrument you like."
P "The sound is worked out from the circuit of the original. The tune and the sounds it comes with are our own."

Pic "The front panel." "mc202.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A two-bar riff plays, in time with your song. In the Standalone, click START instead."
Bullet "Move FREQ and RES in the VCF group while it plays, then ENV beside them."
Bullet "Turn ACCENT up and listen to the notes that stand out."
Bullet "Move the small switch next to SUB OSC, for a deeper or a thinner sound underneath."
Bullet "Try the presets: click the > arrow at the top of the window. They change the sound and leave the notes alone."
Bullet "Click some of the white and black keys, or play your MIDI keyboard. Your note takes over from the riff until you let go."
Bullet "When you want to write something of your own, go to Writing a Tune, Step by Step."
P "If nothing plays with your DAW, click START once. From then on it starts and stops with the song."

H2 "One Mouse Instead of Two Hands"
P "SHIFT stays on after you click it, and its key lights up. The next key then does what is printed in the white box over it, and SHIFT goes off again, except where this manual says it stays on. There is a shorter way too: right-click a key. That is the same as SHIFT and that key."
$table1 = @(
    @("Hold SHIFT and press a key", "Click SHIFT, then the key. Or right-click the key"),
    @("Hold SHIFT and press several keys", "Click SHIFT once, then the keys"),
    @("Let go of SHIFT", "Click it again, if you did not mean to use it")
)
Table @("With two hands", "With one mouse") $table1 @(182, 250)

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Top: the sockets."
Bullet "Middle: the sliders and switches that make the sound, from LFO to ENV."
Bullet "Under them: TUNE, PORTAMENTO, TEMPO, the display, ACCENT and VOLUME."
Bullet "Foot: the blue keys that work the sequencer, and a small keyboard. SHIFT, CONT / STOP and START are at the left."

H2 "Using the Controls"
Bullet "Sliders and knobs: drag, or use the mouse wheel. Double-click to go back to the default."
Bullet "Small switches: click where you want them, or drag."
Bullet "Keys: click. A note sounds for as long as you hold the mouse button."

H2 "The Display"
P "The marks at the left side show which of the four modes you are in: PLAY, PITCH, STEP or GATE. At the right side, CYCLE means that the tune goes round and round, and PORTA and ACC show that the note has a slide or an accent. The first figure is the channel, 1 or 2."
$table2 = @(
    @("PLAY", "1- 2", "Channel 1, bar 2"),
    @("PITCH", "1-3C-", "Channel 1, and the note you have just written: the C in octave 3, which is middle C. A short bar at the top of the last place means sharp, and at the bottom flat"),
    @("STEP", "12 24", "Channel 1, gate key 2, and a note 24 long"),
    @("GATE", "1- 12", "Channel 1, and a note that sounds for 12")
)
Table @("Mode", "For example", "What it means") $table2 @(72, 110, 250)
P "Times are counted in small parts, 48 to a beat."

H2 "Only for Show"
P "The POWER switch, the DC INPUT, CAL and the two TAPE MEMORY sockets do nothing, and the BATT mark never comes on. Your project keeps the notes, so there is no cassette and no battery."

# -- 5. The Sound ----------------------------------------------------------------------
H1 "5. The Sound"
P "Unless it says otherwise, a slider or knob goes from 0 to 100%."

H2 "The Oscillator"
$table3 = @(
    @("LFO RATE", "Speed of the slow wave that can move the pitch, the pulse width and the filter: from one in eight seconds to 26 a second. The lamp shows it", "60%"),
    @("LFO DELAY", "After each new note, the LFO waits before it moves the pitch or the filter: up to about a second. It does not hold back the pulse width", "0%"),
    @("VCO MOD", "Vibrato: how far the LFO moves the pitch, up to five and a half semitones", "0%"),
    @("RANGE", "The octave: 16', 8', 4' or 2'. 8' is as written, and 16' an octave lower", "8'"),
    @("PULSE WIDTH", "How thin and nasal the pulse wave gets", "0%"),
    @("The switch beside it", "What moves the pulse width: the LFO, nothing but the slider (MAN), or the envelope (ENV)", "MAN"),
    @("TUNE", "Tunes it, up to a semitone down or up", "0"),
    @("PORTAMENTO", "How long a slide takes, up to about half a second. Only notes marked PORTA slide", "35%")
)
Table @("Control", "What it does", "Default") $table3 @(110, 262, 60)
P "With the switch at LFO or ENV, the PULSE WIDTH slider sets how far it moves. At 0% it is a plain square wave all the time. PULSE WIDTH changes only the pulse wave, so bring that up in the SOURCE MIXER."

H2 "The Source Mixer"
$table4 = @(
    @("The pulse slider", "Level of the pulse wave, hollow or nasal", "0%"),
    @("The saw slider", "Level of the sawtooth, bright and full", "100%"),
    @("SUB OSC", "Level of the deeper wave underneath", "50%"),
    @("The switch beside it", "The sub oscillator: a square one octave down, a square two octaves down, or a narrow pulse two octaves down, which is thinner", "1 octave down")
)
Table @("Control", "What it does", "Default") $table4 @(110, 262, 60)

H2 "The Filter"
$table5 = @(
    @("FREQ", "How bright the sound is, from 10 Hz to 20 kHz", "300 Hz"),
    @("RES", "Makes the edge of the filter ring. From about three quarters up it whistles by itself", "35%"),
    @("ENV", "How far the envelope opens the filter for each note, up to about nine octaves", "40%"),
    @("MOD", "How far the LFO moves the filter", "0%"),
    @("KYBD", "Higher notes open the filter further. At 100% it follows the notes exactly, so its whistle plays in tune", "30%")
)
Table @("Control", "What it does", "Default") $table5 @(110, 262, 60)

H2 "Loudness and the Envelope"
$table6 = @(
    @("VCA", "ENV: the envelope shapes the loudness. GATE: the sound is simply on for as long as the note is", "ENV"),
    @("A, attack", "How slowly a note starts, up to about a second and a half", "0%"),
    @("D, decay", "How slowly it falls to the level of S, up to about twenty seconds", "50%"),
    @("S, sustain", "The level it stays at while the note lasts", "60%"),
    @("R, release", "How slowly it dies away after the note, up to about twenty seconds", "25%"),
    @("ACCENT", "How much the notes marked ACC stand out", "30%"),
    @("VOLUME", "How loud it is", "78%")
)
Table @("Control", "What it does", "Default") $table6 @(110, 262, 60)
P "The same envelope works the filter, the loudness and, if you want, the pulse width."
P "An accent makes a note louder. It can open the filter further as well: click SHIFT, then the black key under ACCENT. The display shows A for loudness only, and FA for filter and loudness. Do it again to change back. With VCA at GATE an accent cannot make a note louder, so there you need FA to hear it."

H2 "Three Sounds to Start From"
P "Load Init from the preset list before each of these, if your notes are safe. Init also brings back the first riff. To keep your notes, choose the preset First Light instead."
Bullet "Round bass: RANGE at 16', SUB OSC high, FREQ at about 120 Hz, D a little under the middle and S low."
Bullet "Squelch: RES at about 85%, ENV at a little over half, S at 0 and ACCENT high."
Bullet "Whistle: all three mixer sliders almost down, RES and KYBD at 100%, ENV at 0 and S at 100%. The filter itself plays the tune."

# -- 6. How the Sequencer Works --------------------------------------------------------
H1 "6. How the Sequencer Works"
P "Every note in the list has five things:"
Bullet "Its pitch."
Bullet "Its step: how long it is until the next note begins."
Bullet "Its gate: how much of that time it sounds. No gate at all is a rest."
Bullet "PORTA, if the pitch slides into it from the note before."
Bullet "ACC, if it is accented."
P "You write these in separate passes. Click EDIT to go from one to the next: PITCH, then STEP, then GATE, then PITCH again. PLAY ends the editing."
P "You can edit while it plays. If you click EDIT while it plays in PLAY mode, you come to the place where the music is."
P "There is no undo. Save a preset before you change a tune a lot."

H2 "The Keys of the Small Keyboard"
P "What a key does depends on the mode."
$table7 = @(
    @("All, in PLAY mode", "Play the synthesizer, and write nothing"),
    @("All, in PITCH mode", "Write a note"),
    @("White keys 1 to 9, in STEP mode", "The length of a note: the signs under them, from a whole note to a triplet sixteenth"),
    @("White keys 10 to 19, in STEP and GATE mode", "The figures 1 to 9 and 0, to type a length of your own"),
    @("First five black keys, in STEP and GATE mode", "The gate: 0 REST, 1 STACC, 2 NON LEG, 3 LEGATO and 4 TIE"),
    @("Other black keys, after SHIFT", "The jobs printed in the white boxes over them")
)
Table @("Keys", "What they do") $table7 @(122, 310)
P "DOWN, NORM and UP choose the octave of the small keyboard. Its lowest key is an F. At NORM the fifth white key is middle C; DOWN is an octave lower and UP an octave higher. They do not change notes you have already written."

H2 "Lengths"
$table8 = @(
    @("Whole note, a bar of 4/4", "192", "-", "White key 1"),
    @("Half note", "96", "144", "White key 2"),
    @("Quarter note, one beat", "48", "72", "White key 3"),
    @("Eighth note", "24", "36", "White key 4"),
    @("Sixteenth note", "12", "18", "White key 5"),
    @("Thirty-second note", "6", "9", "White key 6"),
    @("Quarter note triplet", "32", "48", "White key 7"),
    @("Eighth note triplet", "16", "24", "White key 8"),
    @("Sixteenth note triplet", "8", "12", "White key 9")
)
Table @("Note", "Number", "Dotted", "Key") $table8 @(122, 70, 70, 170)
P "The longest step is 239. For a longer note, write it twice and tie the first to the second."

H2 "Gates"
$table9 = @(
    @("0 REST", "Not at all. The time passes in silence"),
    @("1 STACC", "A quarter of its step, short and dry"),
    @("2 NON LEG", "Half its step"),
    @("3 LEGATO", "Three quarters of its step"),
    @("4 TIE", "The whole step, straight into the next note, which does not start afresh")
)
Table @("Key", "How long the note sounds") $table9 @(122, 310)

# -- 7. Writing a Tune, Step by Step ---------------------------------------------------
H1 "7. Writing a Tune, Step by Step"
P "This writes one bar of bass, then makes it two bars, so that it fits the bass notes that are already in channel 2. You need only the mouse. Stop the music first, with CONT / STOP or in your DAW, and check that the display begins with 1. If it does not, click CHANNEL."

H2 "Emptying the Channel"
Bullet "Click PLAY, then EDIT. The mark at the left stands at PITCH."
Bullet "Click SHIFT, the white key marked 1, and ENTER. You are now at the first bar."
Bullet "Click SHIFT, then the left key of MEAS, under DEL. The display shows d- 1: bar 1 is about to go."
Bullet "Click ENTER until the display shows d- 0. The riff is gone."
Bullet "Click SHIFT to stop deleting. The display shows 1----."

H2 "First Pass: PITCH"
Bullet "Click DOWN, for the lower octave."
Bullet "Click these white keys, counted from the left: 3, 3, 5, 6, 6, 7, 9 and 10. You hear each one, and the display shows its name: A, A, C, D, D, E, G and A."
Bullet "Click BAR. That puts a bar line after the last note."
P "The first D will become a rest. A rest needs a place in the list like any other note, so click any key for it."
P "A wrong note? Click the left key of STEP, then the right note."

H2 "Second Pass: STEP"
Bullet "Click EDIT. The mark moves to STEP."
Bullet "Click SHIFT, the white key marked 1, and ENTER, to go back to the first note."
Bullet "For each note, click the three keys in this table."
$table10 = @(
    @("1", "A", "White key 4, an eighth", "2 NON LEG", "ENTER"),
    @("2", "A", "White key 5, a sixteenth", "1 STACC", "ENTER"),
    @("3", "C", "White key 5, a sixteenth", "1 STACC", "ENTER"),
    @("4", "D", "White key 4, an eighth", "0 REST", "ENTER"),
    @("5", "D", "White key 4, an eighth", "3 LEGATO", "ENTER"),
    @("6", "E", "White key 3, a quarter", "2 NON LEG", "ENTER"),
    @("7", "G", "White key 4, an eighth", "2 NON LEG", "BAR"),
    @("8", "A", "White key 5, a sixteenth", "1 STACC", "ENTER")
)
Table @("Note", "Name", "Length", "Gate", "Then") $table10 @(42, 60, 130, 120, 80)
P "ENTER takes what the display shows and goes to the next note. BAR does the same, but makes the note dotted, half as long again; the white dot under the key is there to remind you."
P "To check your work, click SHIFT, then the black key under STEP. The display shows the length of bar 1, which should be 192. Click SHIFT again when you have seen it."

H2 "A Slide and an Accent"
Bullet "Click SHIFT, the white key marked 1, and ENTER."
Bullet "Click the right key of STEP four times. You are at the fifth note, the second D."
Bullet "Click TAP PORTA and TAP ACC. Two marks come on at the right of the display."

H2 "Two Bars, and Play"
Bullet "Click SHIFT, then the right key of MEAS, under COPY. The display shows C- 1."
Bullet "Click ENTER once. Bar 1 is added at the end, as bar 2."
Bullet "Click SHIFT to stop copying."
Bullet "Click START. In a DAW, press play there too."

H2 "Third Pass: GATE"
P "You have already chosen the gates, so you may not need this pass. Use it to change how long notes sound and leave their steps alone. Click EDIT until the mark stands at GATE, go to the note, click a gate key or type a number, and click ENTER. A gate is never longer than its step; 0 makes a rest."

# -- 8. More about Writing -------------------------------------------------------------
H1 "8. More about Writing"

H2 "In PITCH"
Bullet "Each key writes one note and goes to the next. At the end of the list it adds a note. In the middle it gives the note there a new pitch, and keeps its step, gate and marks."
Bullet "A new note is an eighth note long and sounds for half of that, until you change it."
Bullet "Notes from your MIDI keyboard are written too, and so are notes from your DAW's track. Click PLAY when you only want to play."
Bullet "The display shows the last note you wrote, or the one before the place where you are."
Bullet "TAP PORTA and TAP ACC put a slide or an accent on the note shown, or take it off."
Bullet "BAR puts a bar line after the note shown, or takes it away."
P "Bar lines do not change how the tune sounds. They are there so that you can find, copy and delete bars. The notes between two bar lines can have any length you like."

H2 "In STEP"
Bullet "Click ENTER alone to leave a note as it is and go on."
Bullet "The gate key you used last stays on: it goes with every length key after it, until you click another. The figure after the channel shows it. A new project starts with 2."
Bullet "A gate key alone, then ENTER, changes only the gate."
Bullet "To type a length, click the figures, then ENTER. The gate stays as it was, but never longer than the step. If you want another gate too, click its gate key before ENTER."

H2 "Finding Your Way"
$table11 = @(
    @("STEP, left and right", "One note back or on. You hear it while you hold the key"),
    @("MEAS, left", "To the start of this bar, or from there to the bar before"),
    @("MEAS, right", "To the next bar"),
    @("SHIFT, a number, ENTER", "To the start of that bar")
)
Table @("Keys", "Where they go") $table11 @(150, 282)
P "These work in PLAY mode too, when the music stands still."

H2 "Deleting, Inserting and Copying"
P "First go into one of the editing modes with EDIT. Deleting and copying go on until you end them. Click SHIFT to end them if you began with SHIFT; click PLAY if you began with a right-click."
$table12 = @(
    @("Delete notes", "SHIFT, then the left key of STEP (DEL). The display shows d and the number of the note in its bar. Each ENTER deletes one"),
    @("Delete bars", "SHIFT, then the left key of MEAS (DEL). The display shows d and the number of the bar. Each ENTER deletes one"),
    @("Insert notes", "SHIFT, then the right key of STEP (INS). Play the new notes, and click ENTER to end. SHIFT goes off by itself"),
    @("Copy bars", "SHIFT, then the right key of MEAS (COPY). Each ENTER adds a bar to the end of the tune: first the one where you are, then the one after it, and so on")
)
Table @("To do this", "Click") $table12 @(110, 322)
P "Delete single notes in STEP or GATE mode, where the note shown is the one that goes. In PITCH mode it is the one after it, so go by the number. In the same way, new notes go in after the note you see in PITCH mode, and before the one you see in STEP and GATE mode."

H2 "Checks and Settings"
P "Click SHIFT first, or right-click the key."
$table13 = @(
    @("STEP, black key", "Shows the length of bar 1. Click it again for the next bar. SHIFT stays on, so click that when you are done"),
    @("MEMORY CHECK", "Shows how many more notes there is room for. The two channels share 2600, and a bar line takes up a third of a note"),
    @("ACCENT", "Accents work on the loudness (A), or on the filter too (FA). Default A"),
    @("The sharp and flat key", "Shows black notes as sharps or as flats. Default sharps"),
    @("POWER SAVE", "Makes the display dark until the next key")
)
Table @("Key", "What it does") $table13 @(122, 310)

# -- 9. Playing a Tune In --------------------------------------------------------------
H1 "9. Playing a Tune In"
P "Instead of writing lengths, you can play them. The machine counts two bars with a metronome, and then records until you stop it. It writes the bar lines for you, and divides notes that go over them."

H2 "Recording What You Play"
Bullet "Stop the music. Recording cannot begin while it plays."
Bullet "Choose the channel, and go to the bar where you want to begin: SHIFT, its number, ENTER. Everything in this channel from there on will be replaced."
Bullet "Click SHIFT, then NORM (REAL TIME). The display shows the beats in a bar, 4. For another number, click a white key from 1 to 9 at the right."
Bullet "Click START. You hear two bars of metronome. When the lamp over START comes on, play, on your MIDI keyboard or with the small keys."
Bullet "Click CONT / STOP. The rest of the last bar is filled with silence."
Bullet "Click START to hear it."
P "The other channel plays along while you record, from the same place. The timing of your playing is kept as it is, to a forty-eighth of a beat."

H2 "Tapping the Rhythm"
P "This keeps your pitches, and takes only the rhythm from you."
Bullet "Write the notes in PITCH mode, without any rests."
Bullet "Stop the music, and go to the first of them: SHIFT, 1, ENTER."
Bullet "Click SHIFT, then DOWN (TAP). Choose the beats in a bar, if it is not 4."
Bullet "Click START. After two bars, tap on DOWN. Each tap plays the next note, for as long as you hold it."
Bullet "Click CONT / STOP when you have tapped the last one."
P "Notes that no tap came for stay at the end of the tune. Taps after the last note do nothing. Slides and accents stay on their notes."

H2 "The Metronome"
P "It plays only while you record. Its loudness follows VOLUME. To silence it, click SHIFT, then BAR; do the same to bring it back. It runs at the tempo you would hear: that of your song if the machine follows it, otherwise TEMPO. The song itself does not have to play."

# -- 10. The Second Channel ------------------------------------------------------------
H1 "10. The Second Channel"
P "CHANNEL changes between 1 and 2. The channel on the display is the one you hear from this synthesizer and the one you can edit. At the same time the other one plays another instrument, in two ways:"
Bullet "As voltages, at the two sockets of EXT SYNTH."
Bullet "As MIDI notes on channel 2, which go to your DAW, or in the Standalone to the MIDI output chosen in Options, Audio/MIDI Settings. Accented notes have a velocity of 127, and all the others 100."
P "Both are always the channel not shown, so they change over when you click CHANNEL. In a new project, channel 1 has the riff and channel 2 four long bass notes."
P "Both channels start together. If one is longer, the other waits in silence until it is done; then both begin again. So give them the same length, or make one fill the other with COPY."

H2 "In Omega Rack"
P "Patch EXT SYNTH CV to the pitch input of another synth, and EXT SYNTH GATE to its gate or trigger input."

H2 "In a DAW"
Bullet "Put a synth on a second track, and set it to listen to MIDI channel 2 or to all channels."
Bullet "Set that track to take its notes from the $name track. In Bitwig Studio, put the Note Receiver device in front of the synth and choose the $name track as its source. In other DAWs, where you do this, and whether it is possible with a plugin's notes, depends on the DAW."
Bullet "Start the song. The synth plays the channel that is not shown."

# -- 11. Playing and Tempo -------------------------------------------------------------
H1 "11. Playing and Tempo"
Bullet "START: plays from the beginning."
Bullet "CONT / STOP: stops, and goes on from where it stopped."
Bullet "CYCLE: click SHIFT, then TEMPO. With the CYCLE mark on, the tune goes round and round. With it off, it plays once. Default on."
Bullet "TEMPO, the key: shows the tempo on the display until you click another key."
Bullet "TAP PORTA and TAP ACC, in PLAY mode while it plays: put a slide or an accent on the note you hear. To take one off, use an editing mode."

H2 "What It Follows"
P "Click the words SYNC IN at the top, or SHIFT and then UP (TAPE SYNC), to change between two settings. Point at the words, and the status bar says which one you have."
Bullet "The song: this is the default. It plays when your DAW plays, at its tempo and its place in the song. CONT / STOP rests it while the song goes on, and brings it back in time."
Bullet "The TEMPO knob: 40 to 300 BPM, default 120. It still starts and stops with the DAW, but from the first note. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
P "In the Standalone there is no song, so it uses TEMPO. It opens stopped, and START and CONT / STOP work it."
P "Two things go before both settings. A cable in the SYNC IN socket is the only clock while it is there: 24 pulses to a beat. MIDI clock, when it arrives, comes next. In both cases the machine still has to be started, and your DAW has to play, except with MIDI clock."

# -- 12. The Sockets -------------------------------------------------------------------
H1 "12. The Sockets"
$table14 = @(
    @("SYNC IN", "In", "The clock, 24 pulses to a beat"),
    @("SYNC OUT, two", "Out", "The same clock, 24 pulses to a beat, while the tune plays"),
    @("EXT KYBD IN, CV", "In", "The pitch of a keyboard or another sequencer, 1 volt for an octave, 0 volts for the C two octaves below middle C. It goes to the nearest semitone"),
    @("EXT KYBD IN, GATE", "In", "Plays that note for as long as the voltage lasts"),
    @("BUILT-IN SYNTH, CV", "Out", "The pitch this synthesizer is playing, 1 volt for an octave, slides included"),
    @("BUILT-IN SYNTH, GATE", "Out", "5 volts while a note lasts"),
    @("EXT SYNTH, CV", "Out", "The pitch of the other channel, 1 volt for an octave, slides included"),
    @("EXT SYNTH, GATE", "Out", "5 volts while a note of the other channel lasts"),
    @("PHONES", "Out", "The whole sound"),
    @("OUTPUT", "Out", "The same")
)
Table @("Socket", "In or out", "What it does") $table14 @(130, 46, 256)
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments."
P "Notes at EXT KYBD IN count as played by hand. They are written in PITCH mode and recorded in REAL TIME, so another sequencer can hand its tune over to this one."

# -- 13. Playing It from a Keyboard ----------------------------------------------------
H1 "13. Playing It from a Keyboard"
P "Notes on any MIDI channel work. Middle C is note 60, which the display calls 3C."
Bullet "You play one note at a time. Of several keys, the last one sounds."
Bullet "While you hold a key, you have the voice. The channel shown goes on silently and is heard again when you let go. The other channel plays on."
Bullet "Velocity makes no difference, and notes you play have no slide or accent."
Bullet "In PITCH mode your notes are written into the tune. Click PLAY first if you do not want that."
Bullet "The pitch wheel bends by up to 2 semitones."

# -- 14. Presets and Saving ------------------------------------------------------------
H1 "14. Presets and Saving"
P "Your DAW project saves everything: the notes of both channels, the sliders, knobs and switches, the cables, and the CYCLE, accent, sharp or flat and metronome settings. A preset holds the same things, so you can use them in another project."
P "A factory preset changes only the sound: the notes of both channels stay. It also sets TEMPO to 120, lets the machine follow the song and takes the cables out. Init, or a preset you saved yourself, replaces everything, so save your work first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table15 = @(
    @("First Light", "The starting sound, a little louder"),
    @("Rubber Bass", "Low and round, with a loud sub oscillator"),
    @("Silver Squelch", "RES and ACCENT high, and S at 0, so every note snaps shut"),
    @("Hollow Pipe", "The pulse wave, soft, with a little late vibrato"),
    @("Slow Width", "A pulse wave whose width the LFO moves slowly"),
    @("Two Down", "The narrow pulse two octaves under the saw"),
    @("Biscuit Tin", "High, short and ringing, for plucked lines"),
    @("Whistling Kettle", "The filter whistles the tune itself"),
    @("Clockwork", "Short, bright and dry"),
    @("Open Gate", "VCA at GATE, with the envelope only on the filter"),
    @("Siren On The Hill", "Slow, wide vibrato")
)
Table @("Preset", "What it is") $table15 @(130, 302)

H2 "SAVE, VERIFY and LOAD"
P "On the original these keys worked a cassette recorder. Here, SHIFT and then the key under SAVE opens the same box as SAVE at the top of the window. The keys under VERIFY and LOAD do nothing. To load a preset, use the list at the top."
P "A project does not keep the mode, the channel shown or your place in the notes. It opens in PLAY mode with channel 1."

# -- 15. What Is Different from the Original -------------------------------------------
H1 "15. What Is Different from the Original"
Bullet "SHIFT stays on until the next key, and a right-click does the same."
Bullet "You can edit while it plays."
Bullet "It can follow your DAW's song, and its second channel also gives MIDI notes."
Bullet "Projects and presets take the place of the cassette."

# -- 16. In Omega Rack -----------------------------------------------------------------
H1 "16. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "The song means the rack's tempo, in the Standalone too. Set to its own TEMPO, it still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "The MIDI notes of the second channel do not reach the other slots. Use cables from EXT SYNTH instead."
P "See the Omega Rack manual for everything else."

# -- 17. Automation Reference ----------------------------------------------------------
H1 "17. Automation Reference"
P "Your DAW can automate these. The ranges and defaults are in the chapters above."
Bullet "LFO Rate, LFO Delay, VCO Mod, VCO Range, VCO Pulse Width and Pulse Width Source."
Bullet "Mixer Pulse, Mixer Sawtooth, Mixer Sub Osc and Sub Osc Wave."
Bullet "VCF Frequency, VCF Resonance, VCF Env, VCF Mod and VCF Kybd."
Bullet "VCA Control, Env Attack, Env Decay, Env Sustain and Env Release."
Bullet "Tune, Portamento, Tempo, Accent and Volume."
Bullet "Sync To Host: on for the song, off for the TEMPO knob."
Bullet "The first cable of each input socket."
P "The notes and the blue keys cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
