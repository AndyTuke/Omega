$ErrorActionPreference = "Stop"
# Builds "Omega LmDrum User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/lmdrum/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).lmdrum.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.lmdrum -split "\.")[0..1] -join "."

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
P "$name is a drum machine that plays 8-bit recordings, in the style of the studio machines of the early eighties: crisp, clean and tight. It has sixteen drums, 32 patterns, a mixer with a pan and a level for each drum, and a filter of its own."
P "Nothing smooths the recordings when you change their speed, so a drum tuned down gets rougher as well as lower. Use that as much as the sounds themselves."
P "The recordings are ours, made for this instrument."

Pic "The front panel." "lmdrum.jpg"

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
Bullet "Click STEP. The pads are now the steps of one drum. Click a VOICE SELECT key to choose which drum, and click pads to put it on steps or take it off."
Bullet "Turn the TUNE knobs, and slide the MIXER sliders."
Bullet "Click AUTO FILL near the end of a bar."
Bullet "Click the > arrow at the top of the window to hear the presets."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. It is worth watching here, because the pads and VOICE SELECT keys have several jobs. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Top left: the function keys, with EDIT and MODE below them, and TEMPO RATE and TAP beside them."
Bullet "Middle left: LENGTH, SAMP, BANK and QUAN, the page keys << and >>, MUTE, SOLO, record, stop and play; then the screen, with NO, MENU and YES under it, the arrows and the wheel (the round knob between the arrows)."
Bullet "Bottom left: the sixteen pads."
Bullet "Right, from the top: the wave designer, the filter and MASTER; the TUNE knobs; then, for each drum, a pan slider, a VOICE SELECT key and a level slider."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Sliders: drag the cap, or use the mouse wheel. Double-click to go back to the default."
Bullet "Pads: in STEP and PADS, click for a loud hit and right-click for a soft one. A click with Shift held is the same as a right-click."

H2 "Controls That Do Nothing Here"
P "These are on the panel because the hardware has them. The status bar says so when you point at them."
Bullet "MIDI: there is nothing to switch. MIDI clock is followed whenever it arrives."
Bullet "SYNC and DUMP: they belong to sockets that are not here."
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
P "There are sixteen drums, and up to ten can sound at once. Some share a voice and cut each other off:"
Bullet "Snare and sidestick."
Bullet "Closed and open hi-hat."
Bullet "All three toms and both congas."

H2 "The Pads"
P "Click PADS, and each pad plays the drum printed by it. The numbers are strengths, softest first."
$pads = @(
    @("1, 2", "Closed hi-hat 1, 2", "9", "Sidestick"),
    @("3", "Open hi-hat", "10, 11, 12", "Snare 1, 2, 3"),
    @("4, 5, 6", "Hi, mid and lo tom", "13, 14", "Bass 1, 2"),
    @("7, 8", "Ride 1, 2", "15", "Crash")
)
Table @("Pad", "Drum", "Pad", "Drum") $pads @(62, 154, 62, 154)
P "Pad 16, PERCUSSION, switches the upper row to the drums printed above it, and the small light beside the pads comes on. Click it again to go back."
$perc = @(
    @("1, 2", "Cabasa 1, 2", "6", "Lo conga"),
    @("3, 4", "Tambourine 1, 2", "7", "Cowbell"),
    @("5", "Hi conga", "8", "Claps")
)
Table @("Pad", "Drum", "Pad", "Drum") $perc @(62, 154, 62, 154)

H2 "Tune"
Bullet "SNARE: the snare and the sidestick. 0 to 100%, default 35%."
Bullet "TOMS, HI, MID and LO: 0 to 100%. Defaults 40%, 29% and 20%."
Bullet "CONGAS, HI and LO: 0 to 100%. Defaults 80% and 30%."
Bullet "HI HAT DECAY: how long the closed hi-hat lasts. 0 to 100%, from about 10 to 100 milliseconds. Default 35%."
P "The other drums share one speed: the bass, the hi-hats, the ride, the crash, the cabasa, the tambourine, the cowbell and the claps. CLOCK in the menu sets it for all of them at once; see The Menu."

H2 "The Mixer"
Bullet "The long sliders set the level of each drum. 0 to 100%. Double-click one to go back to its own default."
Bullet "The short sliders set the pan, with left at the top. -100 to +100%, default 0% (the middle)."
Bullet "CLICK, the last pair, is for the metronome, which you switch on in the menu. Level: 0 to 100%, default 50%. Pan: default 0%."
Bullet "MASTER: the volume. 0 to 100%, default 70%."
P "Both hi-hats share one pair of sliders."

H2 "Mute and Solo"
P "Click MUTE or SOLO, then the VOICE SELECT keys to choose drums. Click MUTE or SOLO again when you are done."
Bullet "MUTE: the drum is silent, however you play it. Its key stays red afterwards, as a reminder."
Bullet "SOLO: only the drums you pick are heard."
P "A drum that is already sounding rings to its end."

# -- 6. Patterns -----------------------------------------------------------------------
H1 "6. Patterns"
P "There are 32 patterns, in two banks of sixteen: A-1 to A-16 and B-1 to B-16. Bank A starts with fourteen beats and two fills, and bank B is empty. Whatever you change is kept at once; there is no need to save it."
$beats = @(
    @("A-1", "Studio Pop", "A-9", "Boom Bap"),
    @("A-2", "Straight Rock", "A-10", "Latin Pop"),
    @("A-3", "Electro Funk", "A-11", "New Wave"),
    @("A-4", "Four To The Floor", "A-12", "Slow Jam"),
    @("A-5", "Half Time", "A-13", "Six Eight"),
    @("A-6", "Sidestick Ballad", "A-14", "March"),
    @("A-7", "Tom Drive", "A-15", "Fill, Toms"),
    @("A-8", "Shuffle", "A-16", "Fill, Snare")
)
Table @("Pattern", "Beat", "Pattern", "Beat") $beats @(62, 154, 62, 154)
P "A beat loses its name as soon as you change it."

H2 "What the Pads Do"
P "Three of the MODE keys decide this. The one in use is lit. The default is STEP."
Bullet "PATT: the pads choose a pattern."
Bullet "STEP: the pads are the steps of the chosen drum."
Bullet "PADS: each pad plays the drum printed by it."

H2 "Choosing a Pattern"
Bullet "Click PATT, then a pad. BANK goes to the other bank: dark is A, and lit is B."
Bullet "Or turn the wheel while the screen shows the steps."
P "While a pattern plays, the new one starts when it comes to its end."

H2 "Choosing a Drum"
P "There are several ways. The name of the chosen drum is at the top left of the screen."
Bullet "Click its VOICE SELECT key, which lights. The hi-hat's key goes between the closed and the open one."
Bullet "Click the up or down arrow, or a row on the screen."
Bullet "In PADS, play it."

H2 "Writing Steps"
P "Click STEP. Click a pad for a loud hit, or right-click for a soft one. Do the same again to take it off. An orange pad is loud, a darker one is soft, and the white one is the step playing now."
P "The pads show 16 steps at a time. If the pattern is longer, << and >> turn the page. While it plays, the page turns by itself; see FOLLOW under The Menu."
P "Drums that share a voice cannot be on the same step. If you put a sidestick on a step, it takes the place of a snare there."

H2 "Length and Step Size"
Bullet "LENGTH: click it, then the pad the pattern should end on. For more than 16 steps, click LENGTH, then >> until you reach the page you want, then the pad. 1 to 64 steps; a new pattern has 16."
Bullet "QUAN: how long each step of this pattern is. Click for the next, right-click for the one before: 1/8, 1/8 T, 1/16, 1/16 T, 1/32. T is triplets. Default 1/16."
P "Steps beyond the end are kept, and come back if you make the pattern longer again."

H2 "Copying and Erasing"
Bullet "COPY: click it, then the pad of the pattern to copy to. Click BANK in between to reach the other bank. You go on in the copy."
Bullet "Right-click COPY to put the last pattern you copied over the one you are in."
Bullet "ERASE, then a VOICE SELECT key: takes that drum out of the pattern. The hi-hat's key takes out both hi-hats."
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
P "The screen shows all sixteen drums, a row to each, with the bass at the top. Bright marks are loud hits and dimmer ones are soft. Beside them are the chosen drum, the step size, the steps in view and the length of the pattern. On the bar at the foot are the pattern and the tempo, with DAW after it while the machine follows your DAW."
Bullet "Click a step to write there directly: click for loud, right-click for soft, again to take it off."
Bullet "The left and right arrows move a mark from step to step. YES makes the hit at the mark stronger, and NO makes it weaker and then takes it off."

H2 "The Menu"
P "Click MENU, and MENU again to go back to the steps. The arrows, or a click on the screen, choose a setting. The wheel, or NO and YES, change it."
Bullet "TEMPO: the same as the knob."
Bullet "SWING: holds back every second step. 50 to 75%, default 50% (straight). Triplets have no swing."
Bullet "STEP: the same as QUAN."
Bullet "CLICK: a metronome on every beat while the pattern plays. The CLICK sliders set its level and pan. Default off."
Bullet "FOLLOW: the pads and screen turn the page as the pattern plays. Turning the page yourself, or moving the mark, switches it off. Default on."
Bullet "CLOCK: the speed of every drum that has no TUNE knob. Lower is deeper, longer and rougher. 15 to 60 kHz, default 26.5 kHz."

H2 "One Drum's Settings"
P "Click SAMP. The screen shows LEV, PAN, TUNE, SEND, MUTE and SOLO for the chosen drum, and DEC for the closed hi-hat. They work as in the menu, and are the same as the controls on the panel. For a drum with no TUNE knob, TUNE is CLOCK, so it changes all the drums that share it. Click SAMP again for the steps."

# -- 8. Playing by Hand ----------------------------------------------------------------
H1 "8. Playing by Hand"
H2 "Recording"
P "Click the record key (the red circle) while a pattern plays, then play the pads in PADS, or a MIDI keyboard. What you play goes on the nearest step, and is added to what is there. By MIDI, a velocity below 96 is written as a soft hit. Click record again when you are done. The stop key ends recording too."

H2 "Repeats"
P "Set STEP REPEAT or NOTE REPEAT first, then hold TRIGGER with the mouse to hear it. Click either key for the next number, or right-click for the one before: a dash (off), 1, 2, 4 and 8. Default off."
Bullet "STEP REPEAT: the last 1, 2, 4 or 8 steps go round and round. Let go, and the pattern is where it would have been."
Bullet "NOTE REPEAT: the chosen drum plays 1, 2, 4 or 8 times a step."
Bullet "With both off, TRIGGER plays the chosen drum once."

H2 "Auto Fill"
P "Click AUTO FILL while a pattern plays. From the next step to the end of the bar, a run from the snare down the toms takes the place of everything but the bass drum. A crash follows on the next beat. If the bar is nearly over, the fill waits for the next one. Every fill is different, and your pattern is not changed."

# -- 9. Filter and Wave Designer -------------------------------------------------------
H1 "9. Filter and Wave Designer"
P "These work only on the drums you send to them. Click SEND, then the VOICE SELECT keys of the drums you want. Click SEND again when you are done. No drum is sent to begin with, so until you choose some, the knobs do nothing. The SIG light shows that something is arriving."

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
P "To use the machine's own TEMPO RATE instead, click USB so that it goes dark. The pattern then still starts and stops with the DAW, but always from its first step."

H2 "In the Standalone"
P "The play key starts the pattern from its first step, at its own TEMPO RATE, and stops it. It always opens stopped."

H2 "Tempo"
Bullet "TEMPO RATE: 20 to 240 BPM, default 110. It is used only when there is nothing else to follow. While the machine follows your DAW, the knob and the screen show the DAW's tempo, and turning the knob does nothing until the machine goes by its own tempo again."
Bullet "TAP: click it three times or more, in time, to set the tempo."
P "If MIDI clock arrives, the pattern follows it instead of the DAW or TEMPO RATE."

# -- 11. MIDI --------------------------------------------------------------------------
H1 "11. MIDI"
P "The drums answer to these notes, on any MIDI channel. Harder notes are louder. A drum plays to its end, however short the note, unless another that shares its voice cuts it off."
$notes = @(
    @("Bass", "36", "35", "Ride", "51", "59"),
    @("Snare", "40", "38", "Crash", "49", "57"),
    @("Sidestick", "37", "", "Cabasa", "69", ""),
    @("Closed hat", "42", "44", "Tambourine", "54", ""),
    @("Open hat", "46", "", "Hi conga", "63", "62"),
    @("Hi tom", "50", "", "Lo conga", "64", ""),
    @("Mid tom", "47", "48", "Cowbell", "56", ""),
    @("Lo tom", "45", "41, 43", "Claps", "39", "")
)
Table @("Drum", "Note", "Or", "Drum", "Note", "Or") $notes @(86, 60, 70, 86, 60, 70)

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
    @("Studio Kit", "112 BPM", "The plain kit, spread across the speakers"),
    @("Purple Funk", "118 BPM", "Drums tuned down, with big claps and a little swing"),
    @("Slow And Deep", "84 BPM", "Low, long and swung"),
    @("Tight And Dry", "132 BPM", "Hard, short hits for a new wave beat"),
    @("Filtered Top", "124 BPM", "Hi-hats, claps, cabasa and tambourine through the filter"),
    @("Crunched Low", "92 BPM", "Everything as low and rough as it goes, or nearly")
)
Table @("Preset", "Tempo", "What it is") $presets @(110, 62, 260)

# -- 13. In Omega Rack -----------------------------------------------------------------
H1 "13. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With USB lit it follows the rack's tempo, in the Standalone too. With USB dark it keeps its own TEMPO RATE, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "It plays in stereo through its slot's mixer channel."
Bullet "It has no sockets, so you cannot patch cables to it. To play it from another program or keyboard, use MIDI."
P "See the Omega Rack manual for everything else."

# -- 14. Automation Reference ----------------------------------------------------------
H1 "14. Automation Reference"
P "Your DAW can automate these. The ranges and defaults are in the chapters above."
Bullet "For each drum (both hi-hats together as Hi-Hat): Level, Pan, Mute, Solo and Send, for example Lo Tom Pan."
Bullet "Snare Tune, Hi Tom Tune, Mid Tom Tune, Lo Tom Tune, Hi Conga Tune, Lo Conga Tune, Hi-Hat Decay and Drum Clock."
Bullet "Volume, Tempo, Swing, Click, Click Level and Click Pan."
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
