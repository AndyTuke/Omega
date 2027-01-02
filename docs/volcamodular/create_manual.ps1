$ErrorActionPreference = "Stop"
# Builds "Omega Volca Modular User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/volcamodular/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).volcamodular.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.volcamodular -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Small Semi-Modular Synthesizer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a small modular synthesizer with its cables already in place. It makes sound in the west coast way: a simple wave is bent by another and folded over on itself, and gates that open like a door shape its loudness and tone together. Fifty pins let you patch it differently, and a sequence plays it."
P "You do not need a single cable to start. Each one you add changes something."

Pic "The front panel." "volcamodular.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A tune plays, in time with your song. In the Standalone, click the play button (the triangle) on the panel instead."
Bullet "Try the presets: click the > arrow at the top of the window. Each shows other cables."
Bullet "Turn FOLD and MOD for a richer sound, and RATIO while MOD is up."
Bullet "Turn RELEASE for longer notes, and the space AMOUNT for more room."
Bullet "Drag from WOGGLE's out pin to the FOLD pin of SOURCE. The tone now wanders."
Bullet "Click REC and turn FOLD while it plays, and the movement is recorded."

H2 "One Mouse Instead of Two Hands"
P "On the hardware you often hold one thing down while you press or turn another. With one mouse you never have to. What you would hold stays down by itself here:"
$hands = @(
    @("Hold FUNC and press a button", "Right-click the button. Or click FUNC, which lights, and then the button"),
    @("Hold FUNC and press a key", "Click FUNC, then the key. FUNC goes out by itself after that one use"),
    @("Hold FUNC and turn a knob", "Click FUNC and turn the knob: RATIO tunes the whole instrument. FUNC stays lit while you turn, so click it again when you have finished"),
    @("Hold a step and turn a knob", "Right-click FUNC first, which makes the keys the steps. Then right-click the step. It stays held, and the knobs set that step alone. Right-click it again to let go"),
    @("Hold FUNC, press SCALE or TONIC, then a key", "Click FUNC, then key 1 or 2. The keys now choose until you click FUNC again"),
    @("Hold a key and turn AMOUNT to tune its note", "Click FUNC, then key 3. Click a key, then turn AMOUNT: it is for the key you clicked last. Click FUNC when you have finished"),
    @("Hold MEMORY and press a key", "Click MEMORY, then the key of the sequence"),
    @("Hold one key and press another, for several sequences in a row", "Click the first in the usual way. Then click MEMORY and right-click the key of the last")
)
Table @("With two hands", "With one mouse") $hands @(162, 270)
P "Only one step can be held at a time. It is also let go when you turn to another page or give the keys another job. Wherever this manual says right-click a button or a key, a click with your computer's Shift key held does the same."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
P "The panel is a row of blocks, each with its knobs and pins: SOURCE, the sequencer, two function generators, WOGGLE, SPLIT, CV-IN, two low pass gates, UTILITY and SPACE OUT. The thin lines printed between them show what is connected without cables."
P "Below are the buttons play, REC, MEMORY and FUNC, and sixteen keys, a keyboard or the steps. The small lights under the keys show what is switched on."
P "The power button, the DC 9V and USB connectors and the MIDI IN socket are only for show."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "There is no display. The status bar shows the value of the knob you turn, as a percentage or in its own units."
Bullet "A click on the word SYNC above the sockets opens a menu with the settings for tempo and the SYNC sockets."

H2 "FUNC"
P "Many buttons and keys have a second job, printed by them. Click FUNC, and it lights; the next button or key you click does its second job, and FUNC goes out. For the other buttons there is a short cut: right-click the button. The keys always need FUNC. A right-click on FUNC itself changes the keys from a keyboard to the steps and back."
$table1 = @(
    @("RATIO", "TUNING: the whole instrument, up to 50 cents down or up. Default 0"),
    @("Play", "ACT. STEP: the keys leave steps out"),
    @("REC", "STEP REC.: writes one step after another"),
    @("MEMORY", "WRITE: copies the sequence"),
    @("LENGTH", "DOUBLE: makes the sequence twice as long"),
    @("Key 1", "SCALE: then a key from 3 to 16"),
    @("Key 2", "TONIC: then a key from 1 to 12"),
    @("Key 3", "MICROTUNING EDIT"),
    @("Key 4", "CLEAR MICROTUNING"),
    @("Keys 5 and 6", "OCTAVE down and up, by 2 at most"),
    @("Key 7", "RANDOMIZE NOTE: other notes by chance"),
    @("Key 8", "RANDOMIZE ACT. STEP: leaves steps out by chance"),
    @("Key 9", "RANDOMIZE MICROTUNING: up to 40 cents either way"),
    @("Key 10", "GATE LONG, on or off"),
    @("Key 11", "BOUNCE, on or off: forwards, then backwards"),
    @("Key 12", "STOCH., on or off: the steps in any order"),
    @("Key 13", "MOTION, on or off: whether the recorded knobs play"),
    @("Key 14", "CLEAR MOTION: forgets the recorded knobs"),
    @("Key 15", "CLEAR ACT. STEP: brings back every step left out"),
    @("Key 16", "CLEAR ALL: the notes and recorded knobs")
)
Table @("After FUNC", "What it does") $table1 @(110, 322)

# -- 5. Making the Sound ---------------------------------------------------------------
H1 "5. Making the Sound"
P "This chapter takes the blocks as they work with no cables. Unless it says otherwise, a knob goes from 0 to 100%."

H2 "Source"
P "Two sine waves. The first, the modulator, bends the second, the carrier, which is the one you hear."
Bullet "RATIO: the modulator's pitch against the carrier's, from 0.25:1 to 4:1. Default 2:1. You hear it only when MOD is up."
Bullet "MOD: how much the carrier is bent. A little makes it bright, a lot makes it clang. Default 0%."
Bullet "FOLD: folds the wave over at the top and bottom, for more overtones. Default 20%."

H2 "The Two Functions"
P "A function is a voltage that rises and falls. The left one opens the first gate with every note. The right one is free for you to patch."
Bullet "ATTACK: how long the left one takes to rise, from 1 millisecond to 2 seconds. Default 0%."
Bullet "RELEASE: how long it takes to fall, from 8 milliseconds to 6 seconds. Default 50%."
Bullet "SHAPE: the right one's shape. To the left it rises at once and falls slowly; to the right it is the other way round. Default 30%."
Bullet "TIME: how long the right one takes, from 2 milliseconds to 10 seconds. Default 50%."

H2 "Low Pass Gates"
P "There are two. A gate opens and closes the loudness and the brightness together, as when you strike wood or a string. The first carries the sound of SOURCE."
Bullet "CUTOFF: how bright each is when it is open, from 80 Hz to 17.6 kHz. Default 80%."

H2 "Woggle, Split and Utility"
Bullet "WOGGLE: a voltage by chance. Two outputs: one steps, one glides. The lights show when each is above zero."
Bullet "SPLIT: sends one signal to two places. There are two."
Bullet "UTILITY: gives a+bxc and a-bxc, to add, turn down or turn over voltages. The knob is c, default 0%. If nothing is patched to b, it is 5 volts, so the knob gives a steady voltage."

H2 "Space Out and Volume"
Bullet "AMOUNT: how much room there is around the sound, a short reverb. Default 25%."
Bullet "VOLUME: default 35%."

# -- 6. Patching -----------------------------------------------------------------------
H1 "6. Patching"
P "Inputs have a light outline; outputs are dark. The outputs that carry sound have one round corner. You can connect any of them, and nothing can be damaged."
Bullet "Drag from an output to an input to patch a cable."
Bullet "Drag a plug off its pin to move it, or to unplug it."
Bullet "Hold Ctrl while you drag to take a second cable from the same pin."
Bullet "Click an input, or right-click it, for a list of everything you could connect, the cable's colour, and to unplug it."
P "An input takes up to four cables and adds them up. Where a pin has a knob, the knob still works, and the cable is added to it. A cable to a pin that is already connected inside replaces that connection."
P "Signals go from about -5 to +5 volts. Pitch is 1 volt for an octave, and 0 volts is middle C."

H2 "Every Pin"
$table2 = @(
    @("SOURCE", "PITCH, RATIO, FOLD, MOD", "Modulator, carrier"),
    @("Sequencer", "CLOCK: up to 20 BPM faster or slower", "GATE, and the same divided by 2, 3 and 4; PITCH"),
    @("Left function", "GATE, ATTACK, RELEASE", "+, - (upside down), END (a pulse when it is over)"),
    @("Right function", "TRIGGER, SHAPE, TIME", "+, -, END. Patch END to TRIGGER and it goes round"),
    @("WOGGLE", "What it picks from (noise, if nothing is patched), and when", "Stepped, smooth"),
    @("SPLIT", "One for each of the two", "Two for each"),
    @("CV-IN", "The socket beside it", "Signal, pitch"),
    @("Low pass gates", "Sound, level", "Sound"),
    @("UTILITY", "a, b, c", "a+bxc, a-bxc"),
    @("SPACE OUT", "Sound, amount", "Sound")
)
Table @("Block", "Inputs", "Outputs") $table2 @(92, 170, 170)
P "Without cables: the sequencer's PITCH goes to SOURCE, its GATE to the left function, SOURCE's carrier to the first gate, the left function to that gate's level, and both gates to SPACE OUT."

H2 "Patches to Try"
Bullet "Right function + to FOLD, and END to its own TRIGGER: the tone opens and closes by itself."
Bullet "WOGGLE's stepped output to RATIO, with MOD up: every note has another colour."
Bullet "GATE divided by 3 to the TRIGGER of the right function, and its + to MOD: every third note is different."

# -- 7. Sequences ----------------------------------------------------------------------
H1 "7. Sequences"
P "There are sixteen sequences, with one note on every step. Whatever you change is kept at once; there is no need to save it."

H2 "Choosing and Copying"
Bullet "To choose: click MEMORY, then a key. While one plays, the new one starts when it comes to its end."
Bullet "To copy: right-click MEMORY (WRITE), then the key to copy to. It replaces what was there, and you go on in the copy."
Bullet "To play several in a row: choose the first one, click MEMORY, then right-click the key of the last one. They play one after another, and then begin again. The panel stays with the first one, and nothing is recorded meanwhile. To end it, choose a sequence in the usual way."
P "A new instrument has a plain pattern of sixteen steps in sequence 1. The others are empty."

H2 "Keyboard or Steps"
P "The keys are a small keyboard to begin with. Right-click FUNC and they are the steps instead, a page of sixteen at a time. Right-click it again for the keyboard."

H2 "Writing Steps"
P "With the keys as steps, click an empty step and it gets the note you played last. Click a step that has a note to leave it out, and again to bring it back. The step now playing shows against the others."

H2 "Recording"
P "Click REC while the sequence plays, and play the keys or a MIDI keyboard. Each note goes on the nearest step, for as long as you hold it, in place of the note that was there. Click REC again when you are done."

H2 "Step Recording"
P "With the sequence stopped, right-click REC (STEP REC.)."
Bullet "A key or a MIDI note: puts that note on this step, and goes to the next."
Bullet "REC: empties this step, and goes to the next."
Bullet "< and >: go to the first step of another page."
Bullet "FUNC: ends."

H2 "Up to 64 Steps"
P "A sequence is one run of 1 to 64 steps, each a sixteenth note. A new one has sixteen. The sixteen keys show sixteen of its steps at a time, which is called a page. A sequence of 64 steps is four pages long, but it is still one sequence: it plays from step 1 to step 64 before it comes round again, and every step has its own notes and its own knob movements. The original machine has sixteen steps; the controls below are for the longer ones."
Bullet "LENGTH: click it, go to a page with < and >, then click the key of the last step. Shorter works too: any length from 1 to 64."
Bullet "DOUBLE: right-click LENGTH. The sequence is now twice as long, and the second half starts as a copy of the first, knob movements included. Good for a variation. If that would be more than 64, it does nothing."
Bullet "< and >: choose the page, steps 1 to 16, 17 to 32, 33 to 48 or 49 to 64. The light under its number shows it. The page that is playing blinks."
Bullet "Right-click < or >: the page follows the step that is playing. Right-click again, or click an arrow, to stay on one page."

H2 "Leaving Steps Out"
P "Right-click play (ACT. STEP). The keys show which steps play, and a click leaves one out. The sequence closes over the gap and gets shorter, so with two steps left out of sixteen it is fourteen long. Right-click play again when you are done. FUNC and key 15 bring every step back."

H2 "Order and Gates"
Bullet "BOUNCE (FUNC, then key 11): the sequence goes forwards, then backwards. Default off."
Bullet "STOCH. (FUNC, then key 12): it plays its steps in any order. Default off."
Bullet "GATE LONG (FUNC, then key 10): on, the default, notes last as long as they were written. Off, each is a short tap."
Bullet "RANDOMIZE NOTE (FUNC, then key 7): gives the notes other pitches by chance. In an empty sequence it fills every step."

# -- 8. Scales and Tuning --------------------------------------------------------------
H1 "8. Scales and Tuning"
Bullet "SCALE: FUNC, key 1, then a key from 3 to 16. The same key again switches it off. Default off. The keys and the notes then keep to the scale."
Bullet "TONIC: FUNC, key 2, then a key from 1 to 12, for A up to G#. It is the note the scale starts on. Default C. It does nothing without a scale."
P "Click FUNC to end either."
$table3 = @(
    @("3", "Chromatic", "10", "Lydian"),
    @("4", "Major", "11", "Exotic 1"),
    @("5", "Minor", "12", "Exotic 2"),
    @("6", "Harmonic Minor", "13", "Japanese"),
    @("7", "Melodic Minor", "14", "Minor Pentatonic"),
    @("8", "Dorian", "15", "Major Pentatonic"),
    @("9", "Phrygian", "16", "Chromatic Reverse")
)
Table @("Key", "Scale", "Key", "Scale") $table3 @(40, 176, 40, 176)
P "MICROTUNING EDIT tunes single notes. Click FUNC, then key 3. Click a key, then turn AMOUNT, which now tunes that note in every octave, up to 100 cents down or up. Click FUNC to end. FUNC and key 4 puts all the notes back."

# -- 9. Knobs That Move ----------------------------------------------------------------
H1 "9. Knobs That Move"
P "The sequence can remember ten knobs for every step: RATIO, MOD, FOLD, ATTACK, RELEASE, SHAPE, TIME, both CUTOFF knobs and AMOUNT. This is called motion."

H2 "Recording Movements"
Bullet "Click REC and let the sequence play."
Bullet "Turn a knob. Its movement is written down for once round the whole sequence, up to 64 steps, from where you began."
Bullet "Listen, and do the same with another knob if you like."
Bullet "Click REC again so that nothing more is recorded."
P "The knobs glide from step to step."
P "A step that has nothing recorded for a knob leaves it where you set it. If you turn a knob while its movement plays, you hear your hand until the next step that has something recorded."

H2 "Steps with Their Own Settings"
P "With the keys as steps, right-click a step. The knobs are now for that step alone. Turn any of them, then right-click the step again to let it go. Use FOLD in this way to pick out one note."

H2 "Switching Off and Clearing"
Bullet "MOTION ON/OFF: FUNC, then key 13. With it off, the knobs stay where you set them, and the movements are kept for later. Default on. Recording a new movement switches it on again."
Bullet "CLEAR MOTION: FUNC, then key 14."
P "There is no undo. Copy the sequence with WRITE before you try something drastic."

# -- 10. Playing and Tempo -------------------------------------------------------------
H1 "10. Playing and Tempo"

H2 "In a DAW"
P "The sequence plays when the DAW plays, at its tempo and its place in the song. Click play to rest it while the song goes on, and again to bring it back in time."
P "To use the machine's own CLOCK instead, click the word SYNC above the sockets and untick Follow the DAW's tempo. It then still starts and stops with the DAW, but always from the first step."

H2 "In the Standalone"
P "Play starts the sequence from its first step, at its own CLOCK, and stops it. It always opens stopped."

H2 "Tempo"
P "CLOCK: 56 to 240 BPM, default 120. The CLOCK pin makes this faster or slower, but only while the machine keeps its own time. While it follows your DAW, CLOCK shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
P "If MIDI clock arrives, the sequence follows it instead of the DAW or CLOCK."

# -- 11. The Sockets -------------------------------------------------------------------
H1 "11. The Sockets"
Bullet "SYNC IN: a pulse moves the sequence on, in place of any other clock. The machine still has to be playing."
Bullet "SYNC OUT: gives pulses while the sequence plays, to keep another instrument in step. They are always even, without any swing."
Bullet "PHONES: the whole sound."
P "Both SYNC sockets use one pulse for every second step. If the other instrument needs a pulse for every step, click the word SYNC above the sockets and choose it under SYNC sockets."
Bullet "CV-IN: a signal from another instrument, for the pins of the CV-IN block."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments."

# -- 12. MIDI --------------------------------------------------------------------------
H1 "12. MIDI"
Bullet "Notes on any MIDI channel play it, one at a time. Middle C is C4, note 60."
Bullet "A note you hold plays instead of the sequence. Let go, and the sequence goes on."
Bullet "The pitch wheel bends by up to 2 semitones. Velocity makes no difference."

# -- 13. Presets and Saving ------------------------------------------------------------
H1 "13. Presets and Saving"
P "Your DAW project saves everything: the sixteen sequences with their movements, the cables, the scale and tuning, and the sound. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, every sequence included. It does not start or stop the sequence. Save your own work as a preset first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sound and sequence, Save as new, Delete, and Show preset folder."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "Look at the cables of each to see how it is done. The tempo is used only when the sequence is not following your DAW."
$table4 = @(
    @("Glass Stairs", "112 BPM", "Clear, short notes"),
    @("Self Winding", "96 BPM", "The right function goes round by itself"),
    @("Hollow Log", "118 BPM", "A drum of wood"),
    @("Two Doors", "104 BPM", "Both gates at work"),
    @("Lost Property", "124 BPM", "WOGGLE changes RATIO"),
    @("Slow Weather", "70 BPM", "Slow swells in a large room"),
    @("Every Third", "132 BPM", "Every third note is different"),
    @("Cicadas", "90 BPM", "Quick, buzzing tones"),
    @("Cellar Bass", "120 BPM", "A dry bass"),
    @("Tea Garden", "100 BPM", "A Japanese scale, in any order"),
    @("Pendulum", "108 BPM", "Forwards and backwards, with BOUNCE"),
    @("Rusty Gate", "126 BPM", "Harsh and clanging"),
    @("Uneven Floor", "116 BPM", "WOGGLE moves the clock. For this, untick Follow the DAW's tempo"),
    @("Lighthouse", "80 BPM", "Slow and wide"),
    @("Tin Birds", "138 BPM", "Quick chirps")
)
Table @("Preset", "Tempo", "What it is") $table4 @(110, 62, 260)

# -- 14. In Omega Rack -----------------------------------------------------------------
H1 "14. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "Follow the DAW's tempo, in the menu you get from the word SYNC, means the rack's tempo, in the Standalone too. With it off, the machine keeps its own tempo, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 15. Automation Reference ----------------------------------------------------------
H1 "15. Automation Reference"
P "These can be automated from your DAW, by their names on the panel:"
Bullet "The sound: every knob, the tuning, Scale, Tonic, Octave and a Microtune for each of the twelve notes."
Bullet "The sequence: Sequence, Chain, Play / Stop, Record, Step Mode, Step Order, Long Gates, Sync To Host, Sync Pulse Every and the clock."
Bullet "The first cable of every input."
P "Movements recorded on the panel (Knobs That Move) are another way to do this. They belong to the sequence, so they work in the Standalone too."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
