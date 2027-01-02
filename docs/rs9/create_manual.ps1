$ErrorActionPreference = "Stop"
# Builds "Omega RS-9 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/rs9/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).rs9.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.rs9 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Ten-Track Rhythm Sequencer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a rhythm sequencer with ten tracks. It keeps 32 patterns of up to 64 steps, with accents, flams, repeats, steps that play only sometimes, fills, and songs made of patterns."
P "It makes no sound of its own. It plays other instruments, in one of two ways:"
Bullet "In Omega Rack, by patch cables to the drums or synths you want to play."
Bullet "In your DAW, by the MIDI notes it sends to another track."
P "The patterns are our own."

Pic "The front panel." "rs9.jpg"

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
Bullet "Click CHOOSE A DEVICE and add an SDS-3. Do it again and add the RS-9."
Bullet "Drag a cable from TRIG 1 on the RS-9 to MIC 1 IN on the SDS-3. Do the same from TRIG 2, 3 and 4 to MIC 2 IN, MIC 3 IN and MIC 4 IN."
Bullet "Click the > arrow at the top of the RS-9 until you reach the preset Four Toms."
Bullet "Click play on the rack bar, or press play in your DAW."

H2 "In a DAW, on Its Own"
Bullet "Load $name on an instrument track."
Bullet "Put a drum machine or a drum kit on a second track, and set that track to take its MIDI notes from the $name track. Where you do this, and whether it is possible with a plugin's notes, depends on your DAW."
Bullet "Press play. The drums play the beat, in time with your song."
P "The notes go out on MIDI channel 10, and are the usual ones for drums."

H2 "Now Try This"
Bullet "Click PATTERN, then step keys 1 to 12, to hear the beats that are already in. Each one starts when the last comes to its end."
Bullet "Click STEP. The sixteen large keys are now the steps of one track. Click the small key under a track's sockets to choose the track, then click step keys to put it on steps."
Bullet "Click AUTOFILL while the beat plays. A fill plays to the end of the bar."

H2 "One Mouse Instead of Two Hands"
P "You never need to hold one key and press another. Click the two in turn. The first key stays lit until you have clicked the second."
$table1 = @(
    @("Hold COPY and press a step key", "Click COPY, then the step key"),
    @("Hold LENGTH and press a step key", "Click LENGTH, then the step key"),
    @("Hold SETTINGS and press a step key", "Click SETTINGS, then the step key"),
    @("Hold ERASE and press a track's key", "Click ERASE, then the track's key"),
    @("Hold MUTE or SOLO and press tracks' keys", "Click MUTE or SOLO, then as many tracks' keys as you like, then MUTE or SOLO again"),
    @("Hold TRIGGER and change the repeat", "Click 1, 2, 4 or 8 first, then hold TRIGGER with the mouse")
)
Table @("With two hands", "With one mouse") $table1 @(162, 270)
P "TRIGGER is the only key you hold down."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Top left: the sockets and keys of the ten tracks."
Bullet "Top middle: the SYNC sockets, CV and RESET."
Bullet "Under the tracks: LEVEL and ACCENT, the red display, the wheel, and the EDIT keys. Beside them, MODE and SYNC."
Bullet "Under the display: TAP, record (the red circle), stop (the square) and play (two bars and a triangle)."
Bullet "Next row: AUTOSCROLL, LENGTH and the page keys, then 1, 2, 4 and 8, the repeat keys and TRIGGER."
Bullet "Bottom row: SONG, PATTERN and STEP; MUTE and SOLO; AUTOFILL and SETTINGS."
Bullet "Right: the sixteen step keys."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Keys: click. Some do something else with a right-click, and the status bar says what."
Bullet "The wheel: drag it, or use the mouse wheel on it or on the display."

H2 "The Display and the Wheel"
P "The wheel changes one of four things. MODE, the small key to the right of the EDIT keys, goes to the next, and a right-click to the one before. The light shows which it is, and the display shows its value."
Bullet "TEMPO: 20 to 240 BPM, default 120."
Bullet "SWING: moves every second step. Above 50% it comes late, and below 50% it comes early. 25 to 75%, default 50% (straight)."
Bullet "PROB: how often the steps marked with PROB play. 0 to 100%, default 50%."
Bullet "FLAM: how far apart the two hits of a flam are. 0 to 24, default 10."
P "When you choose a pattern, the display shows it for a moment, for example A-01 or b-16."

H2 "Controls That Do Nothing Here"
P "These are on the panel because the hardware has them. The status bar says so when you point at them."
Bullet "DUMP."
Bullet "USB, the second function of the step keys after SETTINGS."

# -- 5. The Tracks ---------------------------------------------------------------------
H1 "5. The Tracks"
P "There are ten tracks. A track is a row of steps, and has no sound. For every hit it does two things at once:"
Bullet "It sends a short pulse from its TRIG socket. If the step has an accent, its ACC socket sends one too."
Bullet "It sends a MIDI note."
P "Click a track's key, under its sockets, to choose it. Right-click the key to try it: the track sends one hit."

H2 "Notes"
P "Each track has a note, and they are all sent on one MIDI channel, 10 to begin with. The first notes are the usual ones for drums, so most drum machines answer at once."
$table2 = @(
    @("1", "36, bass drum", "6", "37, rim shot"),
    @("2", "38, snare drum", "7", "39, clap"),
    @("3", "45, low tom", "8", "42, closed hat"),
    @("4", "47, mid tom", "9", "46, open hat"),
    @("5", "50, high tom", "10", "49, crash")
)
Table @("Track", "Note, and the usual drum", "Track", "Note, and the usual drum") $table2 @(54, 162, 54, 162)
Bullet "To change a note: click SETTINGS, then step key 4, MAP. Click the track's key and turn the wheel. The display shows the note's number, 0 to 127. Click SETTINGS when you are done."
Bullet "To change the channel: click SETTINGS, then step key 1, MIDI, and turn the wheel. 1 to 16. Click SETTINGS when you are done."
P "A plain step has velocity 100, and one with an accent 127."

H2 "How Long a Hit Lasts"
P "Click SETTINGS, then step key 5, PREFS, and turn the wheel: 1, 2, 5 or 10 milliseconds, or 25, 50 or 75% of the step. The default is 10 milliseconds. The pulse and the note both last this long. A drum needs only a short one. A synth that holds its note for as long as the key is down needs a longer one. Click SETTINGS when you are done."

H2 "Accents"
Bullet "Click a step twice. The first click gives a plain hit and the second adds the accent."
Bullet "Or click ACCENT, so that its key lights. Now the first click gives a hit with an accent, and the second takes the accent off."

H2 "Mute and Solo"
P "Click MUTE or SOLO, then the tracks' keys of the tracks you want. Click MUTE or SOLO again when you are done."
Bullet "MUTE: the track is silent. Its key stays red afterwards, as a reminder."
Bullet "SOLO: only the tracks you pick are heard."

# -- 6. Patterns -----------------------------------------------------------------------
H1 "6. Patterns"
P "There are 32 patterns, in two banks of sixteen: A-1 to A-16 and B-1 to B-16. Bank A starts with twelve beats and four fills, and bank B is empty. Whatever you change is kept at once; there is no need to save it."
$table3 = @(
    @("A-1", "Four To Go", "A-9", "Swung Sixes"),
    @("A-2", "Two Voices", "A-10", "Slow Waltz"),
    @("A-3", "Four Toms", "A-11", "Broken Up"),
    @("A-4", "Disco Fall", "A-12", "Slow Sweep"),
    @("A-5", "Electro Corner", "A-13", "Fill, ladder"),
    @("A-6", "Half Time", "A-14", "Fill, snare"),
    @("A-7", "Threes And Fours", "A-15", "Fill, claps"),
    @("A-8", "Dice Box", "A-16", "Fill, drop")
)
Table @("Pattern", "Beat", "Pattern", "Beat") $table3 @(48, 168, 48, 168)

H2 "What the Step Keys Do"
P "The three MODE keys decide this. The one in use is lit. The default is STEP."
Bullet "SONG: the step keys choose a song. See Songs."
Bullet "PATTERN: the step keys choose a pattern."
Bullet "STEP: the step keys are the steps of the chosen track."

H2 "Choosing a Pattern"
P "Click PATTERN, then a step key. The << and >> keys go to the other bank. The first light over them is bank A and the second is bank B. While a pattern plays, the new one starts when it comes to its end."

H2 "Writing Steps"
P "Click STEP, then the track's key to choose the track. It lights. Now click a step key to put the track on that step. The light in the key is dark red. Click again to give that hit an accent, and the light turns bright red. A third click takes it off. While the pattern plays, you see the playing step run along the keys."
P "The keys show sixteen steps at a time. If the pattern is longer, << and >> turn the page, and the lights 16, 32, 48 and 64 show which page it is. With AUTOSCROLL lit, the page turns by itself to follow the playing step. That is how it starts. If you turn the page yourself, AUTOSCROLL goes dark. Click it to follow again."

H2 "Length and Step Size"
Bullet "Length: click LENGTH, then the step key the pattern should end on. For more than 16 steps, click >> after LENGTH until you reach the page you want. 1 to 64 steps; a new pattern has 16."
Bullet "Step size: click SETTINGS, then step key 12 to 16: 1/8, 1/8T, 1/16, 1/16T or 1/32. T is triplets. A new pattern has 1/16."

H2 "Copying and Erasing"
Bullet "COPY: click it, then the step key of the pattern to copy to. Click << or >> in between to reach the other bank. You go on in the copy."
Bullet "Right-click COPY to put the last pattern you copied over the one you are in."
Bullet "ERASE, then the track's key: takes that track out of the pattern."
Bullet "ERASE twice: empties the pattern."
P "There is no undo. Copy a pattern first if you want to keep it."

H2 "New Steps by Chance"
P "Click SETTINGS, then step key 8, RAND. It writes new steps for the chosen track, on the places it is likely to play. With a right-click on RAND it does so for every track. This replaces what was there."

H2 "Special Steps"
P "These belong to the chosen track. Click SETTINGS, then the function's step key. Now click the steps you want to mark, and click one again to take the mark off. If a step had no hit, it gets one. You can click another track's key in between. Click SETTINGS again when you are done."
Bullet "PROB (step key 9): the step plays only sometimes. The wheel sets how often, for all of them together."
Bullet "FLAM (step key 10): the step is a quick double hit. The wheel sets how far apart the two are, for all of them together."
Bullet "RPT (step key 11): the step plays several times. Click 1, 2, 4 or 8 first to choose how many."
Bullet "POLY (step key 7): gives the track a length of its own. Click the step it should end on. It then goes round by itself, against the others. Click its last step again to give it the length of the pattern."

# -- 7. Songs --------------------------------------------------------------------------
H1 "7. Songs"
P "A song is a list of parts. Each part is one pattern, and how many times it plays before the next. There are 16 songs, of up to 250 patterns each, counting the repeats. A song goes round and round."

H2 "Playing a Song"
Bullet "Click SONG, then a step key to choose one of the 16. A dark red light is a song that has something in it. The white one is the song you have chosen."
Bullet "Click AUTOSCROLL, so that it lights. In SONG and PATTERN, AUTOSCROLL means the song plays in place of the chosen pattern."
Bullet "Press play. In a DAW, the song follows the place in your project."
Bullet "<< and >> jump to the part before or after, when the present one comes to its end."
P "Click AUTOSCROLL again to go back to the chosen pattern. If a song is empty, the chosen pattern plays."

H2 "Writing a Song"
Bullet "Click SONG and choose one of the 16."
Bullet "Click PATTERN. Make sure that AUTOSCROLL and record are both lit."
Bullet "Click a step key to put its pattern in the song. The next one goes in after it. The same pattern again makes the part play once more."
Bullet "<< and >> go from part to part, and the display shows the pattern of the part you are on. A new pattern goes in after that part."
Bullet "Right-click << or >> for the other sixteen patterns."
Bullet "Click LENGTH so that it lights, and turn the wheel to set how many times this part plays. The display shows the number. Click LENGTH again to see the pattern."
Bullet "ERASE takes this part out."
Bullet "Click record again when you are done."
P "While record is lit, tracks you play by hand or by MIDI also go into the pattern that is playing. Take care not to add any by accident."

H2 "Copying and Emptying a Song"
P "Click SONG. COPY, then a step key, puts a copy of the chosen song there. ERASE twice empties it."

# -- 8. Playing by Hand ----------------------------------------------------------------
H1 "8. Playing by Hand"

H2 "Recording"
P "Click record while a pattern plays, then right-click the tracks' keys, or play a MIDI keyboard. What you play goes on the nearest step, and is added to what is there. By MIDI, a velocity of 110 or more is written as a hit with an accent. Click record again when you are done. The stop key ends recording too."

H2 "Repeats"
P "Click STEP RPT or NOTE RPT, then 1, 2, 4 or 8. Then hold TRIGGER with the mouse to hear it. Click the same number again for none, or right-click the STEP RPT or NOTE RPT key. To begin with, both are off."
Bullet "STEP RPT: the last 1, 2, 4 or 8 steps go round and round. Let go, and the pattern is where it would have been."
Bullet "NOTE RPT: the chosen track plays 1, 2, 4 or 8 times a step."
Bullet "With both off, TRIGGER plays the chosen track once."

H2 "Fills"
P "Click AUTOFILL while a pattern plays. From the next step to the end of the bar, a fill takes the place of the pattern. If the bar is nearly over, the fill waits for the next one."
P "The fills are the last four patterns of each bank, 13 to 16. To choose which one plays, click PATTERN, then right-click step key 13, 14, 15 or 16. The display shows F-1 to F-4. You can write your own: they are patterns like any other."
P "A fill comes from the same bank as the pattern that is playing. If that fill is still empty in bank B, AUTOFILL plays the one with the same number from bank A. As soon as you put a hit into B-13 to B-16, that pattern plays instead."

# -- 9. The Sockets --------------------------------------------------------------------
H1 "9. The Sockets"
P "All the sockets carry control signals, not sound. Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it."
Bullet "TRIG 1 to 10: a pulse for every hit of the track."
Bullet "ACC 1 to 10: a pulse with it when the step has an accent. Patch it to an accent input, or to anything you want to happen on those steps only."
Bullet "OUT (SYNC): a pulse for every step while it plays, to keep another instrument in step."
Bullet "IN (SYNC): while a cable is in it, the pulses there move the pattern on, in place of any other clock, and the TRIG light is on. The machine still has to be playing."
Bullet "RESET: after a pulse here, the next step to play is the first one."
Bullet "CV: a steady voltage from 0 to 5 volts, for a filter, a pitch or anything else."
P "The USB, MIDI IN and MIDI OUT sockets are only for show."

H2 "The Speed of SYNC IN"
P "Click SETTINGS, then step key 3, CLOCK, and turn the wheel. The display shows 1 for a pulse on every step, or 2, 24 or 48 for that many pulses to a quarter note. The default is 1. Click SETTINGS when you are done."

H2 "The CV Socket"
P "LEVEL sets the voltage. 0 to 100%, default 100%, which is 5 volts. You can also write a voltage into the steps of a pattern, in two ways:"
Bullet "Click RECORD while the pattern plays, and turn LEVEL. Each step it passes keeps the voltage of that moment. Click RECORD again when you are done."
Bullet "Click SETTINGS, then step key 6, CV. Click a step key, and turn the wheel to set its voltage, from 0 to 255. Click the same step key again to clear it. A lit key has a voltage. Click SETTINGS when you are done."
P "A step without a voltage of its own keeps the last one."

# -- 10. Tempo and Sync ----------------------------------------------------------------
H1 "10. Tempo and Sync"
P "The key under SYNC goes between USB and INT."

H2 "In a DAW"
P "With USB lit, as it is to begin with, the pattern plays when the DAW plays, at its tempo and its place in the song. The stop key rests the pattern while the song goes on, and the play key brings it back in time."
P "With INT lit, it uses its own TEMPO. It still starts and stops with the DAW, but always from its first step."

H2 "In the Standalone"
P "The play key starts the pattern from its first step, at its own TEMPO, and stops it. It always opens stopped."

H2 "Setting the Tempo"
P "Turn the wheel with TEMPO lit, or click TAP three times or more, in time. This tempo is used only when there is nothing else to follow. While the machine follows your DAW, the red display shows the DAW's tempo, and turning the wheel does not change it."
P "If MIDI clock arrives, the pattern follows it instead, and the MIDI light comes on."

# -- 11. Notes Coming In ---------------------------------------------------------------
H1 "11. Notes Coming In"
P "$name also listens, on any MIDI channel. A note that belongs to a track, as set with MAP, plays that track on its sockets. A very hard one, velocity 114 or more, gives an accent. With RECORD lit it goes into the pattern too."
P "It does not send the same note out again, so a note cannot go round in a circle between two devices."

# -- 12. Presets and Saving ------------------------------------------------------------
H1 "12. Presets and Saving"
P "Your DAW project saves everything: the settings, the cables, all 32 patterns and the 16 songs. A preset holds the same things, so you can use them in another project."
P "The factory presets are different. They set the knobs, keys and switches, and choose a pattern. Your patterns and songs stay as they are. If a song was playing, the chosen pattern plays instead, until you switch AUTOSCROLL on again in SONG. A preset takes its own beat from the first twelve patterns, so if you have changed one of those, you hear yours."
P "Loading a preset of your own, or Init, replaces everything, your patterns and songs too. Save your work as a preset first if you want to keep it. Loading does not start or stop the pattern."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings and patterns, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE, at the top or on the panel: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "The tempo is used only when the pattern is not following your DAW."
$table4 = @(
    @("Four To Go", "126", "A steady beat for any drum machine"),
    @("Two Voices", "118", "Two tracks, for an instrument with two drums"),
    @("Four Toms", "112", "Tracks 1 to 4 on notes 36 to 39, which are the notes of the SDS-3"),
    @("Disco Fall", "122", "A disco beat"),
    @("Electro Corner", "114", "A machine funk beat"),
    @("Half Time", "140", "A fast clock with a slow feel"),
    @("Threes And Fours", "124", "Tracks of different lengths, which drift against each other"),
    @("Dice Box", "120", "Many steps that play only sometimes"),
    @("Swung Sixes", "96", "A triplet beat"),
    @("Slow Waltz", "84", "Three to the bar"),
    @("Broken Up", "168", "Fast, broken and full of flams"),
    @("Slow Sweep", "100", "A little swing, and a voltage that moves at the CV socket")
)
Table @("Preset", "Tempo", "What it is") $table4 @(110, 62, 260)

# -- 13. In Omega Rack -----------------------------------------------------------------
H1 "13. In Omega Rack"
P "It is in the Sequencers group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With USB lit it follows the rack's tempo, in the Standalone too. With INT lit it keeps its own TEMPO, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "It makes no sound, so it has no mixer channel."
Bullet "The notes it sends do not reach the other slots. Use cables between the instruments: from TRIG to a drum's or synth's trigger socket, and from CV to a socket for a filter or a pitch."
P "See the Omega Rack manual for everything else."

# -- 14. Automation Reference ----------------------------------------------------------
H1 "14. Automation Reference"
P "Your DAW can automate these. The ranges and defaults are in the chapters above."
Bullet "CV Level, and Track 1 Note to Track 10 Note."
Bullet "Sync In Rate, Trigger Time, MIDI Out Channel and Play Recorded CV. The last has no control on the panel. Switched off, the CV socket stays where LEVEL is, whatever the pattern has recorded."
Bullet "For each track: Mute and Solo, for example Track 3 Mute."
Bullet "Tempo, Swing, Probability and Flam."
Bullet "Pattern: a change waits for the end of the pattern now playing. Song, Play Song and Auto Fill Plays."
Bullet "Play / Stop, Sync To Host, Record, Voice (the chosen track) and Keys Do."
Bullet "Step Repeat, Note Repeat, Trigger (hold) and Autofill (press)."
P "The steps and the parts of the songs cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
