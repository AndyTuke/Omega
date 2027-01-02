$ErrorActionPreference = "Stop"
# Builds "Omega SP-12 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/sp12/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).sp12.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.sp12 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Sampling Drum Machine")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a drum machine that samples. It has 24 drum sounds, and places for eight of your own, which you record through its input or load from files. It follows a famous one of 1985, whose rough, punchy 12-bit sound is on a great many records."
P "You play beats on its eight large keys. It records them in short pieces called segments, and you put these one after another in a song. There is room for 100 segments and 100 songs, and a project starts with 16 segments and a song."
P "Its sound comes from the way it works. It reads a sound at about 26,000 values a second, with 12 bits each, and when you tune one it skips or repeats values without smoothing anything. Each of its eight channels then has its own filter, or none at all. We worked this out from the original circuit. The recordings, the segments and the song are our own."

Pic "The front panel." "sp12.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has a main stereo output. In a DAW, its sounds can also have outputs of their own; see Separate Outputs. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. Song 00 plays, in time with your project. In the Standalone, click RUN/STOP instead."
Bullet "Click the eight large keys to play the drums. Click SELECT, at the left of them, for the next eight sounds."
Bullet "Move a slider while it plays. The lamp at MIX means that the sliders are volumes, each for the key below it."
Bullet "Click the key beside TUNE/DECAY and MIX, so that the TUNE/DECAY lamp comes on. The sliders now tune the drums, and set the length of the cymbals."
Bullet "Click SONG/SEGMENT, so that the lamp at SEGMENT comes on. Type 0 and 6 on the number keys: you now hear segment 06 over and over. If you hear clicks with it, that is the metronome. Turn METRONOME VOLUME down."
Bullet "Drop a short sound file on one of the large keys. It now plays your sound."
Bullet "Try the presets: click the > arrow at the top of the window. They change the sound of the drums and leave your segments, songs and samples alone."
P "If nothing plays with your DAW, click RUN/STOP once."

H2 "One Mouse Instead of Two Hands"
$table1 = @(
    @("Hold TAP/REPEAT and a play key, for a roll", "Right-click the play key, and hold it"),
    @("Hold RECORD/EDIT and press RUN/STOP, to record", "Right-click RUN/STOP. Or click RECORD/EDIT, then RUN/STOP"),
    @("Hold ERASE and press play keys", "Click ERASE, which stays on until you click it again, then the play keys"),
    @("Hit a play key harder or softer", "Click lower on the key for harder, higher for softer. First switch on dynamic buttons, set-up 14")
)
Table @("With two hands", "With one mouse") $table1 @(182, 250)

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Top row: the four modules, SET-UP, CASSETTE/DISK, SYNC and SAMPLE, with their lists printed beside them, and the display with the number keys at the right."
Bullet "PROGRAMMING: SONG/SEGMENT, and eight keys with two jobs each. The word above a key is its job in a song, and the word below it its job in a segment."
Bullet "PERFORMANCE: the eight sliders, and under them the eight play keys with their four banks of sounds. TAP/REPEAT, RUN/STOP and RECORD/EDIT are beside them."
Bullet "Right: TEMPO, the arrows, ENTER, the number keys, MIX VOLUME and METRONOME VOLUME."

H2 "Using the Controls"
Bullet "Knobs and sliders: drag, or use the mouse wheel. Double-click to go back to the default."
Bullet "Keys: click. Hold an arrow key down to go on and on."
Bullet "Numbers: type all their figures, so for 6 type 0 and 6. If you have typed half a number wrong, click ENTER and start again."
Bullet "Questions: 9 is YES and 7 is NO, as printed under these keys."
Bullet "ENTER takes what the display shows and closes it."
Bullet "The modules: click SET-UP, CASSETTE/DISK, SYNC or SAMPLE to go in, and the same key again to come out. While you are in one, most keys outside it only beep."
P "A beep means that something cannot be done just now. Its loudness follows METRONOME VOLUME."
P "A slider does nothing until you move it, and then its setting jumps to where the slider is. So after a change of bank, the sliders do not show how the new sounds are set."

H2 "Separate Outputs"
P "In a DAW, each of the eight channels can have a stereo output of its own, so that you can mix it and give it effects by itself. The OUTPUTS button is in the bar above the panel, left of the preset name. Click it to change between two settings:"
Bullet "OUTPUTS: MIX: everything plays in the main stereo output. This is the default."
Bullet "OUTPUTS: SEPARATE: every sound whose own output is switched on in the DAW leaves the mix and plays there instead, as loud as it was in the mix and with the same pan."
P "Switch on or add the plugin's extra outputs in the way your DAW does it. With the VST3, a sound whose output is off in the DAW stays in the mix. With the CLAP, all the outputs are always on, so at SEPARATE every sound leaves the mix."
P "Any effect on the whole mix, such as a distortion or a filter, is not heard in the separate outputs. Any reverb or send effect stays in the main output."
P "Your project remembers the setting, and presets do not change it. Projects made before this button was there open at MIX."
P "The button is not in the Standalone or in Omega Rack. The rack has OWN OUT for each of its channels instead."

# -- 5. The Sounds ---------------------------------------------------------------------
H1 "5. The Sounds"

H2 "The Four Banks"
P "SELECT goes from one bank to the next, and a lamp shows which one the play keys have. The names are printed beside the keys. The last bank, USER 1 to USER 8, is empty until you fill it."
P "You can play all 32 sounds from MIDI at any time, whatever the bank."
$table2 = @(
    @("BASS 1, 2", "36, 38", "1"),
    @("SNARE 1, 2", "40, 41", "5"),
    @("EL SNARE 1, 2", "43, 45", "4"),
    @("RIM", "39", "6"),
    @("COWBELL", "37", "6"),
    @("TOM 1 to 4", "47, 48, 50, 52", "2"),
    @("EL TOM 1 to 4", "53, 55, 57, 59", "3"),
    @("HIHAT 1 to 3", "42, 44, 46", "7"),
    @("CLAPS 1, 2", "49, 51", "6"),
    @("RIDE 1, 2", "54, 56", "8"),
    @("CRASH", "58", "8"),
    @("USER 1 to 8", "60 to 67, from middle C", "7 and 8, in turn")
)
Table @("Sound", "MIDI notes", "Channel") $table2 @(180, 172, 80)
P "How hard you play on MIDI sets how loud a sound is. The play keys are always at full strength, unless you switch on dynamic buttons."

H2 "Volume, Tuning and Decay"
P "The key beside the three PERFORMANCE lamps changes what the sliders do."
Bullet "MIX: the volume of each sound, in 32 steps."
Bullet "TUNE/DECAY: for the drums and your own sounds, the tuning in semitones, from 8 down to 7 up. For the hi-hats, rides and crash, how long they last; at the top you hear the whole recording."
P "As you move a slider, the display shows all eight of the bank as columns."
P "A sound has either a tuning or a decay on its slider, not both. Set-up 18 changes which. A sound keeps the setting it had before, so you can tune it, give the slider to its decay, and the tuning goes back to normal until you return."
P "Tuning down is where the character is: the lower a sound goes, the rougher it gets."

H2 "The Eight Channels"
P "Each sound goes to one of eight channels. All of them come out together at MIX VOLUME, but the channel still matters, for two reasons."
P "First, its filter:"
$table3 = @(
    @("1, 2", "Opens wide on the hit and then closes quickly. Punch at the front and a dark tail: for bass drums and toms"),
    @("3", "Takes off the most of the top end"),
    @("4", "A little brighter"),
    @("5", "Brighter again"),
    @("6", "Only the very top is gone"),
    @("7, 8", "No filter. You hear all the grit, which suits hi-hats, and anything that should sound rough")
)
Table @("Channel", "What it does to the sound") $table3 @(92, 340)
P "Second, a channel plays one sound at a time, and the last one cuts off the one before. HIHAT 1 to 3 share channel 7, so a closed one ends an open one. If a sound disappears, look whether another on its channel cuts it off."
P "To move a sound to another channel, use set-up 17."

H2 "Mixes"
P "A mix holds the volume, the tuning or decay and the channel of all 32 sounds. You always hear the current one, which is what the sliders change. Beside it are eight places to keep mixes."
Bullet "To keep it: SET-UP, 1, 5, the number of the mix from 1 to 8, ENTER."
Bullet "To bring one back: SET-UP, 1, 6, its number, ENTER."
P "A song can change the mix as it plays. Both ways, the mix you had before is replaced, so keep it first if you want it again."

H2 "One Sound on All Eight Keys"
Bullet "Multi pitch: SET-UP, 1, 1, then the play key of the sound. Its whole bank now plays this one sound at eight tunings, the highest at the left. Good for bass lines and tom fills."
Bullet "Multi level: SET-UP, 1, 2, then the play key. The bank plays the sound at eight volumes, the softest at the left. Good for ghost notes."
P "Choose the bank with SELECT before you click the play key. The lamp at MULTI MODE is on while such a bank is chosen, and the sliders then set the volume and tuning of each key. The other banks are as they were. To end it, choose the bank and click SET-UP, 1, 3 and 9."

# -- 6. Playing Segments ---------------------------------------------------------------
H1 "6. Playing Segments"
P "SONG/SEGMENT changes between songs and segments, and its two lamps show where you are. When you go from a song to segments, they take over the tempo of the song."
P "To choose a segment, type its two figures, 00 to 99, or use the arrow keys. RUN/STOP starts and stops it, always from the beginning, and it goes round and round. If you choose another one while it plays, that waits for the end; the display shows its number after a > sign, as in Bar 01 Bt 01 >17."
P "At rest, the display shows the number of bars and the time signature, or Empty. While it plays, it shows the bar and the beat."
P "In segment mode you hear the metronome whenever something plays, not only as you record. To end that, turn METRONOME VOLUME down, or switch it off; see The Metronome."

H2 "The Segments It Comes With"
$table4 = @(
    @("00, 01", "A laid-back beat with a little swing, and its answer with a cowbell"),
    @("02, 03", "Two bars with a late, heavy hi-hat, and the same with a fill"),
    @("04, 05", "Claps, a rim and strong swing, and its answer"),
    @("06, 07", "Four on the floor with the electric snare, and its answer with toms"),
    @("08", "Two bars, slow and swinging"),
    @("09", "Half speed, with a ride"),
    @("10", "Cowbell and ride"),
    @("11", "Two kinds of snare and busy hi-hats"),
    @("12", "Toms going down, for a fill"),
    @("13", "Two bars at half speed, with a crash"),
    @("14", "Claps and rim alone"),
    @("15", "One bass drum and a crash, for an ending")
)
Table @("Number", "What it is") $table4 @(62, 370)

# -- 7. Recording a Segment ------------------------------------------------------------
H1 "7. Recording a Segment"

H2 "Your First Segment"
Bullet "Click SONG/SEGMENT, if need be, so that the SEGMENT lamp is on, and make sure that nothing plays."
Bullet "Type 1 and 6. Segment 16 is empty."
Bullet "It is two bars of 4/4 long. For one bar, click SEGMENT LENGTH, 0, 1, ENTER and ENTER."
Bullet "Right-click RUN/STOP. Both lamps come on and the metronome clicks, with a louder click at the start of each bar. There is no count-in. In a DAW, press play there too."
Bullet "Play BASS 1 with the clicks. It is recorded at once, and comes back in the next round."
Bullet "Add the other sounds, in as many rounds as you like, and use SELECT for the other banks."
Bullet "Click RUN/STOP to stop, and again to hear it."
P "What you record is added to what is there. To record more later, click RECORD/EDIT while the segment plays; click it again to stop recording and go on listening. If you click RECORD/EDIT while nothing plays, it waits for RUN/STOP."
P "If you choose another segment while you record, it begins when this one ends, and you go on recording into that."

H2 "Rolls"
P "While you record, right-click a play key and hold it. The sound repeats for as long as you hold, at the spacing of AUTO CORRECT: at 1/16 you get sixteenth notes. When nothing plays, you can use it to practise."

H2 "Auto Correct"
P "Everything you play is moved to the nearest place in time. Click AUTO CORRECT, choose with the arrow keys how far apart these places are, and click ENTER. You can do this while you record."
P "The choices are 1/4, 1/8, 1/16 and 1/32, each also as triplets, marked t, and HiRes, which keeps your own timing to a ninety-sixth of a beat. Default 1/16. It works on what you play from now on, never on what is there, and the same setting holds for all segments."

H2 "Tuning as You Play"
P "Each hit remembers the place of the TUNE/DECAY slider at the moment you recorded it. So you can move the slider as you record and get a different pitch for each hit."
P "Only hits recorded with the slider in the middle, where it starts, have no pitch of their own: they always follow the mix. To be able to retune a part later, record it with the slider in the middle."

H2 "The Metronome"
P "Click METRONOME, choose with the arrow keys, and click ENTER. It can be Off, a note value from 1/4 to 1/32t, or Click, which is 24 to a beat. Default 1/4. METRONOME VOLUME sets how loud it is."

H2 "Step Programming"
P "Instead of playing in time, you can write a segment one place at a time."
Bullet "Stop, choose the segment, and click STEP PROGRAM. The display shows the place, and below it the sounds that are there, with three letters for each."
Bullet "Click play keys to add sounds to this place."
Bullet "Go on with the right arrow key, and back with the left one. They move by the spacing of AUTO CORRECT, and after the last place comes the first."
Bullet "To take sounds out, click ERASE, then their play keys. Click ERASE again to go on writing."
Bullet "Hold RUN/STOP to hear the segment from where you are, for as long as you hold it."
Bullet "Click STEP PROGRAM or ENTER to finish."
P "The place is shown as bar, beat and parts of a beat: 01.02+48 is the first bar, second beat, and half a beat more. A beat has 96 parts. To use another spacing, finish, change AUTO CORRECT, and click STEP PROGRAM again."

# -- 8. Changing a Segment -------------------------------------------------------------
H1 "8. Changing a Segment"
P "Except for ERASE while you record, these need the machine to stand still."

H2 "Time Signature and Length"
P "Set these before you record. Once there is something in a segment, the display says Segment already recorded."
Bullet "TIME SIGNATURE: type the beats in a bar, 01 to 99, and click ENTER. Choose 4, 8, 16 or 32 as the second number with the arrow keys, and click ENTER. Default 4/4."
Bullet "SEGMENT LENGTH: type the bars, 00 to 99, and click ENTER; type extra beats, 00 to 99, and click ENTER. Default two bars."
Bullet "Or show it how long: click SEGMENT LENGTH, then RUN/STOP. The metronome starts. Click RUN/STOP again when it has been long enough, and ENTER twice."

H2 "Swing"
P "SWING delays every second eighth note, and what lies between goes along. Choose 50, 54, 58, 63, 67 or 71 % with the arrow keys, and click ENTER. 50 is straight, and 67 is triplet feel. Each segment has its own setting. It works only as the segment plays, so you can change it at any time."

H2 "Erasing"
Bullet "One sound as it plays: while you record, click ERASE. An E comes on at the right of the display. Hold down a play key, and its hits are taken out for as long as you hold it. Click ERASE to go on recording. It takes out only hits on the places of AUTO CORRECT, so set HiRes to catch everything."
Bullet "One sound in the whole segment: stop, click ERASE, then the play key, and 9 for yes. Use SELECT for a sound in another bank."
Bullet "A whole segment: stop, click ERASE, type its two figures, and 9 for yes."
P "There is no undo."

H2 "Copying, and Making a Segment Longer"
Bullet "Stop, and click COPY. Type the number of the segment to copy, and click ENTER."
Bullet "Type the number where the copy should go, and click ENTER. If there is something in it, the display asks whether to overwrite it."
Bullet "To make a segment longer, give its own number as the second one. Then type how many times it should play, 02 to 99, and click ENTER. With 02, one bar becomes two, the same twice."

H2 "One Sound in Place of Another"
P "Set-up 23, special 18, gives all hits of one sound in this segment to another: SET-UP, 2, 3, 1, 8, the play key of the old sound, the play key of the new one, and 9. It goes one way only: the hits the new sound had already stay with it."

# -- 9. Songs --------------------------------------------------------------------------
H1 "9. Songs"
P "A song is a list of up to 99 steps, numbered from 01. Most steps are segments; the others say what to repeat, or change something. Each song has its own tempo."
P "Click SONG/SEGMENT so that the SONG lamp is on, and type the two figures of the song. At rest, the arrow keys go through its steps."

H2 "Building One"
P "This makes song 01: segment 00 three times, then 01, then 15 as an ending."
Bullet "With the SONG lamp on, type 0 and 1."
Bullet "Click RECORD/EDIT. Its lamp comes on: you can now write."
Bullet "Step 01: click REPEAT, then ENTER. This is where the repeat begins."
Bullet "Step 02: type 0, 0 and click ENTER."
Bullet "Step 03: click REPEAT again. This is where it ends. Type 0, 3 for three times, and click ENTER."
Bullet "Step 04: type 0, 1, ENTER."
Bullet "Step 05: type 1, 5, ENTER."
Bullet "Step 06: click END twice. The song stops here."
Bullet "Click RECORD/EDIT to finish, and RUN/STOP to hear it."
P "What you type is in the song at once. ENTER, or the right arrow key, goes on to the next step."

H2 "What a Step Can Be"
P "Each is written at the step where you are, in place of what was there."
$table5 = @(
    @("Two figures", "The segment of that number"),
    @("REPEAT", "The first time, it marks where a repeat begins. The next time it marks the end: type how many times in all, 01 to 99. A repeat cannot hold another one; use a sub-song for that"),
    @("SUBSONG", "Type the number of a song. It plays here, and then this song goes on, at the tempo it had. Good for a verse or a fill you use often"),
    @("TEMPO CHANGE", "1 for faster (accelerando) or 2 for slower (ritardando). Then how many BPM, 00 to 99, ENTER, and over how many beats, 00 to 32, ENTER. With 00 beats it changes at once"),
    @("MIX CHANGE", "1 to 8, the mix to use from here"),
    @("TRIGGER", "Clicks from here on, at the rate you choose with the arrow keys, or Off. The original sent them out to other machines. Here you hear them, as loud as METRONOME VOLUME says"),
    @("END, END", "The song stops here"),
    @("END, REPEAT", "The song goes round from its first step, for ever"),
    @("END, two figures", "It goes on with another song, and does not come back")
)
Table @("Key", "What to do") $table5 @(110, 322)
P "Click ENTER after each to go to the next step."
P "If there is no END, the song stops after its last step. A song called as a sub-song comes back at its END. A sub-song cannot bring you back through a second one inside it."
P "In a song that goes round, changes of tempo are not taken back at the start, and add up. Put in the opposite change before the end. A mix stays too, so put a MIX CHANGE at the start."

H2 "Changing One"
Bullet "Choose the song and click RECORD/EDIT. Go to the step with the arrow keys."
Bullet "To replace it, type or click the new one."
Bullet "INSERT makes an empty step here and moves the rest along. DELETE takes this step out. Both work at once, without a question."
Bullet "To empty the song, go to step 01, click END twice, and 9 for yes."
P "To start in the middle, use set-up 21: SET-UP, 2, 1, the two figures of the step, ENTER. Set it back to 01 afterwards."

# -- 10. Tempo and Sync ----------------------------------------------------------------
H1 "10. Tempo and Sync"

H2 "Tempo"
Bullet "Click TEMPO and type four figures, the last one a tenth: 0, 9, 8, 5 is 98.5 BPM. It goes from 40 to 240 BPM."
Bullet "Or, after TEMPO, use the arrow keys for 1 BPM up or down, or slider 1."
Bullet "Or tap it: after TEMPO, click TAP/REPEAT twice or more, in time."
Bullet "Click ENTER when it is right."
P "All segments share one tempo. A song keeps the one you set while it stands still; if you change it while it plays, that lasts only until it stops."
P "When the machine follows your DAW, the DAW sets the tempo. The display shows it, and the tempo changes in a song do nothing. If you click TEMPO, the display says that the DAW sets it. To use a tempo of its own, choose 1 under SYNC first."

H2 "What It Follows"
P "Click SYNC, type the number, click ENTER, and click SYNC again to come out."
Bullet "1, internal: its own tempo. In a DAW it still starts and stops with the song, but always from the beginning."
Bullet "2, MIDI clock: it waits for MIDI clock and follows that alone."
Bullet "3, the DAW's song, printed SMPTE on the panel: it plays when your DAW plays, at its tempo and its place. RUN/STOP rests it while the song goes on, and brings it back in time. This is the default."
Bullet "4, click: there is no such input here, and the display says so."
P "If MIDI clock arrives in a DAW while it is set to 3, it follows that instead. In the Standalone there is no song, so with 3 it uses its own tempo; choose 2 there if you want MIDI clock. The Standalone always opens stopped."

# -- 11. Your Own Sounds from Files ----------------------------------------------------
H1 "11. Your Own Sounds from Files"
P "This is the easiest way, and works everywhere, in Omega Rack too. WAV, AIFF, FLAC, OGG and MP3 files will do. A stereo file becomes mono, and every sound is turned into 12 bits at the machine's own rate."
Bullet "Drop a file on a play key, and it goes to that key, in the bank you see. Drop several, and they go to this key and the ones after it. Anywhere else on the panel, a file goes to USER 1."
Bullet "Or click CASSETTE/DISK, 2, 6, choose the bank with SELECT, and click the play key. A window opens where you choose the file. Click CASSETTE/DISK again to come out."
P "You can also load a file over one of the 24 built-in sounds. Delete it, and the built-in one comes back."
P "A sound can be 2.5 seconds long, and all your sounds together 5 seconds. A longer file is refused, and the status bar tells you why. Cut it first in an audio editor."
P "An old trick to save room: speed the file up before you load it, and tune it down on the machine. It gets rougher too, which may be just what you want."

# -- 12. Sampling ----------------------------------------------------------------------
H1 "12. Sampling"
P "You can also record a sound through the input. It is mono, and you do not hear the input itself through the machine."

H2 "Getting Sound into It"
Bullet "In a DAW: the plugin has an audio input called Sample In. It is a second input beside the MIDI, like the sidechain of a compressor. Use your DAW's sidechain or input routing to send another track to it. How to do this, and whether an instrument can have such an input, depends on the DAW. Until something is routed to it, the display says No audio input: use sound files when you try to record."
Bullet "In the Standalone: choose your sound card's input under Options, Audio/MIDI Settings. The app starts with its input muted, so that loudspeakers and a microphone cannot howl. The bar at the top of its window says so. Click Settings there and take the tick from Mute audio input. Turn your loudspeakers down before you use a microphone."
Bullet "In Omega Rack: it has no input there, and the display says the same. Load files instead."

H2 "Step by Step"
Bullet "Click SAMPLE. The display shows the place the sound will go to, the gain, and a level meter. It chooses the first empty USER place by itself."
Bullet "Play the sound you want to record, and turn GAIN until the meter moves well without filling the whole line. If it is far too quiet, click 3 and use the arrow keys for 20 or 40 dB more, then ENTER."
Bullet "If you want another place, click 2, type its number from 1 to 8, and click ENTER. Then type its channel, 1 to 8, and click ENTER. A star after a name means that there is a sound already. Then you are asked first whether to erase it."
Bullet "Click 5 to choose how long to record, up to 2.5 seconds, with the arrow keys or slider 1, then ENTER. The display also shows how much room is free."
Bullet "Click 7, ARM SAMPLING. The display says Sample Armed. Play the sound. Recording starts by itself as soon as the sound is loud enough."
Bullet "It stops when the length is reached. Click ENTER to end it sooner."
Bullet "The display says Sample is good, or Sample Overload if it was too loud. Choose the USER bank with SELECT and click the play key to hear it."
Bullet "To try again, click 6, RE-SAMPLE. It waits for the sound as before, and replaces the last one."
Bullet "Click SAMPLE to come out."
P "Without a star at the name, 7 and 9 fill an empty place. With a star they record over the sound that is there, without asking."

H2 "The Other Functions"
Bullet "1, VU MODE: back to the meter."
Bullet "4, THRESHOLD SET: how loud the sound has to be to start the recording. Move slider 1 or use the arrow keys; the block in the top line stands above the level on the meter below. At the left, the softest sound starts it. ENTER when done."
Bullet "9, FORCE SAMPLING: records at once, without waiting for a sound."

H2 "Trimming and Looping"
P "Set-up 19 takes the silence from the front and the end, and can make a sound go on and on."
Bullet "Click SET-UP, 1, 9, type the number of the USER place, and click ENTER. For a built-in sound you have replaced, click its play key instead."
Bullet "Slider 1 moves the start and slider 2 moves it finely. Sliders 3 and 4 do the same for the end. The display shows both as S and E."
Bullet "Sliders 5 and 6 set a loop, L: this much of the end is repeated. At the bottom it says NONE."
Bullet "Click the play key to listen as you go."
Bullet "Click ENTER. The display asks whether to make it permanent. 9 cuts off what you do not use and gives back its memory. With 7 the sound plays the same, but all of it stays, so you can change the trim later."
P "A looped sound goes on until another sound plays on its channel or you stop the machine. To make it die away, use the default decay, special 19."

# -- 13. The Set-Up Menu ---------------------------------------------------------------
H1 "13. The Set-Up Menu"
P "Click SET-UP and type the number. SET-UP once more takes you out."
$table6 = @(
    @("11", "Multi pitch", "One sound at eight tunings. See One Sound on All Eight Keys"),
    @("12", "Multi level", "One sound at eight volumes"),
    @("13", "Exit multi mode", "Gives the bank you see back its eight sounds"),
    @("14", "Dynamic buttons", "9 for yes: the lower you click on a play key, the louder it is. Default no"),
    @("15", "Define mix", "Keeps the current mix as number 1 to 8"),
    @("16", "Select mix", "Brings back mix 1 to 8"),
    @("17", "Channel assign", "Click the play key, type the channel, 1 to 8. Do the same for other sounds, then ENTER"),
    @("18", "Decay/tune select", "Click the play key, then 1 for decay or 2 for tuning on its slider. Then ENTER"),
    @("19", "Loop/truncate", "Trims and loops one of your own sounds"),
    @("20", "Delete sound", "Type a USER number, or click a play key, then 9. A built-in sound comes back if you had replaced it"),
    @("21", "1st song step", "Where this song starts, 01 to 99. Default 01"),
    @("22", "MIDI parameters", "The MIDI channel, ENTER; then 1 for all channels or 2 for this one only, ENTER; then whether pitch keys are on, 9 or 7. Default all channels, and no pitch keys"),
    @("23", "Special", "Ten more functions, below")
)
Table @("Number", "Name", "What it does") $table6 @(42, 120, 270)
P "With pitch keys on, MIDI notes 68 to 83 play the last sound you used at its 16 tunings, from low to high. So you can play a sample as a melody."

H2 "Special Functions"
P "After 23, type one of these numbers. Or find the name with slider 1 or the arrow keys, and click ENTER."
$table7 = @(
    @("11", "Catalog", "Goes back to the start of this list"),
    @("12", "Clear all", "Erases all segments and songs, and all your own sounds"),
    @("13", "Memory left", "Room for segments in percent, and for sounds in seconds"),
    @("14", "Write SMPTE", "Not available: there is no tape output"),
    @("15", "Clear sounds", "Deletes all your own sounds"),
    @("16", "Clear sequences", "Erases all segments and songs, and keeps the sounds"),
    @("17", "Copy sound", "Click the play key to copy from, then the one to copy to, then 9. Built-in sounds can be copied too, for a second tuning of a snare"),
    @("18", "Swap sounds", "Gives the hits of one sound in this segment to another, one way only"),
    @("19", "Default decay", "Makes your own sounds die away, from 0, very short, to 30. 31 is off, and the default. It works on those whose slider is for tuning"),
    @("20", "Dk/tune range", "For one of your own sounds: click its play key, then choose with the arrow keys. Normal; Lower, Shorter: an octave down, or half the decay; Higher, Longer: an octave up, or twice the decay")
)
Table @("Number", "Name", "What it does") $table7 @(42, 120, 270)
P "The clear functions ask once, and there is no way back."

H2 "Cassette/Disk"
P "Your project saves everything, so most of this menu only tells you so. Click CASSETTE/DISK, then 1 or 2, then a number. Two of them do something: 6 loads a sound file, and 9 lists all sounds with their lengths; use the arrow keys."

# -- 14. Presets and Saving ------------------------------------------------------------
H1 "14. Presets and Saving"
P "Your DAW project saves everything: all segments and songs, all mixes, your own sounds, and every setting. A preset holds the same things, so you can use them in another project."
P "A factory preset is a kit. It changes the volume, tuning, decay and channel of all sounds, in all eight mixes, and the banks in multi mode, and it sets the tempo of the segments. Your segments, songs and own sounds stay, with their trims and loops, and so does what you chose in the set-up menu. SYNC goes back to 3, and the GAIN and METRONOME VOLUME knobs to the middle. If you have made mixes of your own, save them as a preset before you try the factory ones. A preset you saved yourself replaces everything, segments, songs and sounds too. Init does the same as a factory preset, with the starting kit, but it also brings back the first segments and songs in place of yours. Save your work before you choose it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table8 = @(
    @("As It Left The Shop", "100", "The starting kit"),
    @("Down A Third", "88", "All drums four semitones lower, with longer cymbals"),
    @("Slow And Dusty", "82", "Nearly everything as low as it goes, cymbals too, and the snares through a darker channel"),
    @("Small And Quick", "118", "Drums tuned up, with short cymbals"),
    @("No Filters", "104", "All sounds through channels 7 and 8"),
    @("Electric Evening", "112", "Electric snares, electric toms and claps in front")
)
Table @("Preset", "Tempo", "What it is") $table8 @(122, 62, 248)
P "The tempo is for segments, and is used only when the machine is not following your DAW."
P "A project does not keep which bank you were at, or your place in a menu or in a song."

# -- 15. What Is Different from the Original -------------------------------------------
H1 "15. What Is Different from the Original"
Bullet "The 24 drum sounds are our own recordings."
Bullet "It has no sockets. The single channels have outputs of their own only as a plugin in a DAW; see Separate Outputs."
Bullet "It can follow your DAW's song."
Bullet "Projects, presets and sound files take the place of the cassette and the disks."
Bullet "The sound memory is one piece of five seconds, so you need not think about which half a sound is in."
Bullet "A sound can go over any place, the built-in ones too."

# -- 16. In Omega Rack -----------------------------------------------------------------
H1 "16. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "There is no sampling through the input, because the rack has no sound input. Load sound files instead: they work as they do here. Or sample in the plugin or the Standalone, save a preset there, and load it in the rack."
Bullet "With sync 3 it follows the rack's tempo, in the Standalone too. With 1 it keeps its own, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot. Leave set-up 22 at all channels."
Bullet "Its sound goes to its slot's mixer channel."
P "See the Omega Rack manual for everything else."

# -- 17. Automation Reference ----------------------------------------------------------
H1 "17. Automation Reference"
P "Your DAW can automate these:"
Bullet "Slider 1 to Slider 8. They do what the panel says at that moment: volumes or tunings, for the bank that is chosen."
Bullet "Segment Tempo, 40 to 240 BPM."
Bullet "Sample Gain, Metronome Volume and Mix Volume."
Bullet "Sync To Host: on to follow the DAW."
P "The segments, the songs and the keys cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
