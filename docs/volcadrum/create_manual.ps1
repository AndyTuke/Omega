$ErrorActionPreference = "Stop"
# Builds "Omega Volca Drum User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/volcadrum/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).volcadrum.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.volcadrum -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Six-Part Digital Percussion")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a drum machine that makes every sound from scratch. It has six parts, and each is two layers: a simple wave or some noise, with something that moves its pitch and something that shapes its loudness. All six can go through a wave guide, a tube or a string that rings when it is hit."
P "Steps can be left to chance, cut into slices or accented, and every part can go round in its own time."

Pic "The front panel." "volcadrum.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has a main stereo output. In a DAW, its sounds can also have outputs of their own; see Separate Outputs. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A beat plays, in time with your song. In the Standalone, click the play button (the triangle) on the panel instead."
Bullet "Try the presets: click the > arrow at the top of the window. Each has its own drums and beat."
Bullet "Click FUNC, then a key from 1 to 6, to choose a part. Turn PITCH, MOD AMOUNT and EG RELEASE to change it."
Bullet "Click EDIT/STEP so that it goes dark. Then click LAYER 1/2 for the other layer, and turn its LEVEL up."
Bullet "Turn SEND up, and then the three WAVE GUIDE knobs."
Bullet "Click EDIT/STEP so that it lights, and click the keys to put the part on steps or take it off."
Bullet "Click REC and turn a knob while it plays, and the movement is recorded."

H2 "One Mouse Instead of Two Hands"
P "On the hardware you often hold one thing down while you press or turn another. With one mouse you never have to. What you would hold stays down by itself here:"
$hands = @(
    @("Hold FUNC and press a button", "Right-click the button. Or click FUNC, which lights, and then the button"),
    @("Hold FUNC and press a key", "Click FUNC, then the key. FUNC goes out by itself after that one use"),
    @("Hold a step and turn VALUE or a knob", "With EDIT/STEP lit, right-click the step. VALUE is then its chance, or its slices or accent after SLICE or ACCENT, and the other knobs that can be recorded set that step alone. Right-click it again to let go"),
    @("Hold MUTE and press parts", "Click MUTE, then the keys of the parts, as many as you like. Key 16 brings them all back. Click MUTE again when you have finished"),
    @("Hold FUNC and press play, REC, STEP JUMP or MUTE, then a key", "Right-click the button, then click the key: LOAD PRG., SAVE PRG., LOAD KIT or SAVE KIT"),
    @("Hold one key and press another, for several programs in a row", "Load the first one. Then right-click play (LOAD PRG.) and right-click the key of the last")
)
Table @("With two hands", "With one mouse") $hands @(162, 270)
P "Only one step can be held at a time. It is also let go when you turn to another page or give the keys another job. Wherever this manual says right-click a button or a key, a click with your computer's Shift key held does the same."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "The knobs for a layer: SELECT, LEVEL, PITCH, MOD AMOUNT and RATE, EG ATTACK and RELEASE, and SEND. The drawings show the choices of SELECT."
Bullet "WAVE GUIDE: DECAY, BODY and TUNE, for all parts."
Bullet "SWING, TEMPO and VOLUME."
Bullet "The display shows words and values."
Bullet "Buttons on the left: EDIT/STEP, ACT. STEP and LAYER 1/2. On the right: STEP JUMP, MUTE, play, REC and FUNC."
Bullet "Foot: sixteen keys. The small lights under them show the chosen part and what is switched on."
P "The power button, the DC 9V and USB connectors and the MIDI IN socket are only for show."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "The display shows the values of the sound as 0 to 255. The status bar shows them as percentages, or in their own units."
Bullet "The mouse wheel over the display chooses another part. A click on it opens a menu with the settings for tempo and the SYNC sockets."

H2 "EDIT/STEP"
P "This button changes what five controls do, so look at it first when something surprises you:"
$table1 = @(
    @("Keys 1 to 16", "1 to 6 play the parts", "The steps of the chosen part"),
    @("SELECT", "The kind of sound", "PARAM: what VALUE is for"),
    @("LEVEL", "The layer's loudness", "VALUE"),
    @("ACT. STEP", "ACT. STEP", "SLICE"),
    @("LAYER 1/2", "LAYER 1/2", "ACCENT")
)
Table @("Control", "Dark, for the sound", "Lit, for the steps") $table1 @(112, 160, 160)

H2 "FUNC"
P "Many buttons and keys have a second job, printed by them. Click FUNC, and it lights; the next button or key you click does its second job, and FUNC goes out. For the buttons on the right there is a short cut: right-click the button. The keys always need FUNC."
$table2 = @(
    @("STEP JUMP", "LOAD KIT: then a key for the kit"),
    @("MUTE", "SAVE KIT: then a key for the place"),
    @("Play", "LOAD PRG.: then a key for the program"),
    @("REC", "SAVE PRG.: then a key for the place"),
    @("LENGTH", "DOUBLE: makes the sequence twice as long"),
    @("Keys 1 to 6", "Choose a part without playing it"),
    @("Key 7", "COPY: then the key of the part to copy it to"),
    @("Key 8", "CHOKE: then the keys of the parts that cut one another off"),
    @("Key 9", "RANDOMIZE LAYER: a sound by chance"),
    @("Key 10", "RANDOMIZE PATTERN: steps, slices and accents by chance for the part"),
    @("Key 11", "WAVE GUIDE MODEL: tube or string"),
    @("Key 12", "MOTION, on or off: whether knobs are recorded and played"),
    @("Keys 13 and 14", "MOTION CLEAR: the part's recorded knobs; everyone's"),
    @("Key 15", "CLEAR PART: the part's steps and recorded knobs"),
    @("Key 16", "CLEAR ALL: every part's steps and recorded knobs")
)
Table @("After FUNC", "What it does") $table2 @(110, 322)

H2 "Separate Outputs"
P "In a DAW, each of the six parts can have a stereo output of its own, so that you can mix it and give it effects by itself. The OUTPUTS button is in the bar above the panel, left of the preset name. Click it to change between two settings:"
Bullet "OUTPUTS: MIX: everything plays in the main stereo output. This is the default."
Bullet "OUTPUTS: SEPARATE: every sound whose own output is switched on in the DAW leaves the mix and plays there instead, as loud as it was in the mix and with the same pan."
P "Switch on or add the plugin's extra outputs in the way your DAW does it. With the VST3, a sound whose output is off in the DAW stays in the mix. With the CLAP, all the outputs are always on, so at SEPARATE every sound leaves the mix."
P "Any effect on the whole mix, such as a distortion or a filter, is not heard in the separate outputs. Any reverb or send effect stays in the main output."
P "Your project remembers the setting, and presets do not change it. Projects made before this button was there open at MIX."
P "The button is not in the Standalone or in Omega Rack. The rack has OWN OUT for each of its channels instead."

# -- 5. Making the Sound ---------------------------------------------------------------
H1 "5. Making the Sound"
P "Choose a part first: FUNC, then a key from 1 to 6. For SELECT, LEVEL and LAYER 1/2, EDIT/STEP has to be dark."

H2 "The Two Layers"
P "LAYER 1/2 goes from layer 1 to layer 2 to both at once. With both, the knob you turn sets the two to the same value."
P "SELECT steps through 45 kinds of sound, made of three choices. The lights by the drawings show them."
Bullet "The source: sine, saw, noise with its low end cut, noise with its high end cut, or a narrow band of noise."
Bullet "What moves the pitch: a fall or rise at the start, a steady wobble, or chance."
Bullet "The shape: straight, curved, or four quick peaks, as in a hand clap."

H2 "The Knobs of a Layer"
Bullet "LEVEL: 0 to 100%. Layer 1 starts at 80%, and layer 2 at 0%."
Bullet "PITCH: 20.6 Hz to 10.5 kHz, about nine octaves. For noise it moves the filter. Default 20%."
Bullet "MOD AMOUNT: how far the pitch moves, up to 72 semitones either way. -100 to +100%, default 0%."
Bullet "MOD RATE: how quickly. 0 to 100%, default 50%."
Bullet "EG ATTACK: how long the sound takes to rise. 0 to 100%, from 0.7 milliseconds to 2 seconds. Default 0%. With the four peaks, it is the gap between them."
Bullet "EG RELEASE: how long it takes to die away. 0 to 100%, from 6 milliseconds to 5 seconds. Default 40%."
P "SEND is for the whole part: how much of it goes to the wave guide. 0 to 100%, default 0%."

H2 "More for the Part"
P "With EDIT/STEP lit, SELECT is PARAM and LEVEL is VALUE. While you are not holding a step, PARAM chooses one of these for the part and VALUE sets it:"
$table3 = @(
    @("BIT", "Fewer bits and a lower rate, for a rough sound", "0 to 100%, 0%"),
    @("FLD", "Folds the wave over, for more edge", "0 to 100%, 0%"),
    @("DRV", "Distortion", "0 to 100%, 0%"),
    @("PAN", "Left to right", "-100 to +100%, 0%"),
    @("GAN", "How loud the part is", "0 to 100%, 70%"),
    @("QPI", "PITCH goes in semitones", "Off or on, off")
)
Table @("Display", "What it does", "Range and default") $table3 @(60, 232, 140)

H2 "The Wave Guide"
P "This is one ringing body for all six parts. How much each part strikes it is its SEND."
Bullet "DECAY: how long it rings. 0 to 100%, from 0.04 to 12 seconds. Default 40%."
Bullet "BODY: how bright and lively it is. 0 to 100%, default 60%."
Bullet "TUNE: its pitch. 0 to 100%, from 5 Hz, which is an echo, to 2 kHz. Default 50%."
Bullet "MODEL: FUNC, then key 11. Tube, the default, or string."

H2 "Choke"
P "Parts that choke one another never sound together, like an open and a closed hi-hat. Click FUNC, then key 8, and then the keys of those parts. If two fall on the same step, the one with the lower number plays."

H2 "Kits and Volume"
P "A kit is the sound of all six parts with the wave guide and the chokes. There are sixteen."
Bullet "LOAD KIT: right-click STEP JUMP, then a key."
Bullet "SAVE KIT: right-click MUTE, then a key. Unlike the steps, changes to a kit are not kept in its place until you do this."
P "VOLUME: 0 to 100%, default 50%."

# -- 6. Programs and Steps -------------------------------------------------------------
H1 "6. Programs and Steps"
P "A program is a sequence for all six parts, with its recorded knobs and the number of its kit. There are sixteen. The steps you change are kept at once."

H2 "Choosing and Copying"
Bullet "LOAD PRG.: right-click play, then a key. While one plays, the new one starts when it comes to its end. Its kit comes with it."
Bullet "SAVE PRG.: right-click REC, then the key to copy to. It replaces what was there."
Bullet "To play several in a row: choose the first one, right-click play (LOAD PRG.), then right-click the key of the last one. They play one after another, and then begin again. The panel stays with the first one, and nothing is recorded meanwhile. To end it, choose a program in the usual way. They all use the present kit."
P "A new instrument has a plain beat of sixteen steps in program 1. The others have none."

H2 "Writing Steps"
P "Click EDIT/STEP so that it lights. The sixteen keys are now the steps of the chosen part, a page of sixteen at a time. Click a key to switch its step on or off. The step now playing shows against the others. With EDIT/STEP dark, keys 1 to 6 play the parts."

H2 "Recording"
P "Click REC while the sequence plays, and play the keys or a MIDI keyboard. What you play goes on the nearest step, and is added to what is there. Click REC again when you are done."

H2 "Up to 64 Steps"
P "A sequence is one run of 1 to 64 steps, each a sixteenth note. A new one has sixteen. The sixteen keys show sixteen of its steps at a time, which is called a page. A sequence of 64 steps is four pages long, but it is still one sequence: it plays from step 1 to step 64 before it comes round again, and every step has its own notes and its own knob movements. The original machine has sixteen steps; the controls below are for the longer ones."
Bullet "LENGTH: click it, go to a page with < and >, then click the key of the last step. The display shows LENGTH and the number of steps. Shorter works too: any length from 1 to 64."
Bullet "DOUBLE: right-click LENGTH. The sequence is now twice as long, and the second half starts as a copy of the first, knob movements included. Good for a variation. If that would be more than 64, it does nothing, and the display shows TOO LONG."
Bullet "< and >: choose the page, steps 1 to 16, 17 to 32, 33 to 48 or 49 to 64. The light under its number shows it. The page that is playing blinks."
Bullet "Right-click < or >: the page follows the step that is playing. Right-click again, or click an arrow, to stay on one page."

H2 "Chance, Slices and Accents"
P "Right-click a step to hold it. The display shows its number. PARAM (SELECT) now chooses one of three things, and VALUE (LEVEL) sets it for that step. Right-click the step again to let it go."
Bullet "PROB: how likely the step is to play. 0 to 100%, default 100%. The chances fall the same way each time you play the song."
Bullet "SLICE: cuts the step into 2 to 16 quick hits."
Bullet "ACC: how much louder it is."
P "For the last two there is a quicker way. With EDIT/STEP lit, click ACT. STEP (SLICE) or LAYER 1/2 (ACCENT), and click the keys of the steps you want. Click the button again when you are done. The step has to be on for you to hear any of them."

H2 "Parts of Different Lengths"
P "With EDIT/STEP dark, click ACT. STEP. The keys show which steps of the chosen part play, and a click leaves one out. That part closes over the gap and comes round sooner than the others, so the beat keeps changing. Click ACT. STEP again when you are done."

H2 "Jumping and Mutes"
Bullet "STEP JUMP: click it, then keys while the sequence plays. It goes to that step and on from there. Click it again when you are done."
Bullet "MUTE: click it, then keys 1 to 6. A lit key is heard, and a dark one is silent. Key 16 lets them all back in. Click MUTE again when you are done."

H2 "Chance and Copies"
Bullet "RANDOMIZE LAYER and RANDOMIZE PATTERN: FUNC, then key 9 or 10. They replace the chosen part's sound or steps."
Bullet "COPY: FUNC, then key 7, then a key from 1 to 6. That part gets the chosen one's sound, steps and recorded knobs."

# -- 7. Knobs That Move ----------------------------------------------------------------
H1 "7. Knobs That Move"
P "The sequence can remember these knobs for every step: PITCH, MOD AMOUNT, MOD RATE, EG ATTACK and EG RELEASE for both layers of each part, its SEND, and the wave guide's DECAY, BODY and TUNE. This is called motion."

H2 "Recording Movements"
Bullet "Click REC and let the sequence play."
Bullet "Turn a knob. Its movement is written down for once round the whole sequence, up to 64 steps, from where you began."
Bullet "Listen, and do the same with another knob if you like."
Bullet "Click REC again so that nothing more is recorded."
P "The knobs jump from step to step. With MOTION off (FUNC, then key 12), nothing is recorded and nothing recorded plays."
P "A step that has nothing recorded for a knob leaves it where you set it. If you turn a knob while its movement plays, you hear your hand until the next step that has something recorded."

H2 "Steps with Their Own Settings"
P "With EDIT/STEP lit, right-click a step. The knobs are now for that step alone. Turn any of them, then right-click the step again to let it go. Switch QPI on and use PITCH in this way to write a tune."

H2 "Clearing"
P "MOTION CLEAR: FUNC, then key 13 for the chosen part, or key 14 for all. There is no undo. Copy the program with SAVE PRG. before you try something drastic."

# -- 8. Playing and Tempo --------------------------------------------------------------
H1 "8. Playing and Tempo"

H2 "In a DAW"
P "The sequence plays when the DAW plays, at its tempo and its place in the song. Click play to rest it while the song goes on, and again to bring it back in time."
P "To use the machine's own TEMPO instead, click the display and untick Follow the DAW's tempo. It then still starts and stops with the DAW, but always from the first step."

H2 "In the Standalone"
P "Play starts the sequence from its first step, at its own TEMPO, and stops it. It always opens stopped."

H2 "Tempo and Swing"
Bullet "TEMPO: 10 to 600 BPM, default 120. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
Bullet "SWING: to the right, every second step comes late; to the left, early. -50 to +75%, default 0%."
P "If MIDI clock arrives, the sequence follows it instead of the DAW or TEMPO."

# -- 9. The Sockets --------------------------------------------------------------------
H1 "9. The Sockets"
Bullet "SYNC IN: a pulse moves the sequence on, in place of any other clock. The machine still has to be playing."
Bullet "SYNC OUT: gives pulses while the sequence plays, to keep another instrument in step. They are always even, without any swing."
Bullet "PHONES: the whole sound, in stereo."
P "Both SYNC sockets use one pulse for every second step. If the other instrument needs a pulse for every step, click the display and choose it under SYNC sockets."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments."

# -- 10. MIDI --------------------------------------------------------------------------
H1 "10. MIDI"
P "Six notes play the six parts, on any MIDI channel. The first is C2 when middle C is C4; some DAWs call it C1, so go by the number."
$table4 = @(
    @("1", "36 (C2)", "4", "39 (D#2)"),
    @("2", "37 (C#2)", "5", "40 (E2)"),
    @("3", "38 (D2)", "6", "41 (F2)")
)
Table @("Part", "Note", "Part", "Note") $table4 @(72, 144, 72, 144)
Bullet "Any other note plays a part too, if it comes on MIDI channels 1 to 6: channel 1 plays part 1, and so on. On other channels it does nothing."
Bullet "A harder key makes a louder hit."

# -- 11. Presets and Saving ------------------------------------------------------------
H1 "11. Presets and Saving"
P "Your DAW project saves everything: the sixteen programs with their movements, the sixteen kits, and the settings. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, every sequence included. It does not start or stop the sequence. Save your own work as a preset first if you want to keep it. A factory preset or Init also puts the sixteen first kits back."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sound and sequence, Save as new, Delete, and Show preset folder."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "They use the first fifteen kits, which have the same names. The sixteenth, Clean Slate, is plain. First Light has a variation in program 2. The tempo is used only when the sequence is not following your DAW."
$table5 = @(
    @("First Light", "112 BPM", "A plain kit to start from"),
    @("Glass Bottles", "104 BPM", "Glassy taps through a string"),
    @("Rust Belt", "126 BPM", "Rough and distorted"),
    @("Pocket Tabla", "98 BPM", "Hand drums, over 56 steps"),
    @("Circuit Rain", "120 BPM", "Parts that drift against one another"),
    @("Heavy Water", "82 BPM", "Slow, low and deep"),
    @("Paper Tiger", "132 BPM", "Dry and light"),
    @("Night Factory", "134 BPM", "Fast and mechanical"),
    @("Marble Run", "108 BPM", "Five parts of different lengths, all in one scale"),
    @("Bad Wiring", "140 BPM", "Fast and broken"),
    @("Long Corridor", "94 BPM", "The wave guide as an echo"),
    @("Wooden Spoons", "116 BPM", "Woody taps, over 48 steps"),
    @("Deep Six", "122 BPM", "Deep drums"),
    @("Tin Angels", "100 BPM", "Thin, ringing metal"),
    @("Slow Machines", "88 BPM", "Slow and heavy")
)
Table @("Preset", "Tempo", "What it is") $table5 @(110, 62, 260)

# -- 12. In Omega Rack -----------------------------------------------------------------
H1 "12. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "Follow the DAW's tempo, in the menu you get from the display, means the rack's tempo, in the Standalone too. With it off, the machine keeps its own tempo, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot. Only with the slot set to all channels do other notes choose a part by their channel."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 13. Automation Reference ----------------------------------------------------------
H1 "13. Automation Reference"
P "These can be automated from your DAW, by their names on the panel:"
Bullet "The sound: the knobs of each part and layer, the wave guide, Swing and Volume."
Bullet "The sequence: Sequence, Chain, Play / Stop, Record, Step Mode, a Mute for each part, Sync To Host, Sync Pulse Every and Tempo. Changing Sequence from the DAW does not change the kit."
P "Movements recorded on the panel (Knobs That Move) are another way to do this. They belong to the sequence, so they work in the Standalone too."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
