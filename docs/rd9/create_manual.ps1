$ErrorActionPreference = "Stop"
# Builds "Omega RD-9 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/rd9/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).rd9.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.rd9 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Dance Drum Machine")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a drum machine for dance music: a hard bass drum with a click in front, a bright snare, a wide clap, and hats and cymbals with some grit."
P "The drums, from the bass to the clap, are worked out as the circuits of the original would make them. The hats, the crash and the ride are recordings, as in the original, but ours were made from other cymbals."
P "It has eleven drums and 32 patterns of up to 64 steps. There are songs made of patterns, a filter, and a wave designer that makes drums harder, softer, longer or shorter."
P "The patterns are our own."

Pic "The front panel." "rd9.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has a main stereo output. In a DAW, its sounds can also have outputs of their own; see Separate Outputs. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A beat plays, in time with your song. In the Standalone, click the play key (two bars and a triangle) on the panel instead."
Bullet "Click PATTERN, then step keys 1 to 12, to hear the beats that are already in. Each one starts when the last comes to its end."
Bullet "Click STEP. The sixteen white keys at the bottom are now the steps of one drum. Click a key with a drum's name to choose which drum, then click step keys to put it on steps or take it off."
Bullet "Right-click a drum's key to hear that drum by itself."
Bullet "Turn the drum's knobs."
Bullet "Click AUTO FILL while the beat plays. A fill plays to the end of the bar."
Bullet "Click the > arrow at the top of the window to hear the presets."

H2 "One Mouse Instead of Two Hands"
P "You never need to hold one key and press another. Click the two in turn. The first key stays lit until you have clicked the second."
$table1 = @(
    @("Hold COPY and press a step key", "Click COPY, then the step key"),
    @("Hold LENGTH and press a step key", "Click LENGTH, then the step key"),
    @("Hold SETTINGS and press a step key", "Click SETTINGS, then the step key"),
    @("Hold ERASE and press a drum's key", "Click ERASE, then the drum's key"),
    @("Hold MUTE or SOLO and press drums' keys", "Click MUTE or SOLO, then as many drums' keys as you like, then MUTE or SOLO again"),
    @("Hold TAP/HOLD and press a step key, for an accent", "Click the word ACCENT, then the step keys"),
    @("Play a drum while you write", "Right-click the drum's key. It does not stop what you are doing"),
    @("Hold TRIGGER and change the repeat", "Click 1, 2, 4 or 8 first, then hold TRIGGER with the mouse")
)
Table @("With two hands", "With one mouse") $table1 @(162, 270)
P "TRIGGER is the only key you hold down. If you want both hands on the drums, use a MIDI keyboard or pads."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Top left: MASTER, and the FX box with the filter and the wave designer."
Bullet "Under it: the EDIT keys, the MODE keys and SYNC."
Bullet "Top right: the drums, with their knobs and keys."
Bullet "The dark strip: TAP/HOLD, the red display and the DATA wheel; AUTO SCROLL, LENGTH and the page keys << and >>; the keys 1, 2, 4 and 8, the REPEAT keys and TRIGGER."
Bullet "At the right end of it: MUTE, SOLO, SETTINGS and AUTO FILL."
Bullet "Bottom: record (the red circle), stop (the square), play (two bars and a triangle), and the sixteen step keys."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Keys: click. Some do something else with a right-click, and the status bar says what."
Bullet "The DATA wheel: drag it, or use the mouse wheel on it or on the display."

H2 "The Display and the DATA Wheel"
P "The DATA wheel changes one of four things. DATA MODE goes to the next, and a right-click to the one before. The light shows which it is, and the display shows its value."
Bullet "TEMPO: 20 to 240 BPM, default 120."
Bullet "SWING: moves every second step. Above 50% it comes late, and below 50% it comes early. 25 to 75%, default 50% (straight)."
Bullet "PROB: how often the steps marked with PROB play. 0 to 100%, default 50%."
Bullet "FLAM: how far apart the two hits of a flam are. 0 to 24, default 10."
P "When you choose a pattern, the display shows it for a moment, for example A-01 or b-16."

H2 "Controls That Do Nothing Here"
P "These are on the panel because the hardware has them. The status bar says so when you point at them."
Bullet "DUMP."
Bullet "PHONES."
Bullet "MIDI, USB, CLOCK, MAP and PREFS, the first five functions of the step keys after SETTINGS."
Bullet "The TRIG light under SYNC."

H2 "Separate Outputs"
P "In a DAW, each sound can have a stereo output of its own, so that you can mix it and give it effects by itself. The OUTPUTS button is in the bar above the panel, left of the preset name. Click it to change between two settings:"
Bullet "OUTPUTS: MIX: everything plays in the main stereo output. This is the default."
Bullet "OUTPUTS: SEPARATE: every sound whose own output is switched on in the DAW leaves the mix and plays there instead, as loud as it was in the mix and with the same pan."
P "Switch on or add the plugin's extra outputs in the way your DAW does it. With the VST3, a sound whose output is off in the DAW stays in the mix. With the CLAP, all the outputs are always on, so at SEPARATE every sound leaves the mix."
P "Any effect on the whole mix, such as a distortion or a filter, is not heard in the separate outputs. Any reverb or send effect stays in the main output."
P "Your project remembers the setting, and presets do not change it. Projects made before this button was there open at MIX."
P "The button is not in the Standalone or in Omega Rack. The rack has OWN OUT for each of its channels instead."

# -- 5. The Drums ----------------------------------------------------------------------
H1 "5. The Drums"
P "Each drum has its knobs, and a key with its name under them. Click the key to choose the drum. Right-click it to hear the drum."
P "All these knobs go from 0 to 100%, and start at 50%. Double-click one to go back to its default."
$table2 = @(
    @("Bass drum", "TUNE: how long the note takes to fall. P. DEPTH: how far it falls. PITCH: the note it falls to. ATTACK: the click in front. DECAY: how long it lasts"),
    @("Snare drum", "TUNE: the note. TONE: how long the darker part of the noise lasts. SNAPPY: how much noise there is"),
    @("Low, mid and hi tom", "TUNE: the note. DECAY: how long it lasts"),
    @("Hi hat", "TUNE: higher or lower, for both hats. CH DECAY and OH DECAY: how long the closed and the open one last"),
    @("Cymbal", "CRASH TUNE and RIDE TUNE: higher or lower. A lower one also lasts longer")
)
Table @("Drum", "Knobs besides LEVEL") $table2 @(96, 336)
P "Every LEVEL is 0 to 100%, default 75%. The rim shot and the clap have only a LEVEL. Both hats share one. In the CYMBAL strip, the left LEVEL is the crash and the right one the ride."
P "A closed hat ends an open one, and an open one ends a closed one."
P "MASTER is the volume of everything. 0 to 100%, default 50%."

H2 "Accents"
P "There are two kinds, and you can use both."
Bullet "For the whole step: ACCENT has steps of its own, like a drum. Where it has one, every drum on that step is louder. Click the word ACCENT at the top of the panel to put its steps on the step keys. The knob under it is how much louder, 0 to 100%, default 50%."
Bullet "For one drum: click a step twice. That hit is always louder by the same amount, wherever the ACCENT knob is."

H2 "Mute and Solo"
P "Click MUTE or SOLO, then the drums' keys of the drums you want. Click MUTE or SOLO again when you are done."
Bullet "MUTE: the drum is silent. Its key stays red afterwards, as a reminder."
Bullet "SOLO: only the drums you pick are heard."

# -- 6. Patterns -----------------------------------------------------------------------
H1 "6. Patterns"
P "There are 32 patterns, in two banks of sixteen: A-1 to A-16 and B-1 to B-16. Bank A starts with twelve beats and four fills, and bank B is empty. Whatever you change is kept at once; there is no need to save it."
$table3 = @(
    @("A-1", "Warehouse", "A-9", "Shuffle Floor"),
    @("A-2", "Second City", "A-10", "Tom Tour"),
    @("A-3", "Belleville Bus", "A-11", "Peak Time"),
    @("A-4", "Rolling", "A-12", "Odd Sock"),
    @("A-5", "Piano Morning", "A-13", "Fill, snare"),
    @("A-6", "Break Room", "A-14", "Fill, toms"),
    @("A-7", "Late Garage", "A-15", "Fill, claps"),
    @("A-8", "Slow Machine", "A-16", "Fill, drop")
)
Table @("Pattern", "Beat", "Pattern", "Beat") $table3 @(48, 168, 48, 168)

H2 "What the Step Keys Do"
P "The three MODE keys decide this. The one in use is lit. The default is STEP."
Bullet "SONG: the step keys choose a song. See Songs."
Bullet "PATTERN: the step keys choose a pattern."
Bullet "STEP: the step keys are the steps of the chosen drum."

H2 "Choosing a Pattern"
P "Click PATTERN, then a step key. The << and >> keys go to the other bank. The first light over them is bank A and the second is bank B. While a pattern plays, the new one starts when it comes to its end."

H2 "Writing Steps"
P "Click STEP, then the drum's key to choose the drum. It lights. Now click a step key to put the drum on that step. The light in the key is dark red. Click again to give that hit an accent, and the light turns bright red. A third click takes it off. While the pattern plays, you see the playing step run along the keys."
P "The keys show sixteen steps at a time. If the pattern is longer, << and >> turn the page, and the lights 16, 32, 48 and 64 show which page it is. With AUTO SCROLL lit, the page turns by itself to follow the playing step. That is how it starts. If you turn the page yourself, AUTO SCROLL goes dark. Click it to follow again."

H2 "Length and Step Size"
Bullet "Length: click LENGTH, then the step key the pattern should end on. For more than 16 steps, click >> after LENGTH until you reach the page you want. 1 to 64 steps; a new pattern has 16."
Bullet "Step size: click SETTINGS, then step key 12 to 16: 1/8, 1/8T, 1/16, 1/16T or 1/32. T is triplets. A new pattern has 1/16."

H2 "Copying and Erasing"
Bullet "COPY: click it, then the step key of the pattern to copy to. Click << or >> in between to reach the other bank. You go on in the copy."
Bullet "Right-click COPY to put the last pattern you copied over the one you are in."
Bullet "ERASE, then the drum's key: takes that drum out of the pattern."
Bullet "ERASE twice: empties the pattern."
P "There is no undo. Copy a pattern first if you want to keep it."

H2 "New Steps by Chance"
P "Click SETTINGS, then step key 8, RAND. It writes new steps for the chosen drum, on the places it is likely to play. With a right-click on RAND it does so for every drum. This replaces what was there."

H2 "Special Steps"
P "These belong to the chosen drum. Click SETTINGS, then the function's step key. Now click the steps you want to mark, and click one again to take the mark off. If a step had no hit, it gets one. You can click another drum's key in between. Click SETTINGS again when you are done."
Bullet "PROB (step key 9): the step plays only sometimes. The DATA wheel sets how often, for all of them together."
Bullet "FLAM (step key 10): the step is a quick double hit. The DATA wheel sets how far apart the two are, for all of them together."
Bullet "RPT (step key 11): the step plays several times. Click 1, 2, 4 or 8 first to choose how many."
Bullet "POLY (step key 7): gives the drum a length of its own. Click the step it should end on. It then goes round by itself, against the others. Click its last step again to give it the length of the pattern."

# -- 7. Songs --------------------------------------------------------------------------
H1 "7. Songs"
P "A song is a list of parts. Each part is one pattern, and how many times it plays before the next. There are 16 songs, of up to 250 patterns each, counting the repeats. A song goes round and round."

H2 "Playing a Song"
Bullet "Click SONG, then a step key to choose one of the 16. A dark red light is a song that has something in it. The white one is the song you have chosen."
Bullet "Click AUTO SCROLL, so that it lights. In SONG and PATTERN, AUTO SCROLL means the song plays in place of the chosen pattern."
Bullet "Press play. In a DAW, the song follows the place in your project."
Bullet "<< and >> jump to the part before or after, when the present one comes to its end."
P "Click AUTO SCROLL again to go back to the chosen pattern. If a song is empty, the chosen pattern plays."

H2 "Writing a Song"
Bullet "Click SONG and choose one of the 16."
Bullet "Click PATTERN. Make sure that AUTO SCROLL and record are both lit."
Bullet "Click a step key to put its pattern in the song. The next one goes in after it. The same pattern again makes the part play once more."
Bullet "<< and >> go from part to part, and the display shows the pattern of the part you are on. A new pattern goes in after that part."
Bullet "Right-click << or >> for the other sixteen patterns."
Bullet "Click LENGTH so that it lights, and turn the DATA wheel to set how many times this part plays. The display shows the number. Click LENGTH again to see the pattern."
Bullet "ERASE takes this part out."
Bullet "Click record again when you are done."
P "While record is lit, drums you play by hand or by MIDI also go into the pattern that is playing. Take care not to add any by accident."

H2 "Copying and Emptying a Song"
P "Click SONG. COPY, then a step key, puts a copy of the chosen song there. ERASE twice empties it."

# -- 8. Playing by Hand ----------------------------------------------------------------
H1 "8. Playing by Hand"

H2 "Recording"
P "Click record while a pattern plays, then right-click the drums' keys, or play a MIDI keyboard. What you play goes on the nearest step, and is added to what is there. By MIDI, a velocity of 110 or more is written as a hit with an accent. Click record again when you are done. The stop key ends recording too."

H2 "Repeats"
P "Click STEP REPEAT or NOTE REPEAT, then 1, 2, 4 or 8. Then hold TRIGGER with the mouse to hear it. Click the same number again for none, or right-click the STEP REPEAT or NOTE REPEAT key. To begin with, both are off."
Bullet "STEP REPEAT: the last 1, 2, 4 or 8 steps go round and round. Let go, and the pattern is where it would have been."
Bullet "NOTE REPEAT: the chosen drum plays 1, 2, 4 or 8 times a step."
Bullet "With both off, TRIGGER plays the chosen drum once."

H2 "Fills"
P "Click AUTO FILL while a pattern plays. From the next step to the end of the bar, a fill takes the place of the pattern. If the bar is nearly over, the fill waits for the next one."
P "The fills are the last four patterns of each bank, 13 to 16. To choose which one plays, click PATTERN, then right-click step key 13, 14, 15 or 16. The display shows F-1 to F-4. You can write your own: they are patterns like any other."
P "A fill comes from the same bank as the pattern that is playing. If that fill is still empty in bank B, AUTO FILL plays the one with the same number from bank A. As soon as you put a hit into B-13 to B-16, that pattern plays instead."

# -- 9. Filter and Wave Designer -------------------------------------------------------
H1 "9. Filter and Wave Designer"
P "These work only on the drums you send to them. Click the lower ON key, in the wave designer, then the drums' keys of the drums you want. Click that ON key again when you are done. No drum is sent to begin with, so until you choose some, the knobs do nothing. The SIG light shows that something is arriving."

H2 "Wave Designer"
Bullet "ATTACK: to the right, the start of each hit is harder; to the left, softer. -100 to +100%, default 0% (no change)."
Bullet "SUSTAIN: to the right, drums ring on longer; to the left, they are cut short. -100 to +100%, default 0% (no change)."

H2 "Analog Filter"
Bullet "ON, beside HPF: switches the filter in. SETTINGS, then step key 6, does the same. Default off."
Bullet "CUTOFF: where the filter begins to work. 30 Hz to 18 kHz, default 18 kHz."
Bullet "RESONANCE: makes the sound at the cutoff ring. 0 to 100%, default 0%."
Bullet "HPF: dark, the filter takes away the highs above CUTOFF. Lit, it takes away the lows below it. Default dark."

# -- 10. Tempo and Sync ----------------------------------------------------------------
H1 "10. Tempo and Sync"
P "The key with two arrows under SYNC goes between USB and INT."

H2 "In a DAW"
P "With USB lit, as it is to begin with, the pattern plays when the DAW plays, at its tempo and its place in the song. The stop key rests the pattern while the song goes on, and the play key brings it back in time."
P "With INT lit, it uses its own TEMPO. It still starts and stops with the DAW, but always from its first step."

H2 "In the Standalone"
P "The play key starts the pattern from its first step, at its own TEMPO, and stops it. It always opens stopped."

H2 "Setting the Tempo"
P "Turn the DATA wheel with TEMPO lit, or click TAP/HOLD three times or more, in time. This tempo is used only when there is nothing else to follow. While the machine follows your DAW, the red display shows the DAW's tempo, and turning the wheel does not change it."
P "If MIDI clock arrives, the pattern follows it instead, and the MIDI light comes on."

# -- 11. MIDI --------------------------------------------------------------------------
H1 "11. MIDI"
P "The drums answer to these notes, on any MIDI channel."
$table4 = @(
    @("Bass drum", "36, 35"),
    @("Snare drum", "38, 40"),
    @("Low tom", "45, 41, 43"),
    @("Mid tom", "47"),
    @("Hi tom", "50, 48"),
    @("Rim shot", "37"),
    @("Hand clap", "39"),
    @("Closed hat", "42, 44"),
    @("Open hat", "46"),
    @("Crash", "49, 55, 57"),
    @("Ride", "51, 53, 59")
)
Table @("Drum", "Notes") $table4 @(160, 272)
P "Velocity 100 is a plain hit. Softer notes are quieter, and harder ones go towards an accent. A drum plays to its end, however short the note, except that one hat ends the other. $name sends no notes."

# -- 12. Presets and Saving ------------------------------------------------------------
H1 "12. Presets and Saving"
P "Your DAW project saves everything: the sounds, all 32 patterns and the 16 songs. A preset holds the same things, so you can use them in another project."
P "The factory presets are different. They set the knobs, keys and switches, and choose a pattern. Your patterns and songs stay as they are. If a song was playing, the chosen pattern plays instead, until you switch AUTO SCROLL on again in SONG. A preset takes its own beat from the first twelve patterns, so if you have changed one of those, you hear yours."
P "Loading a preset of your own, or Init, replaces everything, your patterns and songs too. Save your work as a preset first if you want to keep it. Loading does not start or stop the pattern."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sounds and patterns, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE, at the top or on the panel: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "The tempo is used only when the pattern is not following your DAW."
$table5 = @(
    @("Warehouse", "130", "A hard, loud bass drum in front"),
    @("Second City", "122", "A little swing, and a short open hat"),
    @("Belleville Bus", "132", "Short low toms, and a quiet ride"),
    @("Rolling", "136", "A snappy snare, and a deep fall in the bass drum"),
    @("Piano Morning", "124", "Loud claps for a house tune"),
    @("Break Room", "104", "A short bass drum and a dark snare"),
    @("Late Garage", "133", "Swing, with high, short hats"),
    @("Slow Machine", "92", "A long, low bass drum"),
    @("Shuffle Floor", "126", "A triplet beat with a tight bass drum"),
    @("Tom Tour", "128", "Low, long toms"),
    @("Peak Time", "138", "The bass drum made harder by the wave designer, and a high ride"),
    @("Under Water", "124", "Bass drum, clap and hats through the filter")
)
Table @("Preset", "Tempo", "What it is") $table5 @(110, 62, 260)

# -- 13. In Omega Rack -----------------------------------------------------------------
H1 "13. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With USB lit it follows the rack's tempo, in the Standalone too. With INT lit it keeps its own TEMPO, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "It plays through its slot's own mixer channel."
Bullet "It has no sockets, so you cannot patch cables to it. To play it from a keyboard or your DAW, use MIDI."
P "See the Omega Rack manual for everything else."

# -- 14. Automation Reference ----------------------------------------------------------
H1 "14. Automation Reference"
P "Your DAW can automate these. The ranges and defaults are in the chapters above."
Bullet "Every knob of the drums, by its name: Accent Level, Bass Drum Tune, Snare Drum Snappy, Crash Tune and so on."
Bullet "For each drum: Mute, Solo and Send, for example Low Tom Mute."
Bullet "Volume, Tempo, Swing, Probability and Flam."
Bullet "Wave Attack, Wave Sustain, Filter, Filter Type, Filter Cutoff and Filter Resonance."
Bullet "Pattern: a change waits for the end of the pattern now playing. Song, Play Song and Auto Fill Plays."
Bullet "Play / Stop, Sync To Host, Record, Voice (the chosen drum) and Keys Do."
Bullet "Step Repeat, Note Repeat, Trigger (hold) and Autofill (press)."
P "The steps and the parts of the songs cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
