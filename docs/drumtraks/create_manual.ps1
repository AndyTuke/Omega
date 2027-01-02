$ErrorActionPreference = "Stop"
# Builds "Omega Drumtraks User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/drumtraks/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).drumtraks.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.drumtraks -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Digital Drum Machine")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a drum machine with thirteen sounds, after a digital one of 1983. You write a pattern by playing it: the pattern goes round and round, and what you play on the keys is added to it, each time a little more. Patterns are then put one after another in a song."
P "There is room for 99 patterns and 99 songs. A new one comes with 16 patterns and a song, so there is something to hear at once."
P "Six channels share the thirteen sounds, and each channel has its own circuit, worked out from the original's. The recordings, the patterns and the songs are our own."

Pic "The front panel." "drumtraks.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has a main stereo output. In a DAW, its sounds can also have outputs of their own; see Separate Outputs. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. Pattern 00 plays, in time with your song. In the Standalone, click RUN/STOP instead."
Bullet "Click the black keys in the bottom row to play the drums."
Bullet "Right-click a drum for an accented, louder hit."
Bullet "Click SNARE, then turn TUNING in the group on the left. The snare goes up or down."
Bullet "For another pattern, click two figures on the number keys, for example 0 and 6. It starts when the one that plays comes to its end."
Bullet "To hear the song, click the key beside SELECT SONG FUNCTIONS. To go back to patterns, click the key beside SELECT PATTERN FUNCTIONS."
Bullet "Try the presets: click the > arrow at the top of the window. They change the sound and leave the patterns alone."
Bullet "When you want to write a pattern of your own, go to Recording a Pattern."
P "If nothing plays with your DAW, click RUN/STOP once."

H2 "One Mouse Instead of Two Hands"
$table1 = @(
    @("Hold ACCENT and press a drum", "Right-click the drum"),
    @("Press both arrow keys together", "Right-click one of them, and hold it")
)
Table @("With two hands", "With one mouse") $table1 @(182, 250)

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Top left: CASSETTE, which now has to do with presets, and TEMPO."
Bullet "Top middle: the song functions, the two displays with the number keys, and the pattern functions."
Bullet "Top right: METRONOME VOLUME and MASTER VOLUME."
Bullet "Foot: VOLUME and TUNING for one drum at a time, RUN/STOP, ACCENT and the thirteen drums."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel."
Bullet "Keys: click."
Bullet "The number keys: most numbers have two figures, so for 6 click 0 and 6. The left arrow key is one less, and the right arrow key one more. You can also click the left or right half of a display."
Bullet "The two SELECT keys: each click goes to the next function in the list, and its lamp comes on. After the last you are at the first again."
P "The whole panel goes dark for a moment whenever a pattern begins. That is not a fault: it shows you the time."

H2 "Separate Outputs"
P "In a DAW, each of the six channels (Bass, Snare / Rim, Toms, Cymbals, Hi-Hat and Percussion) can have a stereo output of its own, so that you can mix it and give it effects by itself. The OUTPUTS button is in the bar above the panel, left of the preset name. Click it to change between two settings:"
Bullet "OUTPUTS: MIX: everything plays in the main stereo output. This is the default."
Bullet "OUTPUTS: SEPARATE: every sound whose own output is switched on in the DAW leaves the mix and plays there instead, as loud as it was in the mix and with the same pan."
P "Switch on or add the plugin's extra outputs in the way your DAW does it. With the VST3, a sound whose output is off in the DAW stays in the mix. With the CLAP, all the outputs are always on, so at SEPARATE every sound leaves the mix."
P "Any effect on the whole mix, such as a distortion or a filter, is not heard in the separate outputs. Any reverb or send effect stays in the main output."
P "Your project remembers the setting, and presets do not change it. Projects made before this button was there open at MIX."
P "The button is not in the Standalone or in Omega Rack. The rack has OWN OUT for each of its channels instead."

# -- 5. The Sounds ---------------------------------------------------------------------
H1 "5. The Sounds"

H2 "Playing the Drums"
P "Click a key, or play your MIDI keyboard. These notes work on any MIDI channel."
$table2 = @(
    @("BASS", "35, 36", "1", "13", "7"),
    @("SNARE", "38, 40", "2", "13", "8"),
    @("RIM", "37", "2", "11", "8"),
    @("TOM1", "41, 43", "3", "12", "8"),
    @("TOM2", "45, 47", "3", "12", "4"),
    @("CRASH", "49", "4", "15", "8"),
    @("RIDE", "51", "4", "14", "8"),
    @("CLOSED hi-hat", "42, 44", "5", "10", "8"),
    @("OPEN hi-hat", "46", "5", "10", "8"),
    @("CLAPS", "39", "6", "12", "8"),
    @("TAMB, tambourine", "54", "6", "11", "8"),
    @("COWBELL", "56", "6", "10", "6"),
    @("CABASA", "58, 69", "6", "11", "8")
)
Table @("Drum", "MIDI notes", "Channel", "Volume", "Tuning") $table2 @(122, 100, 70, 70, 70)
P "The last two columns are the settings of a new one."
P "Drums on the same channel cut each other off. A closed hi-hat ends an open one, but a cowbell also ends the claps, and TOM2 ends TOM1. If two of them fall on the same moment, you hear only one."
P "From MIDI, how hard you play sets how loud the drum is, in place of VOLUME. MIDI notes have no accents."

H2 "Volume and Tuning"
P "The two knobs at the left are for one drum at a time: the one whose key you clicked last. Both go from 0 to 15. Turn one, and the left display shows the value for a moment. Point at it, and the status bar also names the drum."
Bullet "VOLUME: how loud the drum is. At 0 it is silent, with an accent too."
Bullet "TUNING: how high it is. A drum tuned down is also longer. The bass drum and the toms get duller as they go down."
P "Playing a drum from MIDI does not give it the knobs. Click its key for that."
P "An accent makes a drum louder than its VOLUME says. On a quiet drum you hear the difference more than on a loud one."

H2 "The Other Two Knobs"
Bullet "METRONOME VOLUME: the click you hear while you record. Default halfway."
Bullet "MASTER VOLUME: everything. Default three quarters. The highest settings add a little distortion."

# -- 6. Choosing and Playing Patterns --------------------------------------------------
H1 "6. Choosing and Playing Patterns"
P "RUN/STOP starts and stops the machine, and its lamp shows that it plays. The lamp at PATTERN# means that a pattern plays, and the one at SONG# a song."
P "To choose a pattern, go to PATTERN# and click its two figures, or an arrow key. If one is playing, the new one waits for its end."
P "There are patterns from 00 to 98. Number 99 is always empty: choose it to make the music stop at the end of the pattern. An empty pattern does not play, except while you record into it."

H2 "The Patterns It Comes With"
$table3 = @(
    @("00, 01", "A steady beat with a cowbell, and its answer with toms"),
    @("02, 03", "Claps, sixteenth notes on the hi-hat and a rim, and its answer"),
    @("04, 05", "Four on the floor with open hi-hats and a cabasa, and its answer with a snare fill"),
    @("06", "Two bars with a strong swing"),
    @("07", "A ride cymbal and a broken snare, with swing"),
    @("08", "Two bars at half speed"),
    @("09", "Toms everywhere"),
    @("10", "Cowbell, cabasa and rim, without a snare"),
    @("11", "Busy hi-hats, with a little swing"),
    @("12", "Four on the floor with claps"),
    @("13", "A snare roll that grows, for a fill"),
    @("14", "Toms going down, for a fill"),
    @("15", "One bass drum and a crash, for an ending")
)
Table @("Number", "What it is") $table3 @(62, 370)
P "Patterns 16 to 98 are empty."

# -- 7. Recording a Pattern ------------------------------------------------------------
H1 "7. Recording a Pattern"

H2 "Your First Pattern"
Bullet "If the lamp of RUN/STOP is on, click the key, so that it stands still."
Bullet "Go to PATTERN#, and click 1 and 6. Pattern 16 is empty, and one bar of 4/4 long."
Bullet "Click the key beside SELECT PATTERN FUNCTIONS once. The lamp moves to RECORD MODE."
Bullet "Click RUN/STOP. In a DAW, press play there too. You hear the metronome, four clicks to the bar, with a louder one where the pattern begins. There is no count-in, so just listen for a round."
Bullet "Play BASS with the metronome. It is part of the pattern at once, and comes back in the next round."
Bullet "Add the other drums, in as many rounds as you like. Right-click for an accent."
Bullet "Click RUN/STOP. That ends the recording, and the lamp goes back to PATTERN#."
Bullet "Click RUN/STOP again to hear it without the metronome."
P "Everything you record is added to what is there. If you play the same drum on the same place again, the new hit replaces the old one."
P "If it is too fast for you, record with a slower tempo: click SLOWER, or change your DAW's tempo. That does not change the pattern."
P "In a DAW, recording also ends when the song stops."

H2 "Adding to a Pattern While It Plays"
P "Click the key beside SELECT PATTERN FUNCTIONS while a pattern plays. You are now recording into that pattern, from that moment. RUN/STOP ends it."

H2 "Taking Out a Drum"
P "ERASE INSTRUMENT is the function after RECORD MODE. The right display shows Er."
Bullet "While you record, go to ERASE INSTRUMENT with the SELECT key."
Bullet "Hold down a drum's key while the pattern plays. Its hits are taken out for as long as you hold it; the other drums stay. Hold it for a whole round to take out all of them."
Bullet "Two more clicks on the SELECT key take you past ERROR CORRECT, back to RECORD MODE."
P "A MIDI note does the same as the key. The drums make no sound here when you play them."

H2 "Error Correct"
P "Everything you play is moved to the nearest place in time. ERROR CORRECT, the next function, says how far apart these places are. Choose with the arrow keys, also while you record."
$table4 = @(
    @("1-2", "Half note"),
    @("1-4", "Quarter note, one beat"),
    @("1-6", "Quarter note triplet"),
    @("1-8", "Eighth note"),
    @("1-12", "Eighth note triplet"),
    @("1-16", "Sixteenth note. This is the setting of an empty pattern"),
    @("1-24", "Sixteenth note triplet"),
    @("1-32", "Thirty-second note"),
    @("1-48", "Thirty-second note triplet"),
    @("1-96", "The finest there is: nearly as you played it")
)
Table @("Display", "Hits go to the nearest") $table4 @(92, 340)
P "It works on what you play from now on, and never changes what is there already. Each pattern has its own setting. So you can record the hi-hats at 1-16 and then a triplet fill at 1-12."

H2 "Sounds That Belong to a Pattern"
P "Normally all patterns use the VOLUME and TUNING knobs as they stand. But a pattern can keep settings of its own for a drum, for example a higher snare."
Bullet "With the machine standing still, go to RECORD MODE."
Bullet "Click the drum, set its VOLUME and TUNING, and click the drum again."
P "The hits of this drum that are already in the pattern keep these settings. So will every hit of it you record here later, each with the knobs as they stand at that moment. Afterwards the two knobs no longer change them."
P "Every drum you play here, by key or by MIDI, gets settings of its own, so do not try out drums in RECORD MODE while it stands still. To undo it, you have to erase the pattern."
P "Hits recorded from MIDI always keep their own volume and tuning, because each has its own loudness."

# -- 8. Changing a Pattern -------------------------------------------------------------
H1 "8. Changing a Pattern"
P "These functions come after ERROR CORRECT. Stop the machine first: while it records, the SELECT key goes only round the three functions for recording. All of them work on the pattern you have chosen."

H2 "Swing"
P "SWING% delays the second half of every beat, so that the pattern swings. The display shows how much of the beat the first half takes: 50 is straight, 54, 58, 62 and 66 swing more and more, and 70 is the most. 66 is close to triplets. Choose with the arrow keys; default 50."
P "It works only as the pattern plays, so you can change it at any time and nothing is lost. It needs a time signature with 4 as its second number."

H2 "Time Signature and Length"
P "These can be changed only while the pattern is empty, so set them before you record."
Bullet "TIME SIGNATURE: the left display shows the beats in a measure. Type two figures, 01 to 99. The right display shows what kind of note a beat is; choose 2, 4, 6, 8, 12, 16, 24 or 32 with the arrow keys. For 3/4, click 0 and 3. Default 4/4."
Bullet "# OF MEASURES: how many measures the pattern has. Type two figures, 01 to 99, or use the arrow keys. Default 1."
P "The metronome gives a click for each beat of the time signature."

H2 "Copying, and Making a Pattern Longer"
Bullet "Choose the pattern you want to copy."
Bullet "Go to COPY / APPEND TO. The display is empty."
Bullet "Type the two figures of the other pattern."
P "If the other pattern is empty, it becomes a copy, with its swing and everything else. If there is something in it, the copy is put behind it, and it becomes longer. You are then at that other pattern."
P "A pattern can go behind itself. That is the way to turn one bar into two."

H2 "Erasing"
P "Go to ERASE PATTERN, and type the two figures of the pattern. It is erased with the second figure, without asking, and there is no undo. To get out without erasing anything, click the SELECT key instead."
P "An erased pattern is one bar of 4/4 again, without swing, and error correct is at 1-16."

# -- 9. Songs --------------------------------------------------------------------------
H1 "9. Songs"
P "A song is a list of up to 99 steps, numbered from 00. A step is a pattern, a change of volume or a change of tempo. Song 00 comes with twelve steps; the others are empty."

H2 "Playing a Song"
P "Click the key beside SELECT SONG FUNCTIONS. The lamp is at SONG#, and the left display shows the number of the song. Type two figures or use the arrow keys for another, and click RUN/STOP."
P "While it plays, the left display shows the step and the right one the pattern. The song goes round and round. If you choose another song meanwhile, it begins when this one comes to its end."
P "If you go from songs to patterns, or back, while it plays, the change is heard at once."

H2 "Building One"
P "This makes song 01: pattern 00 twice, 01 once, then 15 as an ending."
Bullet "Click the SELECT SONG key until the lamp is at SONG#. Click 0 and 1."
Bullet "Click the SELECT SONG key three times. The lamp is at BUILD MODE."
Bullet "Click ENTER. The lamp of PATTERN# under BUILD MODE comes on. The left display shows step 00, and the E at the right means the end of the song."
Bullet "Click 0, 0 and ENTER."
Bullet "Click 0, 0 and ENTER."
Bullet "Click 0, 1 and ENTER."
Bullet "Click 1, 5 and ENTER."
Bullet "Click 9, 9 and ENTER. Number 99 is always empty, so the song stops here. Leave this step out if you want the song to go round."
Bullet "Click ENTER once more, without a number. The song is done, and the lamp is back at SONG#."
Bullet "Click RUN/STOP."
P "In BUILD MODE the SELECT SONG key goes round these five: PATTERN#, VOL CHANGE, TEMPO CHANGE, INSERT and DELETE. ENTER without a number, at PATTERN#, always ends the building."

H2 "Changing a Song"
P "Choose the song, go to BUILD MODE and click ENTER. The arrow keys go from step to step. The right display shows the pattern, or U for a change of volume and T for a change of tempo."
$table5 = @(
    @("Use another pattern", "Go to the step, type the two figures, and click ENTER"),
    @("Add a step at the end", "Go to the step that shows E, type a pattern, and click ENTER"),
    @("Insert a step", "Go to the step that should come after it. SELECT SONG to INSERT, then ENTER. There is now an empty step; type a pattern and click ENTER"),
    @("Delete a step", "Go to it. SELECT SONG to DELETE, then ENTER")
)
Table @("To do this", "Click") $table5 @(110, 322)
P "After INSERT and DELETE you are back at PATTERN#."

H2 "Changes of Volume and Tempo"
P "A change gets a step of its own and takes no time. It is written over the step where you are, so make room with INSERT first, or put it at the end."
Bullet "VOL CHANGE: choose with the arrow keys, from 15 down to 15 up. This is added to the VOLUME of every drum, until the next change."
Bullet "TEMPO CHANGE: the same, from 15 steps slower to 15 faster. These are the steps of SLOWER and FASTER. It cannot be step 00."
Bullet "Click ENTER to put it in the song. You are then back at PATTERN#, at the next step."
P "The little hook before the number points up for more and down for less."
P "Changes add up. If a song ends 3 louder than it began, it is 3 louder still in the second round, and so on. Put in the opposite change before the end to avoid this."
P "Changes of tempo do nothing while the machine follows your DAW."

H2 "A Song with Its Own Tempo"
Bullet "In BUILD MODE, go to step 00, and with SELECT SONG to TEMPO CHANGE. The display shows T000: the song has no tempo of its own, and uses the one the machine has."
Bullet "Click SLOWER or FASTER until the display shows the tempo you want."
Bullet "Click ENTER. To take it away again, click 0 instead of SLOWER or FASTER."
P "It is used when the song starts, unless the machine follows your DAW. SLOWER and FASTER still work while the song plays."

H2 "Copying and Erasing Songs"
P "These work as they do for patterns. ERASE SONG erases the song whose two figures you type, at once. COPY / APPEND TO copies the chosen song to the number you type, or puts it behind the song that is there."

# -- 10. The Memory --------------------------------------------------------------------
H1 "10. The Memory"
P "All patterns and songs share one memory, as big as the original's. Right-click an arrow key and hold it, and the left display shows how much is left, in percent. A new one shows 88."
P "It holds over three thousand hits, or about two thousand if each has its own volume and tuning. An accent takes no extra room. A step of a song takes half as much as a hit."
P "When the memory is full, the display shows FULL and the hit you played is not recorded. Erase a pattern you do not need."

# -- 11. Playing and Tempo -------------------------------------------------------------
H1 "11. Playing and Tempo"
P "Click the word TEMPO on the panel to change between two settings. Point at it, and the status bar says which one you have."
Bullet "The DAW's song: this is the default. The machine plays when your DAW plays, at its tempo and its place in the song. RUN/STOP rests it while the song goes on, and brings it back in time."
Bullet "Its own tempo: it still starts and stops with the DAW, but always from the beginning."
P "In the Standalone there is no song, so it uses its own tempo, and RUN/STOP starts and stops it. It always opens stopped, and always starts from the beginning."
P "SLOWER and FASTER set its own tempo, from 40 to 250 BPM, default 100. Hold one down to go on. Up to 84 they go by 1 BPM, and above that by larger steps. While you hold one, the display shows the tempo the machine is playing at, after a T. When the machine uses its own tempo, the status bar shows it while you point at the word TEMPO. When it follows your DAW, the status bar shows the DAW's tempo there instead."
P "If MIDI clock arrives, it follows that instead of both."

# -- 12. Presets and Saving ------------------------------------------------------------
H1 "12. Presets and Saving"
P "Your DAW project saves everything: all patterns and songs, the volume and tuning of every drum, the tempo and the other knobs. A preset holds the same things, so you can use them in another project."
P "A factory preset changes only the sound and the tempo: your patterns and songs stay. It also lets the machine follow the DAW again. Init, or a preset you saved yourself, brings its own patterns and songs and replaces yours, so save your work first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table6 = @(
    @("As It Left The Shop", "100", "The starting settings"),
    @("Low And Heavy", "88", "Most drums tuned down, and a loud bass drum"),
    @("Bright And Quick", "126", "Most drums tuned up"),
    @("Basement Tape", "112", "Everything low and dull, with quiet hi-hats"),
    @("Percussion Forward", "118", "Rim, toms, tambourine, cowbell and cabasa in front"),
    @("Hard Dance", "132", "Loud bass drum, claps, open hi-hat and ride")
)
Table @("Preset", "Tempo", "What it is") $table6 @(122, 62, 248)
P "The tempo is used only when the machine is not following your DAW."

H2 "SAVE and LOAD on the Panel"
P "On the original these keys worked a cassette recorder. SAVE on the panel now does the same as SAVE at the top of the window. LOAD does nothing; use the list at the top."
P "A project does not keep which function you were at. It opens at PATTERN#, or at SONG# if it was playing songs."

# -- 13. What Is Different from the Original -------------------------------------------
H1 "13. What Is Different from the Original"
Bullet "The drum sounds are not the original recordings. We made our own."
Bullet "It has one output for all drums, in place of six more for the single channels, and no sockets on the panel. In your DAW you cannot put an effect on the snare alone."
Bullet "It can follow your DAW's song."
Bullet "Projects and presets take the place of the cassette."
Bullet "VOLUME and TUNING of every drum can be automated."

# -- 14. In Omega Rack -----------------------------------------------------------------
H1 "14. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "The DAW's song means the rack's tempo, in the Standalone too. With its own tempo, it still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "Its sound goes to its slot's mixer channel. It has no sockets for cables on its panel."
P "See the Omega Rack manual for everything else."

# -- 15. Automation Reference ----------------------------------------------------------
H1 "15. Automation Reference"
P "Your DAW can automate these:"
Bullet "Volume and Tuning of each drum, for example Snare Volume and Snare Tuning."
Bullet "Tempo, 40 to 250 BPM, for its own tempo."
Bullet "Metronome Volume and Master Volume."
Bullet "Sync To Host: on to follow the DAW, off for its own tempo."
P "The patterns, the songs and the keys cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
