$ErrorActionPreference = "Stop"
# Builds "Omega BMX User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/bmx/create_manual.ps1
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
# A paragraph that leads up to a list or table (it ends in a colon) stays on the same page as its start.
function KeepWithNext() { $sel.Paragraphs.Item(1).Previous().KeepWithNext = -1 }
function P($t)   { $sel.Style = $doc.Styles("Normal");      $sel.TypeText($t); $sel.TypeParagraph(); if ($t.EndsWith(":")) { KeepWithNext } }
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
    KeepWithNext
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).bmx.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.bmx -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("8-Bit Sampled Drum Machine")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -----------------------------------------------------------------
H1 "1. Introduction"
P "$name is a drum machine that plays short, gritty 8-bit recordings, with the dry, punchy sound of early hip-hop and electro. It has 24 drums, room for 32 patterns, and a mixer with its own filter."
P "The drums sit on eight cards of three. A card plays one drum at a time, so a closed hi-hat cuts off an open one, and one tom cuts off the next. That is a large part of the sound."
P "The recordings are ours, made for this instrument."

Pic "The front panel." "bmx.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has a main stereo output. In a DAW, its sounds can also have outputs of their own; see Separate Outputs. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A beat plays, in time with your song. In the Standalone, click the play key (marked with two bars and a triangle) on the panel instead."
Bullet "Click PATT, then pads 1 to 16, to hear the beats that are already in."
Bullet "Click PADS, then the pads, to play the drums by hand."
Bullet "Click STEP. The pads are now the steps of one drum. Click SAMP and then a pad to choose which drum, click SAMP again to see the steps on the screen, and click pads to put the drum on steps or take it off."
Bullet "Turn the eight knobs under ASSIGNABLE VOICE CONTROLS to tune the drums up and down."
Bullet "Click AUTO FILL near the end of a bar."
Bullet "Click the > arrow at the top of the window to hear the presets."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. It is worth watching here, because the pads and small keys have several jobs. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Left, from the top: PAN, a fader and an assignable knob for each card, with a small key under each knob. Below them are the 24 pads, a column to a card."
Bullet "Right, from the top: TEMPO, the filter, the wave designer, METRONOME VOL and MASTER, then the function keys and the EDIT and MODE keys."
Bullet "Below them: the screen, with NO, MENU and YES under it, the arrows and the wheel (the round knob between the arrows), LENGTH, SAMP, BANK and QUAN, and at the foot record, stop, play, MUTE, SOLO and the page keys << and >>."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Faders: drag the cap, or use the mouse wheel. Double-click to go back to the default."
Bullet "Pads: in STEP and PADS, click for a loud hit and right-click for a soft one. A click with Shift held is the same as a right-click."

H2 "Controls That Do Nothing Here"
P "These are on the panel because the hardware has them. The status bar says so when you point at them."
Bullet "MIDI: there is nothing to switch. MIDI clock is followed whenever it arrives."
Bullet "SYNC, DUMP and PHONES: they belong to sockets that are not here."
Bullet "INPUT and its REC light: you cannot record sounds of your own yet."

H2 "Separate Outputs"
P "In a DAW, each channel of the mixer can have a stereo output of its own, so that you can mix it and give it effects by itself. The OUTPUTS button is in the bar above the panel, left of the preset name. Click it to change between two settings:"
Bullet "OUTPUTS: MIX: everything plays in the main stereo output. This is the default."
Bullet "OUTPUTS: SEPARATE: every sound whose own output is switched on in the DAW leaves the mix and plays there instead, as loud as it was in the mix and with the same pan."
P "Switch on or add the plugin's extra outputs in the way your DAW does it. With the VST3, a sound whose output is off in the DAW stays in the mix. With the CLAP, all the outputs are always on, so at SEPARATE every sound leaves the mix."
P "Any effect on the whole mix, such as a distortion or a filter, is not heard in the separate outputs. Any reverb or send effect stays in the main output."
P "Your project remembers the setting, and presets do not change it. Projects made before this button was there open at MIX."
P "The button is not in the Standalone or in Omega Rack. The rack has OWN OUT for each of its channels instead."

# -- 5. The Drums ----------------------------------------------------------------------
H1 "5. The Drums"
P "This is what each pad plays, from the top row down:"
$cards = @(
    @("Bass", "1, quiet", "2, louder", "3, full"),
    @("Snare", "1, quiet", "2, louder", "3, full"),
    @("Hi-hat", "Closed", "Accent, a little longer", "Open"),
    @("Toms, left", "1, highest", "2", "3"),
    @("Toms, right", "4", "5", "6, lowest"),
    @("Cymbal", "Ride 1, quiet", "Ride 2, louder", "Crash"),
    @("Perc 1", "Tambourine 1, quiet", "Tambourine 2, louder", "Rimshot"),
    @("Perc 2", "Shaker 1, quiet", "Shaker 2, louder", "Claps")
)
Table @("Card", "Pads 1 to 8", "Pads 9 to 16", "Pads 17 to 24") $cards @(84, 116, 116, 116)

H2 "Level and Pan"
Bullet "The faders set the level of each card. 0 to 100%."
Bullet "PAN: left to right. -100 to +100%, 0% in the middle."
P "Every card starts at a place of its own, close to the original's. Double-click a control to go back to it."
$mix = @(
    @("Bass", "75%", "0%", "51%"),
    @("Snare", "75%", "-50%", "100%"),
    @("Hi-hat", "60%", "+50%", "43%"),
    @("Toms 1 to 3", "70%", "-90%", "64%"),
    @("Toms 4 to 6", "70%", "+90%", "64%"),
    @("Cymbal", "65%", "-50%", "100%"),
    @("Perc 1", "65%", "-90%", "100%"),
    @("Perc 2", "70%", "+90%", "100%")
)
Table @("Card", "Default level", "Default pan", "Default DECAY") $mix @(108, 108, 108, 108)

H2 "Assignable Voice Controls"
P "Each knob here does one of four jobs for its card. Click the small key under it to go to the next job, or right-click to go back. The colour of the key shows which it is. Changing the job keeps the settings of the other three."
$jobs = @(
    @("Dark", "TUNE", "Plays the recording faster or slower. Down is lower, longer and rougher; up is higher and shorter. -24 to +24 semitones, default 0."),
    @("White", "DECAY", "How soon the drum fades. At 100% it plays to the end of its recording. On the hi-hat card it is for the closed and accent pads. 0 to 100%, defaults above."),
    @("Blue", "BITS", "Fewer bits make the drum coarser and noisier. 12 to 1, default 12 (no change)."),
    @("Orange", "DRIVE", "Distortion, from a little thicker to crushed. 0 to 100%, default 0%.")
)
Table @("Key", "Job", "What it does") $jobs @(52, 60, 320)

H2 "Mute and Solo"
P "Click MUTE or SOLO, then the small keys to choose cards. Click MUTE or SOLO again when you are done."
Bullet "MUTE: the card is silent. Its small key stays red afterwards, as a reminder."
Bullet "SOLO: only the cards you pick are heard."
P "Muting is for a whole card, however you play it. A drum that is already sounding rings to its end."

H2 "The Whole Sound"
Bullet "MASTER: the volume. 0 to 100%, default 70%."

# -- 6. Patterns -----------------------------------------------------------------------
H1 "6. Patterns"
P "There are 32 patterns, in two banks of sixteen: A-1 to A-16 and B-1 to B-16. Bank A starts with fourteen beats and two fills, and bank B is empty. Whatever you change is kept at once; there is no need to save it."
$beats = @(
    @("A-1", "Block Party", "A-9", "Ride Out"),
    @("A-2", "Two Mics", "A-10", "Slow Burn"),
    @("A-3", "Electro", "A-11", "New Wave"),
    @("A-4", "Synth Pop", "A-12", "Go Go"),
    @("A-5", "Dance Floor", "A-13", "Triplet Rap"),
    @("A-6", "Big Room", "A-14", "Marching"),
    @("A-7", "Six Toms", "A-15", "Fill, Toms"),
    @("A-8", "Shuffle", "A-16", "Fill, Snare")
)
Table @("Pattern", "Beat", "Pattern", "Beat") $beats @(62, 154, 62, 154)
P "A beat loses its name as soon as you change it."

H2 "What the Pads Do"
P "Three of the MODE keys decide this. The one in use is lit. The default is STEP."
Bullet "PATT: pads 1 to 16 choose a pattern. Pads 17 to 24 do nothing."
Bullet "STEP: the pads are the steps of the chosen drum."
Bullet "PADS: each pad plays the drum printed under it."

H2 "Choosing a Pattern"
Bullet "Click PATT, then a pad from 1 to 16. BANK goes to the other bank: dark is A, and lit is B."
Bullet "Or turn the wheel while the screen shows the steps."
P "While a pattern plays, the new one starts when it comes to its end."

H2 "Choosing a Drum"
P "There are several ways. The name of the chosen drum is at the top left of the screen."
Bullet "Click SAMP, then the drum's pad. The screen shows that drum's settings; click SAMP again for the steps."
Bullet "Click the up or down arrow, or a row on the screen."
Bullet "In PADS, play it."

H2 "Writing Steps"
P "Click STEP. Click a pad for a loud hit, or right-click for a soft one. Do the same again to take it off. An orange pad is loud, a darker one is soft, and the white one is the step playing now."
P "The pads show 24 steps at a time. If the pattern is longer, << and >> turn the page. While it plays, the page turns by itself; see FOLLOW under The Menu."
P "A step can hold one drum from each card. If you put a tom on a step, it takes the place of any other tom of that card there."

H2 "Length and Step Size"
Bullet "LENGTH: click it, then the pad the pattern should end on. For more than 24 steps, click LENGTH, then >> until you reach the page you want, then the pad. 1 to 64 steps; a new pattern has 16."
Bullet "QUAN: how long each step of this pattern is. Click for the next, right-click for the one before: 1/8, 1/8 T, 1/16, 1/16 T, 1/32. T is triplets. Default 1/16."
P "Steps beyond the end are kept, and come back if you make the pattern longer again."

H2 "Copying and Erasing"
Bullet "COPY: click it, then the pad of the pattern to copy to. Click BANK in between to reach the other bank. You go on in the copy."
Bullet "Right-click COPY to put the last pattern you copied over the one you are in."
Bullet "ERASE, then a pad: takes that drum out of the pattern. ERASE, then a small key: takes out the whole card."
Bullet "ERASE twice: empties the pattern."
Bullet "RAND: writes new steps for the chosen drum, on the places it is likely to play. Right-click for every drum. This replaces what was there."
P "There is no undo. Copy a pattern first if you want to keep it."

H2 "Songs"
P "A song is a list of parts. Each part is one pattern, and how many times it plays before the next. There are 16 songs, of up to 250 patterns each counting the repeats. They are kept with your project, and loading a preset leaves them alone."
Bullet "Click SONG. The screen shows the song's settings, and the pads become patterns to put in it. Click SONG again when you are done."
Bullet "Click a pad to put its pattern in the song, after the part you are on. BANK gives you the other sixteen. The same pattern again makes the part play once more."
Bullet "Click a setting on the screen and turn the wheel to change it. SONG chooses the song and PART the part you are on. PATT is that part's pattern, and TIMES how often it plays."
Bullet "ERASE takes the part out of the song."
Bullet "Set PLAY to ON to hear the song in place of the chosen pattern. It goes round and round. In a DAW it follows the place in your project."

# -- 7. The Screen ---------------------------------------------------------------------
H1 "7. The Screen"
H2 "The Steps"
P "The screen shows all 24 drums, a row to each, with the first at the top. Bright marks are loud hits and dimmer ones are soft. Beside them are the chosen drum, the step size, the steps in view and the length of the pattern. On the bar at the foot are the pattern and the tempo, with DAW after it while the machine follows your DAW."
Bullet "Click a step to write there directly: click for loud, right-click for soft, again to take it off."
Bullet "The left and right arrows move a mark from step to step. YES makes the hit at the mark stronger, and NO makes it weaker and then takes it off."

H2 "The Menu"
P "Click MENU, and MENU again to go back to the steps. The arrows, or a click on the screen, choose a setting. The wheel, or NO and YES, change it."
Bullet "TEMPO: the same as the knob."
Bullet "SWING: holds back every second step. 50 to 75%, default 50% (straight). Triplets have no swing."
Bullet "STEP: the same as QUAN."
Bullet "CLICK: a metronome on every beat while the pattern plays. METRONOME VOL sets its level: 0 to 100%, default 50%. Default off."
Bullet "FOLLOW: the pads and screen turn the page as the pattern plays. Turning the page yourself, or moving the mark, switches it off. Default on."

H2 "One Drum's Settings"
P "Click SAMP. The screen shows LEV, PAN, TUNE, DECAY, BITS, DRIVE, SEND, MUTE and SOLO for the chosen drum. They work as in the menu, and are the same as the controls on the panel, so they change the drum's whole card."

# -- 8. Playing by Hand ----------------------------------------------------------------
H1 "8. Playing by Hand"
H2 "Recording"
P "Click the record key (the red circle) while a pattern plays, then play the pads in PADS, or a MIDI keyboard. What you play goes on the nearest step, and is added to what is there. By MIDI, a velocity below 96 is written as a soft hit. Click record again when you are done. The stop key ends recording too."

H2 "Repeats"
P "Set STEP RPT or NOTE RPT first, then hold TRIGGER with the mouse to hear it. Click either key for the next number, or right-click for the one before: a dash (off), 1, 2, 4 and 8. Default off."
Bullet "STEP RPT: the last 1, 2, 4 or 8 steps go round and round. Let go, and the pattern is where it would have been."
Bullet "NOTE RPT: the chosen drum plays 1, 2, 4 or 8 times a step."
Bullet "With both off, TRIGGER plays the chosen drum once."

H2 "Auto Fill"
P "Click AUTO FILL while a pattern plays. From the next step to the end of the bar, a run from the snare down the toms takes the place of everything but the bass drum. A crash follows on the next beat. If the bar is nearly over, the fill waits for the next one. Every fill is different, and your pattern is not changed."

# -- 9. Filter and Wave Designer -------------------------------------------------------
H1 "9. Filter and Wave Designer"
P "These work only on the cards you send to them. Click SEND, then the small keys of the cards you want. Click SEND again when you are done. No card is sent to begin with, so until you choose some, the knobs do nothing. The SIG light shows that something is arriving."

H2 "Wave Designer"
Bullet "ATTACK: to the right, the start of each hit is harder; to the left, softer. -100 to +100%, default 0% (no change)."
Bullet "SUSTAIN: to the right, drums ring on longer; to the left, they are cut short. -100 to +100%, default 0% (no change)."

H2 "Analog Filter"
Bullet "ON: switches the filter in. Default off."
Bullet "CUTOFF: where the filter begins to work. 30 Hz to 18 kHz, default 18 kHz."
Bullet "RESONANCE: makes the sound at the cutoff ring. 0 to 100%, default 0%."
Bullet "HPF: dark, the filter takes away the highs above CUTOFF. Lit, it takes away the lows below it. Default dark."

# -- 10. Tempo and Sync ----------------------------------------------------------------
H1 "10. Tempo and Sync"
H2 "In a DAW"
P "With USB lit, as it is to begin with, the pattern plays when the DAW plays, at its tempo and its place in the song. The stop key rests the pattern while the song goes on, and the play key brings it back in time."
P "To use the machine's own TEMPO instead, click USB so that it goes dark. The pattern then still starts and stops with the DAW, but always from its first step."

H2 "In the Standalone"
P "The play key starts the pattern from its first step, at its own TEMPO, and stops it. It always opens stopped."

H2 "Tempo"
Bullet "TEMPO: 25 to 250 BPM, default 110. It is used only when there is nothing else to follow. While the machine follows your DAW, the knob and the screen show the DAW's tempo, and turning the knob does nothing until the machine goes by its own tempo again."
Bullet "TAP: click it three times or more, in time, to set the tempo."
P "If MIDI clock arrives, the pattern follows it instead of the DAW or TEMPO."

# -- 11. MIDI --------------------------------------------------------------------------
H1 "11. MIDI"
P "The drums answer to these notes, on any MIDI channel. Harder notes are louder. A drum plays to its end, however short the note."
$notes = @(
    @("Bass 1, 2, 3", "34, 35, 36", "Ride 1, 2", "59, 51 (or 53)"),
    @("Snare 1, 2, 3", "31, 40, 38", "Crash", "49 (or 55, 57)"),
    @("Closed hat", "42", "Tambourine 1, 2", "58, 54"),
    @("Accent hat", "44", "Rimshot", "37"),
    @("Open hat", "46", "Shaker 1, 2", "69, 70 (or 82)"),
    @("Tom 1, 2, 3", "50, 48, 47", "Claps", "39"),
    @("Tom 4, 5, 6", "45, 43, 41", "", "")
)
Table @("Drum", "Notes", "Drum", "Notes") $notes @(100, 100, 116, 116)

# -- 12. Presets and Saving ------------------------------------------------------------
H1 "12. Presets and Saving"
P "Your DAW project saves everything: the sounds, the mixer and all 32 patterns and the songs. A preset holds the same things, so you can use them in another project."
P "The factory presets set the sounds and choose a pattern. Your patterns and songs stay as they are. Loading a preset of your own, or Init, replaces everything, your patterns and songs too, so save your work as a preset first if you want to keep it. Loading does not start or stop the pattern."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sounds and patterns, Save as new, Delete, and Show preset folder."
Bullet "SAVE, at the top or on the panel: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "The tempo is used only when the pattern is not following your DAW."
$presets = @(
    @("Block Party", "100 BPM", "The plain kit, with a little swing"),
    @("Two Mics", "94 BPM", "Longer, lower bass drum and a rougher snare"),
    @("Electro", "118 BPM", "Hard bass drum, with claps and shakers tuned up"),
    @("Synth Pop", "126 BPM", "Big, ringing snare and bright hi-hats"),
    @("Low And Slow", "82 BPM", "Everything tuned down, long and swung"),
    @("Six Toms", "120 BPM", "Low, long toms across the speakers"),
    @("Four Bits", "88 BPM", "The whole kit crushed to four or five bits"),
    @("Filtered Floor", "124 BPM", "Hi-hats, toms and shakers through the filter")
)
Table @("Preset", "Tempo", "What it is") $presets @(110, 62, 260)

# -- 13. In Omega Rack -----------------------------------------------------------------
H1 "13. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With USB lit it follows the rack's tempo, in the Standalone too. With USB dark it keeps its own TEMPO, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "It plays in stereo through its slot's mixer channel."
Bullet "It has no sockets, so you cannot patch cables to it. To play it from another program or keyboard, use MIDI."
P "See the Omega Rack manual for everything else."

# -- 14. Automation Reference ----------------------------------------------------------
H1 "14. Automation Reference"
P "Your DAW can automate these. The ranges and defaults are in the chapters above."
Bullet "For each card (Bass, Snare, Hi-Hat, Toms 1-3, Toms 4-6, Cymbal, Perc 1 and Perc 2): Level, Pan, Tune, Decay, Bits, Drive, Mute, Solo and Send, for example Snare Tune."
Bullet "Also for each card: Control Turns, the job of its assignable knob."
Bullet "Volume, Tempo, Swing, Metronome Level and Click."
Bullet "Wave Attack, Wave Sustain, Filter, Filter Type, Filter Cutoff and Filter Resonance."
Bullet "Pattern: a change waits for the end of the pattern now playing."
Bullet "Play / Stop, Sync To Host, Record, Voice (the chosen drum) and Pads Do."
Bullet "Step Repeat, Note Repeat, Trigger (hold) and Autofill (press)."
P "The steps cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
