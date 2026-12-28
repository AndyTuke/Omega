$ErrorActionPreference = "Stop"
# Builds the LmDrum user manual (.docx) next to this script through Word automation.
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
function P($t)   { $sel.Style = $doc.Styles("Normal");      $sel.TypeText($t); $sel.TypeParagraph() }
function Br()    { $sel.InsertBreak(7) }   # wdPageBreak
function Bullet($t) { $sel.Style = $doc.Styles("List Bullet"); $sel.TypeText($t); $sel.TypeParagraph() }

# Screenshot: when an image file is given and exists in the images folder next to this script, it is
# inserted (full text width) with its caption underneath. Otherwise an italic, centred placeholder
# is written, distinct so it can be located via Find ("[Screenshot:") and replaced by artwork later.
function Pic($caption, $image = "") {
    $path = ""
    if ($image) { $path = Join-Path $PSScriptRoot ("images\" + $image) }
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
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by Behringer, Linn or any other instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -----------------------------------------------------------------
H1 "1. Introduction"
P "$name is a drum machine after the Behringer LM DRUM, which is itself modelled on the LinnDrum of 1982. It has sixteen drum sounds, 32 patterns of up to 64 steps, and a mixer with a level and a pan for every drum."
P "Like the original, it plays short recordings in 8 bits, with very little to smooth them. That gives the drums their bright, crisp edge. It also means that a drum tuned down gets rougher as well as lower. The recordings are our own; none of the original's sounds are used."
P "You can play the drums from the pads, from a MIDI keyboard or from patterns. In a DAW the patterns follow your song. A wave designer and a filter shape the drums you choose to send through them."

Pic "The whole window: the preset bar, the front panel and the status bar." "window.png"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. It starts with pattern A-1, Studio Pop, in time with your song. In the Standalone, press the PLAY key on the panel instead."
Bullet "Try the presets: click the > arrow at the top of the window."
Bullet "Press PATT, then a pad, to change pattern. The new one starts when the one playing comes to its end."
Bullet "Press PADS, then play the drums from the sixteen pads."
Bullet "Press STEP, choose a drum with a VOICE SELECT key, and click pads to put that drum on steps or take it off."
Bullet "Move the drum's slider in the MIXER to set its level, and the short slider above it to set its pan."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
P "The left half is for playing and programming, from top to bottom:"
Bullet "MIDI, USB, SYNC, RAND, STEP REPEAT, NOTE REPEAT, AUTO FILL and TRIGGER, with the TEMPO knob (RATE) and TAP to their right."
Bullet "EDIT: SAVE, COPY, ERASE and DUMP. MODE: SONG, PATT, STEP and PADS."
Bullet "LENGTH, SAMP, BANK and QUAN, with <<, MUTE, SOLO and >> below them; then the screen with NO, MENU and YES, and the wheel between its four arrows."
Bullet "RECORD, STOP and PLAY."
Bullet "The sixteen pads."
P "The right half is for the sound:"
Bullet "WAVE DESIGNER, with the SEND key, and ANALOG FILTER."
Bullet "VOLUME: INPUT and MASTER."
Bullet "TUNE, with the HI HAT DECAY knob."
Bullet "The pan sliders, the VOICE SELECT keys and the MIXER sliders, in a column for each drum."

Pic "The front panel." "panel.png"

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Sliders: drag the cap, or use the mouse wheel. A click elsewhere in the slot does nothing. Double-click to go back to the default."
Bullet "Keys: some do something else with a right-click. A click with Shift held does the same as a right-click."
Bullet "A lit key is switched on, or is waiting for you to choose something."

H2 "Keys That Do Nothing Yet"
P "The panel has the keys of the machine it is modelled on. These have no function in this version, and the status bar says so when you point at them:"
Bullet "SONG: playing patterns in a row is planned. For now, change patterns by hand or automate Pattern in your DAW."
Bullet "INPUT and the REC light above it: for sampling your own sounds."
Bullet "DUMP: for sending data out of the original by MIDI."
Bullet "SYNC: for a sync socket on the back of the original."
Bullet "MIDI: there is nothing to switch. MIDI clock is followed whenever it arrives."
P "There are no patch sockets on this instrument, so it has no patch bay and takes no cables."

# -- 5. The Drums ----------------------------------------------------------------------
H1 "5. The Drums"
P "There are sixteen sounds on fifteen mixer channels: the closed and open hi-hat share one."
P "As on the original, some drums cut each other off, because one circuit plays them all:"
Bullet "Snare and sidestick."
Bullet "Closed and open hi-hat."
Bullet "The three toms and the two congas."
P "Only one drum of each group can be on a step. If you put a snare where there is a sidestick, the sidestick is taken off."

H2 "Playing the Pads"
P "Press PADS, in MODE. Each pad now plays the drum printed under it. Where a drum has numbers, they are its loudness: 1 is soft and 2 is loud. The snare has three: 1 is the softest, 2 is soft and 3 is loud."
$pads = @(
    @("1", "Closed hi-hat, soft", "Cabasa, soft"),
    @("2", "Closed hi-hat, loud", "Cabasa, loud"),
    @("3", "Open hi-hat", "Tambourine, soft"),
    @("4", "Hi tom", "Tambourine, loud"),
    @("5", "Mid tom", "Hi conga"),
    @("6", "Lo tom", "Lo conga"),
    @("7", "Ride, soft", "Cowbell"),
    @("8", "Ride, loud", "Claps"),
    @("9", "Sidestick", "The same"),
    @("10", "Snare, softest", "The same"),
    @("11", "Snare, soft", "The same"),
    @("12", "Snare, loud", "The same"),
    @("13", "Bass, soft", "The same"),
    @("14", "Bass, loud", "The same"),
    @("15", "Crash", "The same"),
    @("16", "PERCUSSION, on or off", "The same")
)
Table @("Pad", "PERCUSSION dark", "PERCUSSION lit") $pads @(52, 190, 190)
Bullet "PERCUSSION (pad 16) switches the upper row to the percussion printed above it. The light beside the pads is on while it is."
Bullet "Right-click a pad to play its drum softly."
Bullet "Playing a pad also makes its drum the chosen drum."

Pic "The pads, with the drums printed round them." "pads.png"

H2 "The Chosen Drum"
P "One drum is always the chosen drum. It is the one that STEP, RAND, TRIGGER, NOTE REPEAT, SAMP and the screen's arrows work on. With the steps on the screen, its name is at the top left."
Bullet "Click a VOICE SELECT key to choose its drum. The key lights white."
Bullet "The HI HAT key chooses the closed hi-hat first. Click it again for the open one."
Bullet "You can also click a drum's row on the screen, beside the steps, or press the up and down arrows."

H2 "Tuning"
P "Turning a drum up makes it higher, shorter and cleaner; turning it down makes it lower, longer and rougher."
Bullet "SNARE: tunes the snare and the sidestick. 0 to 100%, default 35%."
Bullet "TOMS HI, MID and LO: 0 to 100%. Defaults 40%, 29% and 20%."
Bullet "CONGAS HI and LO: 0 to 100%. Defaults 80% and 30%."
Bullet "HI HAT DECAY: how long the closed hi-hat rings. The open one is not affected. 0 to 100%, default 35%."
P "The bass, hi-hats, ride, crash, cabasa, tambourine, cowbell and claps share one tuning, called CLOCK, so they all move together. The original has it as a small screw inside the case; here it is in the MENU (see The Screen). 15.0 to 60.0 kHz, default 26.5 kHz."

# -- 6. Patterns -----------------------------------------------------------------------
H1 "6. Patterns"
P "There are 32 patterns in two banks, A-1 to A-16 and B-1 to B-16. Each has from 1 to 64 steps, and its own length and step size. The first sixteen start with beats of our own; bank B is empty for yours. All 32 are saved with your project and with your presets."

H2 "Choosing a Pattern"
Bullet "Press PATT, then a pad. Pad 1 is pattern 1, and so on."
Bullet "BANK switches between the same pattern number in bank A (dark) and bank B (lit)."
Bullet "With the steps on the screen, the wheel goes through all 32."
P "While a pattern plays, a new one waits until it comes to its end. The pad of the pattern you chose lights orange; the pad of one still playing, if it is in the same bank, is white."

H2 "The Starting Patterns"
$beats = @(
    @("A-1", "Studio Pop", "32", "1/16"),
    @("A-2", "Straight Rock", "16", "1/16"),
    @("A-3", "Electro Funk", "32", "1/16"),
    @("A-4", "Four To The Floor", "16", "1/16"),
    @("A-5", "Half Time", "32", "1/16"),
    @("A-6", "Sidestick Ballad", "32", "1/16"),
    @("A-7", "Tom Drive", "32", "1/16"),
    @("A-8", "Shuffle", "24", "1/16 T"),
    @("A-9", "Boom Bap", "32", "1/16"),
    @("A-10", "Latin Pop", "32", "1/16"),
    @("A-11", "New Wave", "16", "1/16"),
    @("A-12", "Slow Jam", "32", "1/16"),
    @("A-13", "Six Eight", "24", "1/16"),
    @("A-14", "March", "16", "1/16"),
    @("A-15", "Fill, Toms", "16", "1/16"),
    @("A-16", "Fill, Snare", "16", "1/16")
)
Table @("Pattern", "Name", "Steps", "Step size") $beats @(72, 200, 80, 80)
P "The screen shows a pattern's name for as long as it is just as we made it. Once you change it, only its number is shown."

H2 "Writing Steps with the Pads"
P "Press STEP, in MODE. The sixteen pads are now sixteen steps of the chosen drum."
Bullet "Click a pad for a loud hit, or right-click for a soft one. Do the same again to take the hit off."
Bullet "Orange is a loud hit, dark orange a soft one, and white the step now playing."
Bullet "A pattern longer than 16 steps has more than one page. << and >> turn the page."
P "While the pattern plays, the pads and the screen turn their pages with it. Turning a page yourself, moving the white mark left or right, or pressing NO or YES to change a step stops that, so you can work in peace. To start it again, switch FOLLOW on in the MENU."

H2 "Writing Steps on the Screen"
P "The screen shows sixteen steps of every drum at once, so you can write a whole beat there, in any MODE. Click a step for a loud hit, or right-click for a soft one. The same click again takes it off. See The Screen for the order of the drums."
P "Or use the keys: the arrows move a white mark over the steps and drums, YES makes the hit there stronger, and NO makes it weaker and then removes it. If the mark is on another page, the first press only brings that page back."

H2 "Recording"
P "Press RECORD, the key with the red dot, then start the pattern: with your DAW's play button, or with PLAY in the Standalone. Drums you play from the pads, from TRIGGER or by MIDI go into the pattern while it plays, on the nearest step. New hits are added to what is there."
Bullet "Each hit is kept as loud or soft. By MIDI, a velocity of 95 or below is soft."
Bullet "Nothing is recorded while the pattern is stopped."
Bullet "STOP also switches RECORD off."
P "For a beat to play along to, switch on CLICK in the MENU."

H2 "Length and Step Size"
Bullet "LENGTH: press it, then the pad for the last step. The lit pad is the present length; it may be on another page. Use << and >> first to reach steps 17 to 64. Press LENGTH again to leave it as it was. Steps past the end are kept, and come back if you make the pattern longer."
Bullet "QUAN: how long each step is: 1/8, 1/8 T, 1/16, 1/16 T or 1/32, where T is triplets. Click for the next, right-click for the previous, or use the mouse wheel. An empty pattern starts with 16 steps of 1/16."

H2 "Swing"
P "SWING is in the MENU. It holds back every second step, for a looser feel. 50% is straight, and 75% is the most. Default 50%. It is one setting for all patterns, and does nothing to patterns with triplet steps."

H2 "Copy and Erase"
Bullet "COPY: press it, then the pad of the pattern to copy to. Press BANK first if that is in the other bank. The copy replaces what was there and becomes the chosen pattern."
Bullet "Right-click COPY to put the last pattern you copied into the present one. This also works from one $name to another, if your DAW runs them together."
Bullet "ERASE: press it twice to take every hit out of the pattern. Its length and step size stay. To erase one drum only, press ERASE and then that drum's VOICE SELECT key. HI HAT erases both hi-hats."
P "There is no undo for steps. Copy a pattern to an empty place before you try something drastic."

H2 "Random"
P "RAND writes new steps for the chosen drum in the present pattern, in place of the old ones. It favours the places where that drum usually plays: a bass drum on the first and third beats, a snare on the second and fourth, a crash at the start. Click again for another idea. Right-click for new steps for every drum."

# -- 7. Playing ------------------------------------------------------------------------
H1 "7. Playing"
H2 "Play, Stop and Tempo"
P "In a DAW, patterns play when the DAW plays."
Bullet "USB lit (the default): the pattern follows the DAW's tempo and its place in the song."
Bullet "USB dark: the pattern starts and stops with the DAW, but always from its first step and at its own TEMPO."
Bullet "STOP rests the pattern while the DAW goes on. It stays silent, even if you stop the DAW and start it again, until you press PLAY. With USB lit, it comes back in time with the song; with USB dark, from its first step. Pressing PLAY while it plays stops it too."
P "In the Standalone, PLAY starts the pattern from its first step, at its own TEMPO, and PLAY or STOP stops it. It always opens stopped. USB makes no difference there."
P "PLAY is lit while the pattern plays, and STOP while it does not."
Bullet "TEMPO (RATE): 20 to 240 BPM, default 110."
Bullet "TAP: click three times or more in time to set the tempo. It averages your last eight clicks. If you wait more than three seconds, it starts again."
P "If MIDI clock arrives, the pattern follows it instead of the DAW or TEMPO, and plays even while the DAW is stopped. Its start message plays the pattern from the first step. STOP on the panel stops the pattern, and it then waits for PLAY."

H2 "Step Repeat"
P "STEP REPEAT makes a few steps go round and round while you hold TRIGGER. Click it to choose 1, 2, 4 or 8 steps; right-click goes back, and the dash is off."
P "While the pattern plays, hold TRIGGER: the steps that have just played repeat. Let go, and the pattern carries on from where it would have been, so you never lose your place. With the pattern stopped, STEP REPEAT does nothing."

H2 "Note Repeat"
P "NOTE REPEAT plays the chosen drum over and over while you hold TRIGGER, for rolls. Click it to choose 1, 2, 4 or 8 hits a step."
P "It keeps to the steps of the pattern, swing included. When the pattern is stopped, it goes at the speed set by TEMPO. Both repeats can be on at once. If you are recording, only the first hit in each step is kept."

H2 "Trigger"
P "TRIGGER starts the repeats you have set, for as long as you hold it. With both off, it plays the chosen drum once."

H2 "Auto Fill"
P "AUTO FILL plays a drum fill to the end of the bar, or of the pattern if that comes first, then a crash and a bass drum on the next step. The pattern's own bass drum goes on under it. The fill runs from the snare down the toms, gets busier towards its end, and is different every time."
Bullet "Press it while a pattern plays. The fill starts on the next step; if only one step of the bar is left, it waits for the next bar. The key stays lit until the fill is done."
Bullet "The fill changes nothing in your pattern."
Bullet "A drum that is muted stays silent in the fill too."

H2 "Mute and Solo"
Bullet "MUTE: press it, then the VOICE SELECT keys of the drums to silence. Press MUTE again when you are done. The key of a muted drum stays red."
Bullet "SOLO: press it, then the VOICE SELECT keys of the drums you want to hear alone. You can pick several. Press SOLO again when you are done. The solo stays on until you go back and switch it off."
P "Mute and solo also silence drums played from the pads or by MIDI. A drum that is already sounding rings out. A drum that is both muted and soloed is silent."

# -- 8. The Screen ---------------------------------------------------------------------
H1 "8. The Screen"
P "The screen shows one of three pages: the steps, the MENU or the chosen drum's settings."

Pic "The screen showing the steps of a pattern." "screen-steps.png"

H2 "The Steps"
P "Each row is a drum, and each column a step. From the top, the drums are bass, snare, sidestick, closed hi-hat, open hi-hat, hi tom, mid tom, lo tom, ride, crash, cabasa, tambourine, hi conga, lo conga, cowbell and claps. Bright marks are loud hits, darker ones soft, and green ones are playing."
P "On the left are the chosen drum, the step size, the steps in view and the pattern's length. The bar at the bottom shows the pattern, and the tempo, or DAW while USB is lit."

H2 "The Menu"
P "Press MENU for the settings that have no key of their own, with the tempo and step size beside them. Press it again to go back to the steps. Choose a setting with the arrows or a click, then change it with the wheel, or with NO and YES."
Bullet "TEMPO: the same as the TEMPO knob."
Bullet "SWING: 50 to 75%, default 50%."
Bullet "STEP: the pattern's step size, the same as QUAN."
Bullet "CLICK: a metronome on each beat while the pattern plays. Default off. Its level and pan are the last sliders of the MIXER."
Bullet "FOLLOW: the pages turn with the step now playing. On each time you open the window."
Bullet "CLOCK: the tuning of every drum that has no TUNE knob. 15.0 to 60.0 kHz, default 26.5 kHz."

Pic "The MENU page." "screen-menu.png"

H2 "A Drum's Own Settings (SAMP)"
P "Press SAMP for the settings of the chosen drum in one place. They are the same settings as on the panel. Press it again to go back."
Bullet "LEV and PAN: its sliders."
Bullet "TUNE: its tuning. For a drum with no TUNE knob this is CLOCK, so it changes all of those drums."
Bullet "DEC: HI HAT DECAY. For the closed hi-hat only."
Bullet "SEND, MUTE and SOLO: on or off."

Pic "The bass drum's own settings, after pressing SAMP." "screen-drum.png"

# -- 9. The Mixer ----------------------------------------------------------------------
H1 "9. The Mixer"
P "Each drum has a column: a pan slider at the top, its VOICE SELECT key, and a level slider."
Bullet "Pan: up is left and down is right, as printed. Default 0%, in the middle."
Bullet "Level: 0 to 100%. The defaults differ, to give a balanced kit; double-click a slider to go back to them."
Bullet "CLICK, the last column, is for the metronome. Its level starts at 50%."
Bullet "MASTER, under VOLUME, sets the level of the whole instrument. 0 to 100%, default 70%."

Pic "The mixer, with the pan sliders at the top and the VOICE SELECT keys between." "mixer.png"

# -- 10. Wave Designer and Filter ------------------------------------------------------
H1 "10. Wave Designer and Filter"
P "The wave designer and the filter work only on the drums you send to them. All those drums go through together, after their levels and pans, first through the wave designer and then the filter. The other drums are not touched. No drum is sent at first, so nothing changes until you choose some."

H2 "Sending Drums"
P "Press SEND, between ATTACK and SUSTAIN. Then press the VOICE SELECT keys of the drums to send; they light orange. Press SEND again when you are done. The SIG light shows that sound is arriving."

H2 "Wave Designer"
P "It changes the shape of each hit, however loud or soft it is."
Bullet "ATTACK: the start of the hit. Turn it up for more snap, or down for a softer start. -100 to +100%, default 0% (no change). At the ends it is up to 15 dB louder or quieter."
Bullet "SUSTAIN: what rings after the start. Turn it up for longer, fuller drums, or down for short, dry ones. -100 to +100%, default 0% (no change). At the ends it is up to 24 dB louder or quieter."

H2 "Analog Filter"
Bullet "ON: switches the filter on. Default off."
Bullet "CUTOFF: where the filter works. 30 Hz to 18.0 kHz, default 18.0 kHz."
Bullet "RESONANCE: an emphasis at that point. 0 to 100%, default 0%."
Bullet "HPF: dark, the filter takes away what is above CUTOFF, for a darker sound. Lit, it takes away what is below, for a thinner one. Default dark."

H3 "Example: A Tight, Dry Bass and Snare"
Bullet "Press SEND, then the BASS and SNARE keys, then SEND again."
Bullet "Turn ATTACK up to about +50%, and SUSTAIN down to about -70%."
P "The Tight And Dry preset starts from the same idea, with the toms sent too."

# -- 11. MIDI --------------------------------------------------------------------------
H1 "11. MIDI"
P "The drums answer to these notes, on any MIDI channel. Velocity sets how loud a hit is. A drum always rings to its end, however short the note."
$notes = @(
    @("Bass", "36", "35"),
    @("Snare", "40", "38"),
    @("Sidestick", "37", ""),
    @("Closed hi-hat", "42", "44"),
    @("Open hi-hat", "46", ""),
    @("Hi tom", "50", ""),
    @("Mid tom", "47", "48"),
    @("Lo tom", "45", "41, 43"),
    @("Ride", "51", "59"),
    @("Crash", "49", "57"),
    @("Cabasa", "69", ""),
    @("Tambourine", "54", ""),
    @("Hi conga", "63", "62"),
    @("Lo conga", "64", ""),
    @("Cowbell", "56", ""),
    @("Claps", "39", "")
)
Table @("Drum", "Note", "Also answers to") $notes @(172, 100, 160)
P "Other notes do nothing. MIDI clock is described in Play, Stop and Tempo."

# -- 12. Presets and Saving ------------------------------------------------------------
H1 "12. Presets and Saving"
P "Your DAW project saves everything: the sound, the mixer and all 32 patterns. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces every setting, TEMPO, USB and the mixer included, and all 32 patterns. It does not start or stop the pattern. Save your own work as a preset first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings and patterns, Save as new, Delete, and Show preset folder."
Bullet "SAVE, in the bar or on the panel: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "Each one has a sound of its own, and comes with the starting patterns, with one of them chosen. The tempo is used only when the pattern is not following your DAW."
$presets = @(
    @("Studio Kit", "A-1, Studio Pop", "112 BPM", "The plain kit, spread across the stereo field."),
    @("Purple Funk", "A-3, Electro Funk", "118 BPM", "Low-tuned kit, with snare and claps through the wave designer."),
    @("Slow And Deep", "A-12, Slow Jam", "84 BPM", "Tuned well down, with a longer bass drum and plenty of swing."),
    @("Tight And Dry", "A-11, New Wave", "132 BPM", "Bass, snare and toms cut short, with more snap."),
    @("Filtered Top", "A-4, Four To The Floor", "124 BPM", "Hi-hats, tambourine, claps and cabasa through the filter."),
    @("Crunched Low", "A-9, Boom Bap", "92 BPM", "Nearly everything tuned very low, for the roughest sound.")
)
Table @("Preset", "Pattern", "Tempo", "Sound") $presets @(90, 120, 62, 160)

# -- 13. In Omega Rack -----------------------------------------------------------------
H1 "13. In Omega Rack"
P "In a slot of Omega Rack the panel works as it does here, and uses the same presets. These points are different:"
Bullet "USB lit follows the rack's tempo. With USB dark it keeps its own TEMPO, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "It plays in stereo through its slot's mixer channel."
Bullet "It has no sockets, so you cannot patch cables between its drums and the other instruments."
P "See the Omega Rack manual for everything else."

# -- 14. Automation Reference ----------------------------------------------------------
H1 "14. Automation Reference"
P "Your DAW can automate these. The ranges and defaults not given here are in the chapters above."
Bullet "Bass Level to Claps Level, and Bass Pan to Claps Pan: one of each for every mixer channel."
Bullet "Snare Tune, Hi Tom Tune, Mid Tom Tune, Lo Tom Tune, Hi Conga Tune, Lo Conga Tune, Hi-Hat Decay and Drum Clock (CLOCK in the MENU)."
Bullet "Volume (MASTER), Tempo, Swing, Click Level and Click Pan."
Bullet "Wave Attack, Wave Sustain, Filter Cutoff, Filter Resonance, Filter (off or on) and Filter Type (Low Pass or High Pass)."
Bullet "Pattern: A-1 to B-16. A change waits for the end of the pattern now playing."
Bullet "Play / Stop, Sync To Host (USB), Record and Click."
Bullet "Voice (the chosen drum) and Pads Do (Pattern, Step or Pads)."
Bullet "Step Repeat and Note Repeat (Off, 1, 2, 4 or 8), Trigger (hold) and Autofill (press)."
Bullet "Bass Mute to Claps Mute, Bass Solo to Claps Solo, and Bass Send to Claps Send: one of each for every mixer channel."
P "The steps of the patterns cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
