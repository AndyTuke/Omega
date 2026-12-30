$ErrorActionPreference = "Stop"
# Builds "Omega OXI ONE MKII User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/oxione/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).oxione.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.oxione -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Eight Sequencers on 128 Pads")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is eight sequencers in one, on a grid of 128 pads. Each of the eight can work in its own way: as a tune, a line of chords, a set of drums, or something that makes up its own music."
P "It makes no sound of its own. It plays other instruments, in one of two ways:"
Bullet "In Omega Rack, by patch cables to the synth or drum you want to play."
Bullet "In your DAW, by the MIDI notes it sends to another track."
P "A new one is empty, so it plays nothing until you choose a preset or write something. The patterns, chords and grooves it comes with are our own."
P "There is a lot here. You need only Quick Start and Steps to write music with it, and can read the rest when you want more."

Pic "The front panel." "oxione.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card, which it needs to keep time, and the MIDI output that leads to the instrument you want to play."
P "You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"

H2 "In Omega Rack"
Bullet "Click CHOOSE A DEVICE and add a MonoPoly. Do it again and add the OXI ONE MKII. It appears above the MonoPoly."
Bullet "Drag a cable from the OXI ONE MKII's CV OUT 1 socket to CV IN on the MonoPoly. This carries the pitch."
Bullet "Drag another from its GATE OUT 1 socket to TRIG IN on the MonoPoly. This plays each note."
Bullet "Choose a preset with the > arrow at the top of the OXI ONE MKII."
Bullet "Click play on the rack bar, or press play in your DAW."
P "For the second sequencer, do the same from CV OUT 2 and GATE OUT 2 to another synth, and so on up to 8."

H2 "In a DAW, on Its Own"
Bullet "Load $name on an instrument track, and choose a preset with the > arrow at the top of its window."
Bullet "Put a synth on a second track, and set that track to take its MIDI notes from the $name track. Where you do this, and whether it is possible with a plugin's notes, depends on your DAW."
Bullet "Press play. The synth plays the notes, in time with your song."
P "Sequencer 1 sends on MIDI channel 1, sequencer 2 on channel 2, and so on up to 8. In the presets the drums are on channel 10. To give each sequencer a synth of its own, have each synth take only its own channel."

H2 "Now Try This"
Bullet "Click the keys 1 to 8 beside the pads. Each shows one of the eight sequencers, in its own colour."
Bullet "Click MUTE, then some of those keys, to silence and bring back parts of the music. Click MUTE again when you have finished."
Bullet "Click PERF. Now every row is a sequencer, and a pad in it moves the tune up or down."

H2 "Your First Pattern"
Bullet "Choose the Empty preset, and click play so that you hear what you do."
Bullet "Click pads. Each column is a step, from left to right. Each row is a note, higher towards the top. Click a pad again to take the note away."
Bullet "Drag along a row for a long note."
Bullet "Turn the first knob to make the notes softer or louder, and the third to make them shorter or longer."
Bullet "Click SHIFT, then turn the third knob for another scale. The rows now have only the notes of that scale."
Bullet "To save it, click the save key (the disk), then a pad in the top row."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."
P "You can drop a MIDI file on the window too; see Playing a MIDI File."

H2 "The Panel at a Glance"
Bullet "The strip at the top: the sockets. On the original they are on the back edge."
Bullet "The screen, with four knobs under it. The bottom line of the screen says what each does now."
Bullet "The keys on the left. The words and signs in white say what they do; those in blue are for after SHIFT."
Bullet "1 to 8 beside the pads: the eight sequencers."
Bullet "128 pads, in eight rows of sixteen."
P "Some keys have only a sign. This manual calls them:"
$table1 = @(
    @("LOAD, SAVE", "The folder and the disk"),
    @("COPY, PASTE", "The two sheets and the clipboard. After SHIFT: DUPLICATE and CLEAR"),
    @("UNDO, RANDOM", "The two arrows and the dice. After SHIFT: REDO, and a new random pattern"),
    @("ARRANGER", "The wall of bricks: the song"),
    @("KEYBOARD", "The piano keys. After SHIFT: PREVIEW"),
    @("ARP", "The steps going up and down. After SHIFT: hold, which this manual calls LATCH"),
    @("STOP, REC, PLAY", "At the foot. PLAY after SHIFT is TAP")
)
Table @("Name", "Where it is") $table1 @(130, 302)

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Click one to push it."
Bullet "When a page has eight settings, the screen shows them in two rows. Push a knob to move it between the upper and the lower one."
Bullet "To hold a pad down, right-click it. It stays down until you right-click it again. This manual says hold wherever the original has you keep a finger on it."
Bullet "SHIFT: click it, then the next key. It lets go by itself after that key, but not after a knob, so that you can turn several; click it again when you have finished. The Shift key of your computer does the same for as long as you press it."
Bullet "INIT, END, COPY and PASTE wait for your next click. MUTE and FLOW stay down until you click them again."
Bullet "BACK leaves a page and goes back to the steps, and lets go of everything that is still held. When in doubt, click BACK."
Bullet "UNDO takes back up to fifteen changes. SHIFT, then UNDO, does them again."
P "On this device middle C is written C3. Other instruments may call the same note C4."

# -- 5. Steps --------------------------------------------------------------------------
H1 "5. Steps"
P "This chapter is about MONO and POLY, the two plain ways to work. The others are in The Nine Modes, and share most of it."

H2 "The Grid"
P "Each column is a step, each row a note of the scale. A bright pad is a note, and a darker one is where it goes on. A white pad at the top or a red one at the bottom means that there are notes higher or lower than you can see; turn the second knob, OCT, to get there."
Bullet "Click a pad: puts a note there, or takes it away."
Bullet "Drag along a row: one long note."
Bullet "16, 32, 48 and 64: steps 1 to 16, 17 to 32, 33 to 48 and 49 to 64. Click the same one again for the next 64 steps, if the pattern is that long. A pattern can have up to 128."
Bullet "INIT, then a pad: the pattern begins at that step. END, then a pad: it ends there. A new pattern has sixteen steps."
Bullet "SHIFT, then TRACK: the page follows the step that is playing. The same again stops it."

H2 "The Four Knobs"
P "These change all the steps of the sequencer together:"
Bullet "VEL: how hard the notes are struck."
Bullet "OCT: moves the grid by an octave. In MULT it moves the note of the line."
Bullet "GATE: how long they last, 2 to 99% of a step. After that comes TIE, which joins them to the next step, and LEG, which lets them overlap it."
Bullet "REPT: how many times each is struck within its step, up to 15."
P "Push VEL, GATE or REPT to draw instead. The pads now show a bar for each step, and you click or drag to set its height. Clicking the lowest pad of a bar again takes the step away. Click BACK for the grid."
P "After SHIFT the knobs are:"
Bullet "BPM: the tempo, 20 to 300. It is 120 at first."
Bullet "SWNG: how late every second step is, 10 to 90%. 50% is none."
Bullet "SCAL: the scale. There are 31, from CHROMATIC, which has every note, to rare ones."
Bullet "ROOT: the key."

H2 "One Step on Its Own"
P "Hold one or more steps with the right button. The knobs now set those steps, and PAGE goes on to more settings. STEP opens the same pages for every step at once."
$table2 = @(
    @("Vel", "How hard it is struck, 1 to 127", "75"),
    @("Note", "Moves its note", "-"),
    @("Gate", "How long it lasts", "50%"),
    @("Trig", "When it plays: a chance, or a condition (see below)", "100%"),
    @("Rept", "How many times it is struck, up to 15", "1"),
    @("Durat", "How many steps long the step is, up to 15", "x1"),
    @("Rpt%", "How often the repeats happen, again a chance or a condition", "100%"),
    @("CVGld", "Slides to the note, at the CV sockets only", "0%"),
    @("Ramp", "The repeats get softer or louder", "0%"),
    @("Offst", "Plays it up to 45% of a step early or late", "0%"),
    @("Rng", "Moves the note at random, up to this many notes of the scale", "0")
)
Table @("Knob", "What it does", "Default") $table2 @(72, 280, 80)

H2 "Conditions"
P "Turn Trig past 100% for these:"
Bullet "1:2, 1:3, 2:3 and so on: which time round it plays. 1:2 is the first of every two, 3:4 the third of every four."
Bullet "PRE: only if the last step that had a condition or a chance did play."
Bullet "1st: only the first time round."
Bullet "FLOW: only while the FLOW key is on."
P "An exclamation mark in front means the opposite: !1st is every time but the first."
P "FLOW is good for fills. Click it, and then empty pads: these new steps play only while FLOW is on. Switch FLOW on for the last bar of a phrase to hear them."

H2 "A Note That Climbs"
P "The last page of a step's settings moves its pitch a little further each time it plays."
Bullet "Amt is how far it moves each time, up to 24 notes of the scale down or up. Acml+ and Acml- are how far up and down it may go."
Bullet "Mode says what happens at the end: Wrap counts on from the other side, Clip jumps to the other end, Pend turns back, and Hold stays there."
Bullet "Trig says what moves it: Step each time the step plays, Rept each repeat, All both."
Bullet "Acm% is how often it moves, and %Mde what happens if the step itself is left out by chance."

H2 "Copy, Paste and Changes"
Bullet "COPY, then a step. PASTE, then where it should go. A step brings the ones it is tied to."
Bullet "COPY and PASTE work in the same way with the keys 16 to 64, for a page, and with 1 to 8, for a whole sequencer."
Bullet "SHIFT, then COPY: the pattern becomes twice as long, and the second half is the same as the first."
Bullet "SHIFT, then PASTE: clears the pattern, or the line in MULT."
Bullet "SHIFT, then one of 16, 32, 48 and 64: moves everything, as the blue arrows show. Left and right move the steps, up and down the notes."
Bullet "SHIFT, then INIT: twice as fast. SHIFT, then END: half as fast."
Bullet "SHIFT, then PAGE: the same music on twice as many steps, so that you can add detail. SHIFT, then LFO, does the opposite, and loses what falls between."
Bullet "MUTE, then a step: that step is silent, but stays written."

H2 "Track Settings"
P "TRACK opens these for the sequencer, or for one line in MULT:"
Bullet "Dir: FWD forwards, REV backwards, PONG there and back, PEND the same but with both ends played twice, RAND in any order, DRNK as if drunk, a step either way."
Bullet "Div: how long a step is, from a whole bar to 1/64, with triplets. It is 1/16 at first."
Bullet "Trns: moves the whole tune, up to 24 down or up."
Bullet "Oct: which octave the grid shows."
P "In MULT, Ofs is the note of the line and T.Swg gives it its own swing."

# -- 6. The Nine Modes -----------------------------------------------------------------
H1 "6. The Nine Modes"
P "To change how a sequencer works, click SHIFT, then its key, 1 to 8. This opens Setup. Turn the fourth knob, Mode, and push it. Nothing changes until you push."
P "Setup also has Ch, the MIDI channel, Voice, how many notes may sound at once, and In, when a new pattern begins (see Patterns)."
$table3 = @(
    @("MONO", "One note on each step"),
    @("POLY", "Up to seven notes on each step"),
    @("CHRD", "A chord on each step"),
    @("MULT", "Eight lines of one note each, for drums"),
    @("STCH", "A tune made up by luck"),
    @("MATR", "Four tracks of ten rows of values that go round separately"),
    @("DOMI", "A rhythm and a line of notes that go round each other"),
    @("SAGA", "A line of stages, each as long as you like"),
    @("PLYR", "Plays a MIDI file")
)
Table @("Mode", "What it is") $table3 @(60, 372)
P "When you change from MONO or POLY to DOMI or SAGA and back, the music stays the same. If a mode allows fewer notes, the ones that do not fit are lost, but UNDO brings them back."

H2 "MULT: Eight Lines for Drums"
P "Each row is a line with its own note. The lowest is line 1. A new one plays the notes from C1 (36) upwards, one semitone to a line, all on the sequencer's channel. TRACK sets the note and the channel of the line."
P "The first click on another line only chooses it, and its first pad turns yellow. Then click steps on and off. Every line has its own INIT, END, direction, speed and swing, so they can go round at different lengths."
P "MUTE, then the first pad of a line, silences the line."

H2 "CHRD: Chords"
P "The grid is the same, but each pad puts down a whole chord, named by its lowest note. Hold a step, click SHIFT, then STEP, and set it:"
Bullet "Type: 32 chords. Sixteen use the notes of your scale, so they always fit. The other sixteen are exact chords by name, such as min7."
Bullet "Voic: how it is laid out. None, two inversions and three open ones. Auto chooses the one nearest to the chord before, for smooth changes."
Bullet "Sprd: adds its lowest notes again, higher up."
Bullet "Strm: strums it, up or down."
Bullet "Bass: adds a bass note. BasCh in Setup gives it a MIDI channel of its own."
P "With KEYBOARD on you can play chords from one key. The columns at the right choose the type, the voicing and the spread, and the pad at the top right changes between the two sets of types. The top row keeps twelve chords of your own: right-click a pad to keep the last chord you played, and click it to play it."

H2 "STCH: A Tune by Luck"
P "The pads are sliders. The higher you click, the more; click the lowest again for none."
Bullet "The first twelve columns are the twelve notes, C to B, and how likely each one is. The letters are printed under the pads. A red one is not in your scale, and does not play."
Bullet "Column 13 is the octaves it may use. Click them in or out."
Bullet "Column 14 is how many of the steps play."
Bullet "Column 15 is how many pitches are made anew each time round, and column 16 the same for the rhythm. With both at none the tune stays as it is."
P "Start with a few notes high, one octave, and columns 15 and 16 at none. To keep a tune you like, change the mode to MONO: it is now written down as ordinary steps."

H2 "MATR: Four Tracks of Rows"
P "The pads are four blocks, side by side, each four columns wide. Each block is a track. Its top four rows are sixteen steps, and the pads below choose what those steps show."
$table4 = @(
    @("TRIGGER", "Which steps play"),
    @("NOTE", "How far each is from the track's own note"),
    @("INTERVAL", "Added every time, so the tune climbs or falls"),
    @("PULSES", "How many times as long a step lasts, 1 to 9"),
    @("VELOCITY, OCTAVE, GATE", "As their names say"),
    @("CHANCE", "How likely the step is to play"),
    @("RETRIGGER", "How many times it is struck. 0 leaves it out"),
    @("GLIDE", "A slide, at the CV sockets")
)
Table @("Row", "What it does") $table4 @(120, 312)
Bullet "Point at a pad and the status bar says which it is."
Bullet "TRIGGER: click steps on and off. The others: click a step to hold it, and turn the knobs."
Bullet "Click the pad of a row a second time to draw it as bars over all the pads. BACK goes back."
Bullet "The bottom row chooses the track. Right-click one for its settings, with its note, its channel and RLen, which sends every row back to the start after so many steps."
P "Every row can have its own length, set with INIT and END. Give them odd lengths, say five notes over seven triggers, and the music takes a long time to repeat."

H2 "DOMI: Rhythm Against Notes"
P "The top four rows are up to 64 triggers. The two rows under them are up to 32 notes. The last two rows are a keyboard."
P "Every trigger plays the next note. With five triggers and seven notes, the tune falls differently each time. Repeats of a trigger move the notes on too."
Bullet "Click a trigger on or off."
Bullet "For the notes, hold a note pad with the right button and click a key. More keys make a chord, of up to four. Or click a key first: the next note pad you click gets it."
Bullet "INIT and END set the length of the triggers and of the notes separately."

H2 "SAGA: Stages of Different Lengths"
P "The top four rows are up to 64 stages, and the last two rows a keyboard. Click a stage for a note or a rest, and hold it to choose its note on the keyboard. The knob Dur says how many steps it lasts, 1 to 15. To have more stages, click past the last one."

H2 "PLYR: Playing a MIDI File"
Bullet "Click SHIFT, then PERF, and push the first knob. Choose the file."
Bullet "Or drop a .mid file on the window."
P "It plays up to eight bars, seven notes at once, and shows a row of pads for each bar. All tracks of the file are played together. You cannot change its notes, only move them with Trns."

H2 "Following Another Sequencer"
P "A sequencer can take its notes from the chords of another, so that a bass or a tune always fits."
Bullet "The one it follows has to be in CHRD or POLY."
Bullet "On the one that follows, click SHIFT and turn the third knob, SCAL, down below CHROMATIC. The screen shows HARMON."
Bullet "Now turn the fourth knob to choose which one to follow, and click SHIFT to let it go."
P "Its rows are now the notes of the chord that is playing."

# -- 7. Playing by Hand ----------------------------------------------------------------
H1 "7. Playing by Hand"

H2 "The Keyboard"
P "Click KEYBOARD. The pads are now keys: a semitone for each column, C to B, and an octave for each row. The first knob is how hard you play, and the second, BASE, moves the lowest row. Keys outside your scale are red."
P "A pad in column 13 is the ROLL. Click one, and the keys you hold are struck over and over while the sequencer runs, from 1/32 at the top to dotted 1/4 at the bottom."
P "SHIFT, then KEYBOARD: PREVIEW. You hear each note as you place it on the grid."

H2 "Arpeggios"
P "An arpeggio plays the keys you hold one by one, while the sequencer runs. Click KEYBOARD, then ARP, and turn Type up from Off."
Bullet "Type is the order: Up, Down, UpDn, 2Up2D (two up, two down), AltOu and AltIn (a zigzag upwards, and downwards), AltIO (from the two ends to the middle), Pinky and Thumb (always coming back to the highest or lowest note), Rand (by luck), Rand1 (mixed up, but the same each time) and Order (as you played them)."
Bullet "OctV: how many octaves it adds, up or down, up to seven."
Bullet "Gate and Div: how long and how fast the notes are."
Bullet "Leng and Puls: spread so many notes over so many places, for a rhythm. Rot, on the second page, turns it."
Bullet "Rept and Accnt: repeats of each note, and how much some stand out."
P "Latch, or SHIFT and ARP, keeps the keys down after you let go."
P "In POLY and CHRD the arpeggio can also play the chords written in the steps. For that, open ARP while you see the grid."

H2 "Recording"
Bullet "REC, while it plays: what you play goes into the pattern, on the pads or from a MIDI keyboard. Click it again to stop."
Bullet "Right-click REC: step by step. Each note or chord you play goes into the next step."
Bullet "SHIFT, then REC: settings. RecQt On puts notes exactly on the steps, Off keeps your timing. Pos is the step that comes next."
P "You can record in MONO, POLY, CHRD and MULT, but not in the other modes."

# -- 8. Letting It Write ---------------------------------------------------------------
H1 "8. Letting It Write"

H2 "GEN: Even Pulses"
P "Click GEN, and turn the knobs. The pattern is written as you turn, and UNDO brings the old one back."
Bullet "eLen is the number of steps, ePuls how many of them play, spread as evenly as they can be, and eRot turns them round."
Bullet "Dens adds or takes away steps by luck. NteR, Nte% and OctR change the notes. eInv swaps notes and rests."
Bullet "PAGE brings a second set of pulses, with Logic for how the two go together, Tie% for long notes, Vel% for different strengths and Lock to keep the pitches or the rhythm as they are."
P "To set a knob without writing anything yet, click SHIFT first."
P "In MULT, a third page makes up drums as it plays, for the first three lines: kick, snare and hat. Drum% is how many, X and Y change the style, and Chaos makes it less regular. This leaves your pattern as it is."

H2 "RANDOM: A Little Different Each Time"
P "Click RANDOM. Each knob says how much one thing may stray while it plays: Vel, Oct, Gate, Rept, Trig% and Note. The pattern itself stays as you wrote it. Retri repeats some notes and leaves some out; below nought it only leaves out."
P "SHIFT, then RANDOM, writes a new pattern. Rand is how much changes, Rang how far the notes go, Bias whether they go up or down, and Den how many steps there are. Push the last knob for another. Turned below its lowest number, Den only changes what is there: Flip, Pitch, Order or Human, for a looser feel."

# -- 9. Movement -----------------------------------------------------------------------
H1 "9. Movement"

H2 "Eight Lanes"
P "Click MOD. Each sequencer has eight lanes, with a value for every step, from -100 to +100. Use them to move a filter or anything else."
Bullet "Push a knob to choose its lane. The first four are the upper row, 5 to 8 the lower."
Bullet "Click or drag on the pads to draw. After SHIFT you draw downwards, in red."
Bullet "With a step held, the knob sets that step. With none held, it moves the whole lane up or down."
Bullet "With REC on and the sequencer playing, turn the knob and its movement is recorded."
P "A lane does nothing until you say where it goes. Click PAGE:"
Bullet "Dst1 and Dst2: something of the sequencer itself, such as Vel, Pitch, Gate, Trig% or Dens. Amt1 and Amt2 are how much."
Bullet "CC 1 and CC 2: what it sends by MIDI, Bend, Press (aftertouch) or a controller. Min and Max are the lowest and the highest value."
P "PAGE again: Div gives it its own speed, Smoth slides from one step to the next, Rand adds luck, and Link ties its length to the notes. With Link at No, INIT and END give it a length of its own."
P "A lane can also go out at a CV socket; see The Sockets."

H2 "Two LFOs"
P "Click LFO, and PAGE for the second. Wave has 23 shapes, among them Tri, Squr, S_H (random steps), Ramp, Sine and fourteen of our own. Rate is in time with the song, from 4 Bar to 1/16, or beyond that in turns a second. Amt is how much, InDst what it moves in the sequencer, and Dst what it sends by MIDI. Retrg starts the wave again with the notes."

# -- 10. Patterns, Songs and Playing Live ----------------------------------------------
H1 "10. Patterns, Songs and Playing Live"

H2 "Patterns"
P "Every sequencer has sixteen places to keep patterns. In LOAD and SAVE each row is a sequencer, and the pads in it are its places."
Bullet "SAVE, then a pad: keeps the present pattern there. If you click SHIFT after SAVE and then a pad, that place is emptied."
Bullet "LOAD, then a pad: brings a pattern back. While the sequencer plays, it waits for the end of the present one. In, in Setup, can change that to a number of bars, or Now."
Bullet "SHIFT, then SAVE: saves all eight, each in the place it came from."
Bullet "SHIFT, then LOAD: throws away your changes and brings the saved one back."
P "Save before you load another. If you forgot, UNDO brings back what was there."
P "An empty place gives you an empty pattern, with the mode, scale and channel you were using."

H2 "Songs"
P "There are four songs. In each, every sequencer has a row of 64 slots, and goes through them from left to right."
Bullet "Save the patterns you need first. A slot can only play a saved pattern."
Bullet "Click ARRANGER. Each row is a sequencer. 16 to 64 show the other slots."
Bullet "Click a slot to choose it, and again to put the present pattern there, or take it out. After SHIFT, a click fills the whole column."
Bullet "PAGE shows the sixteen patterns, to put a different one in the slot. PAGE again goes back."
Bullet "Click SHIFT, then ARRANGER, to switch the song on. It starts with the next PLAY, or straight away if it is playing."
$table5 = @(
    @("Patt", "The pattern of this slot. Rest is a bar of silence"),
    @("Rept", "How often it plays, up to 19 times. Inf goes on for ever"),
    @("Next", "Where it goes then: Next, Prev, First, Rand or Other"),
    @("Mastr", "One sequencer that leads all the others from slot to slot, or Off"),
    @("PrCh, Bank", "A program change for the synth, sent just before the slot begins"),
    @("Slot, Song", "Which slot, and which of the four songs")
)
Table @("Knob", "What it does") $table5 @(72, 360)
P "Other jumps to any other slot by luck. While the song plays, a click on a slot plays it next. After SHIFT it is the whole column."
P "A sequencer with nothing in its row goes on with its own pattern. When you change a pattern while the song plays it, you hear it, but you have to SAVE it to keep it."

H2 "Loops"
P "Loops work in the first five modes, MONO to STCH. Click INIT, then END, then the first and the last step of the loop. Those steps go round and round until you click INIT and END again, and then the pattern goes on where it would have been. Len halves or doubles the loop, Pos moves it, and Rate gives it its own speed. BACK goes to the grid; clicked once more it ends the loop."

H2 "PERF: All Eight at Once"
P "Click PERF. Each row is a sequencer."
Bullet "The first pad mutes it."
Bullet "The others move its tune up to seven notes of its scale down or up. The white one in the middle is no change. After SHIFT, they turn its steps round instead."
Bullet "Drums (MULT): the first eight pads mute the lines, the next four add a fill, fuller to the right, and the last four play the last four, three, two steps or one over and over."
Bullet "MATR: the first four mute the tracks, and the rest add a fill."
P "The knobs transpose the sequencers by up to 24 notes, 1 to 4 in the upper row and 5 to 8 in the lower."
P "Fills, turned steps and loops are for playing live. To end them all, go back to the steps with BACK, and click BACK once more."

H2 "A Snapshot"
P "Before you try something wild, right-click LOAD, then click SAVE. Change what you like. LOAD then brings all eight sequencers back as they were. To keep the changes, click SHIFT, then LOAD. Until you have done one of the two, UNDO does the same as LOAD, so do not use it for small mistakes."

H2 "Groove"
P "SHIFT, then FLOW: a feel for all eight. Grov has fourteen, such as Pump, Lazy and Clave. Time and Accnt are how strongly it moves the notes and makes them louder and softer. Len is how many of its sixteen steps it uses."
P "SHIFT, then MUTE: Nudge. It plays each sequencer up to 100 milliseconds early or late, to make up for a slow synth."

# -- 11. Tempo and Sync ----------------------------------------------------------------
H1 "11. Tempo and Sync"
P "Click SHIFT, then BACK, for CONFIG. Sync says what the sequencer follows:"
Bullet "Song: your DAW, or Omega Rack. This is the setting at the start. The sequencer plays when the song plays, at its tempo and its place, even inside one of its own songs. In the Standalone it means its own tempo."
Bullet "Int: its own tempo, though it still starts and stops with the song."
Bullet "MIDI: MIDI clock from another machine."
Bullet "Clock: pulses at the CLOCK IN socket. A cable there does nothing until you choose this."
P "ClkIn and ClkOut are how many pulses the CLOCK sockets use: 24PPQN is 24 to a beat, 1PP16 one for every sixteenth note, 2PPQ two to a beat and 1PPQ one. Both begin at 24PPQN. Most drum machines and synths with a clock socket want fewer."
P "For its own tempo, click SHIFT and turn the first knob, or click SHIFT and then PLAY in time, a few times over. With the computer's Shift key held you need not click SHIFT each time."
P "If you click PLAY while the song plays, the sequencer rests until you click it again, and then comes in at the right place."

# -- 12. The Sockets -------------------------------------------------------------------
H1 "12. The Sockets"
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The cables are for Omega Rack, where they lead to the other instruments."
$table6 = @(
    @("CV OUT 1 to 8", "The pitch of sequencers 1 to 8, one volt to an octave, with 0 volts for the C numbered 36"),
    @("GATE OUT 1 to 8", "On for as long as the notes of sequencers 1 to 8 last"),
    @("CLOCK OUT", "Pulses for another machine while it plays"),
    @("CLOCK IN", "Pulses to follow. Set Sync to Clock as well"),
    @("CV IN 1, 2", "Voltages that can move something of a sequencer")
)
Table @("Socket", "What it carries") $table6 @(110, 322)

H2 "Changing What They Do"
P "Click SHIFT, then GEN. Each column is a socket, CV on the left and GATE on the right. Each row is a sequencer: click a pad to give the socket to it. The knobs then set the socket you clicked."
Bullet "CV, Type: Pitch, Vel (how hard), or one of the lanes and LFOs. Voice is which note of a chord, or which line of MULT. Offst moves it."
Bullet "GATE, Type: Trig for the notes, Accnt only for notes louder than Thrsh, Clock for even pulses, or Over for a lane that rises above Thrsh. Mode S-Trg turns it upside down."
P "For drums, give several GATE sockets to the MULT sequencer, each with a different Voice."
P "For the CV IN sockets, click SHIFT, then MOD. Set which sequencer each moves, what it moves (Dst) and how much (Amt)."

# -- 13. MIDI --------------------------------------------------------------------------
H1 "13. MIDI"
Bullet "Sequencers 1 to 8 send their notes on MIDI channels 1 to 8. Setup changes this. In MULT and MATR every line can have its own channel."
Bullet "MIDI notes that come in play the sequencer you see, on any channel. This is how you record from a keyboard."
Bullet "Lanes, LFOs and songs can also send controllers, pitch bend, aftertouch and program changes."
P "If a note does not stop, click STOP."

# -- 14. Presets and Saving ------------------------------------------------------------
H1 "14. Presets and Saving"
P "Your DAW song saves everything: the eight sequencers, all their saved patterns, the songs and all the settings."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, Save as new, Delete, and Show preset folder."
Bullet "SAVE at the top saves everything as a preset, and asks for a name. This is not the SAVE key on the panel, which keeps one pattern."
P "What a preset replaces depends on which it is:"
Bullet "One of ours replaces only the eight patterns you are playing, with the tempo. Your saved patterns and songs stay. Keep your present patterns in their places first (SHIFT, then the SAVE key), because UNDO does not bring them back after a preset."
Bullet "One of your own replaces everything, saved patterns and songs too."
Bullet "Init also empties everything."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table7 = @(
    @("Four Friends", "122", "A bass, chords, a tune and drums, one to a sequencer"),
    @("Uneven Table", "104", "Lines of different lengths, and one that climbs and comes back"),
    @("Climbing Out", "128", "A tune that moves up each time round"),
    @("Slow Tide", "72", "Slow chords, a deep bass and a tune that wanders"),
    @("Hand Made", "96", "Drums with a loose, human feel, and strong swing"),
    @("Weather House", "84", "Chords in CHRD, with three other sequencers that follow them, one of them in STCH"),
    @("Loose Threads", "118", "MATR, with rows of different lengths, over drums made up as they play"),
    @("Seven Over Five", "112", "DOMI, seven notes against another rhythm, with a SAGA under it"),
    @("Empty", "120", "Nothing, for a start of your own")
)
Table @("Preset", "Tempo", "What it is") $table7 @(100, 46, 286)

# -- 15. In Omega Rack -----------------------------------------------------------------
H1 "15. In Omega Rack"
P "It is in the Sequencers group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With Sync on Song it follows the rack's play button and tempo."
Bullet "The notes it sends do not reach the other slots. Use cables between the instruments."
Bullet "It answers to the MIDI channel set on its slot, and those notes play the sequencer you see."
P "See the Omega Rack manual for everything else."

# -- 16. Automation Reference ----------------------------------------------------------
H1 "16. Automation Reference"
P "Your DAW can automate these:"
Bullet "Tempo."
Bullet "Run, which is the PLAY key, and Sync Source."
Bullet "A mute for each of the eight sequencers."
Bullet "A transposition for each of the eight, from -24 to +24."
P "The patterns and all other settings are saved with your song, but cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
