#include "UI/Sp12Editor.h"
#include "UI/Sp12Print.h"

#include <UI/CharacterScreen.h>

#include <omega_sp12_art.h>

namespace omega::sp12
{
using namespace omega::ui;
using print::picture;
namespace
{
const juce::Colour red { 0xffff2a34 }, blueKey { 0xff2f66c8 }, redKey { 0xffd23232 }, blackKey { 0xff111214 };
const juce::Colour glass { 0xff9aa468 }, dots { 0xff20261a };
constexpr int small = 30, pad = 26, big = 46;
const juce::String soundFiles { "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3" };

// The display's own signs: bars of one to eight dots, the two repeat signs, a quarter note, and where the peak was.
constexpr CharacterScreen::Sign bar (int height) noexcept
{
    const auto c = (unsigned char) (0xff00u >> height & 0xffu);
    return { c, c, c, c, c };
}
constexpr CharacterScreen::Sign ownSigns[] = { bar (0), bar (1), bar (2), bar (3), bar (4), bar (5), bar (6), bar (7), bar (8),
                                               { 0x7f, 0x00, 0x7f, 0x00, 0x14 }, { 0x14, 0x00, 0x7f, 0x00, 0x7f }, { 0x30, 0x78, 0x78, 0x3f, 0x00 }, { 0x00, 0x00, 0xff, 0x00, 0x00 } };
} // namespace

Sp12Editor::Sp12Editor (Sp12Processor& p) : PanelEditor (p), processor (p)
{
    setInk (print::ink, juce::Colour (0xff1c2240), print::ink);
    setFace ({ omega_sp12_art::facesp12_jpg, omega_sp12_art::facesp12_jpgSize });
    hideTitle();
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle), under = juce::String (p.getProductInfo().panelLine1)] (juce::Graphics& g) { print::paint (g, title, under); });
    addKnobs();
    addLamps();
    addKeys();
    processor.onOpenFile = [this] (int sound) { chooseFile (sound); };
    onTimer = [this]
    {
        ++clock;
        // An arrow held down goes on by itself after a moment.
        if (arrowHeld != numKeys && ++heldFor > 8 && heldFor % 2 == 0)
            processor.keyMoved (arrowHeld, true, false);
        refresh();
    };
    refresh();
    finish();
}

Sp12Editor::~Sp12Editor() { processor.onOpenFile = nullptr; }

void Sp12Editor::addKnobs()
{
    for (const auto& [k, x, y] : { std::tuple { (int) gain, print::gainX, print::moduleKeys }, { (int) volume, print::mixX, print::knobsY }, { (int) metronome, print::metronomeX, print::knobsY } })
    {
        auto& made = knob (knobSpecs[k].id, {}, picture.spot (x, y).x, picture.spot (x, y).y, 44);
        made.setBody (OmegaLookAndFeel::Body::ringed);
        made.setScale (OmegaLookAndFeel::Scale::none);
    }
    for (int i = 0; i < numSliders; ++i)
    {
        const auto at = picture.spot (print::column (i), print::sliderMiddle);
        chromeFader (knobSpecs[i].id, at.x, at.y, (int) print::sliderLength);
    }
}

void Sp12Editor::addLamps()
{
    auto lcd = std::make_unique<CharacterScreen> (16, 2, ownSigns, glass, dots);
    screen = lcd.get();
    addCustom (std::move (lcd), picture.box (1150, 92, 1366, 148).toNearestInt());

    const auto place = [this] (float px, float py, int which)
    {
        const auto at = picture.spot (px, py);
        lamp (at.x, at.y, red, [this, which] { return seen.lit (which); }, 10);
    };
    for (int m = 0; m < 4; ++m)
        place (print::moduleX[(size_t) m], print::moduleLamps, Sp12Engine::setUpLamp + m);
    place (print::modeLampX, 302, Sp12Engine::songLamp);
    place (print::modeLampX, 342, Sp12Engine::segmentLamp);
    for (int i = 0; i < 3; ++i)
        place (print::lampColumn, print::performLamps[(size_t) i], Sp12Engine::tuneLamp + i);
    for (int b = 0; b < numBanks; ++b)
        place (print::lampColumn, print::bankLamps[(size_t) b], Sp12Engine::bankLamp + b);
    place (print::runX, 521, Sp12Engine::runLamp);
    place (print::recordX, 521, Sp12Engine::recordLamp);
}

LedButton& Sp12Editor::key (Key k, float px, float py, int height, juce::Colour plastic, const juce::String& hint)
{
    const auto at = picture.spot (px, py);
    auto& b = led ({}, at.x, at.y, LedButton::Look::keyBlock, plastic.brighter (0.25f), height);
    b.setLook (LedButton::Look::keyBlock, height).setBare().setRestColour (plastic);
    b.setHint (hint, &status);
    b.onDown = [this, k, &b] (bool secondary)
    {
        // A play key is struck harder the lower down it is hit, for DYNAMIC BUTTONS.
        const float low = juce::jlimit (0.0f, 1.0f, (float) b.getMouseXYRelative().y / (float) juce::jmax (1, b.getHeight()));
        processor.keyMoved (k, true, secondary, k >= keyPlay ? juce::jlimit (20, 127, juce::roundToInt (20.0f + 120.0f * low)) : 127);
        if (k == keyLess || k == keyMore)
        {
            arrowHeld = k;
            heldFor = 0;
        }
    };
    b.onUp = [this, k]
    {
        processor.keyMoved (k, false, false);
        arrowHeld = numKeys;
    };
    if (height == big) // hollow in the middle, its edges catching the light from above
        b.drawSign = [] (juce::Graphics& g, juce::Point<float> c)
        {
            constexpr float out = 20.5f, in = 15.5f;
            static constexpr struct { float x0, y0, x1, y1, light; } slopes[] = { { -1, -1, 1, -1, 0.26f }, { -1, -1, -1, 1, 0.12f }, { 1, -1, 1, 1, 0.07f }, { -1, 1, 1, 1, -0.50f } };
            for (const auto& s : slopes)
            {
                juce::Path edge;
                edge.addQuadrilateral (c.x + s.x0 * out, c.y + s.y0 * out, c.x + s.x1 * out, c.y + s.y1 * out, c.x + s.x1 * in, c.y + s.y1 * in, c.x + s.x0 * in, c.y + s.y0 * in);
                g.setColour (s.light > 0.0f ? juce::Colours::white.withAlpha (s.light) : juce::Colours::black.withAlpha (-s.light));
                g.fillPath (edge);
            }
            g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::black.withAlpha (0.45f), c.y - in, juce::Colours::white.withAlpha (0.07f), c.y + in));
            g.fillRect (juce::Rectangle<float> (2.0f * in, 2.0f * in).withCentre (c));
        };
    return b;
}

void Sp12Editor::addKeys()
{
    constexpr const char* modules[] = {
        "SET-UP: then two digits, 11 to 23, for what is listed beside it. Press it again to leave",
        "CASSETTE/DISK: everything is kept in your project. Press 2, then 6, then a play key to load a sound file there. Press it again to leave",
        "SYNC: 1 its own clock, 2 MIDI clock, 3 the DAW's song, then ENTER. Press it again to leave",
        "SAMPLE: shows how loud SAMPLE IN is. 7 waits for a sound and records it, 9 records at once. Press it again to leave" };
    for (int m = 0; m < 4; ++m)
        key ((Key) (keySetUp + m), print::moduleX[(size_t) m], print::moduleKeys, small, m == 3 ? redKey : blueKey, modules[m]);

    key (keyMode, print::modeX, print::programKeys, small, blueKey, "SONG/SEGMENT: plays and builds songs, or plays and records segments");
    constexpr const char* functions[] = {
        "TRIGGER, in a song: clicks from this step on, as often as the arrows choose. METRONOME, for segments: how often it clicks",
        "REPEAT, in a song: where a repeat begins, and the next time where it ends and how often. SWING, for segments: how late the off-beats come",
        "SUBSONG, in a song: plays another song here and comes back. COPY, for segments: to another number, or to its own to make it longer",
        "END, in a song: twice to end, then REPEAT to go round, or two digits to go on with another song. TIME SIGNATURE, for segments",
        "INSERT, in a song: an empty step here. SEGMENT LENGTH: bars, ENTER, beats, ENTER. Or RUN/STOP to begin counting, and again at the end",
        "DELETE, in a song: takes this step out. ERASE: a segment by its number, or a sound by its play key. While recording, turns erasing on and off",
        "TEMPO CHANGE, in a song: faster or slower from here. AUTO CORRECT, for segments: the nearest places that recording allows",
        "MIX CHANGE, in a song: another mix from here. STEP PROGRAM, for segments: one place at a time with the arrows; the play keys write" };
    for (int i = 0; i < keysInBank; ++i)
        key ((Key) (keyTrigger + i), print::column (i), print::programKeys, small, blueKey, functions[i]);

    key (keyPerform, print::modeX, print::performLamps[1], small, blueKey, "What the sliders do: TUNE/DECAY or MIX, for the eight sounds of the bank");
    key (keySelect, print::modeX, print::keysY, small, blueKey, "SELECT: the next of the four banks of sounds");
    for (int i = 0; i < keysInBank; ++i)
    {
        auto& b = key ((Key) (keyPlay + i), print::column (i), print::keysY, big, blackKey, {});
        b.setHint ([this, i] { return soundOf (i) + ": plays it, and records it while recording. Right-click: over and over, as with TAP/REPEAT. Drop a sound file here to load it"; }, &status);
        playKeys[(size_t) i] = &b;
    }
    key (keyTap, print::tapX, print::keysY, big, blackKey, "TAP/REPEAT: after TEMPO, tap the speed on it. Held, play keys repeat; with the mouse, right-click the play key instead");
    key (keyRun, print::runX, print::keysY, big, blackKey, "RUN/STOP: plays the segment or the song. Right-click: begins recording the segment. In a DAW it plays while the DAW does");
    key (keyRecord, print::recordX, print::keysY, small, redKey, "RECORD/EDIT: recording the segment on or off; with SONG lit, editing the song on or off");

    constexpr const char* master[] = { "TEMPO: then four digits, the last a tenth; or the arrows, slider 1, or taps on TAP/REPEAT. ENTER when it is right", "Less, or the one before. Hold it to go on", "More, or the next one. Hold it to go on",
                                       "ENTER: takes what the display shows. With half a number typed, starts that number again" };
    constexpr Key masterKeys[] = { keyTempo, keyLess, keyMore, keyEnter };
    for (size_t i = 0; i < print::masterKeys.size(); ++i)
        key (masterKeys[i], print::masterKeys[i], print::masterRow, small, blueKey, master[i]);
    const juce::String digit { "A number: two digits choose a segment or a song, 00 to 99" };
    for (int i = 0; i < 9; ++i)
        key ((Key) (key0 + 1 + i), print::padColumns[(size_t) (i % 3)], print::padRows[(size_t) (i / 3)], pad, blueKey, i == 6 ? "7, and NO to a question" : i == 8 ? "9, and YES to a question" : digit);
    key (key0, print::padColumns[1], print::padRows[3], pad, blueKey, digit);
}

// ---- Sound files

int Sp12Editor::bankShown() const noexcept
{
    for (int b = 0; b < numBanks; ++b)
        if (seen.lit (Sp12Engine::bankLamp + b))
            return b;
    return 0;
}

juce::String Sp12Editor::soundOf (int playKey) const { return processor.soundName (bankShown() * keysInBank + playKey); }

void Sp12Editor::chooseFile (int sound)
{
    chooser = std::make_unique<juce::FileChooser> ("Load a sound into " + juce::String (soundNames[sound]), juce::File(), soundFiles);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe = juce::Component::SafePointer<Sp12Editor> (this), sound] (const juce::FileChooser& c)
    {
        if (safe != nullptr && c.getResult() != juce::File())
            safe->loadFile (sound, c.getResult());
    });
}

void Sp12Editor::loadFile (int sound, const juce::File& file)
{
    const auto result = processor.loadSound (sound, file);
    status.show (result.wasOk() ? juce::String (soundNames[sound]) + " now plays " + processor.soundName (sound) : result.getErrorMessage());
}

bool Sp12Editor::isInterestedInFileDrag (const juce::StringArray& files)
{
    return std::any_of (files.begin(), files.end(), [] (const juce::String& f) { return juce::WildcardFileFilter (soundFiles, {}, {}).isFileSuitable (juce::File (f)); });
}

// On a play key it goes to that place of the bank, anywhere else to the first USER key; more files, to the places after it.
void Sp12Editor::filesDropped (const juce::StringArray& files, int x, int y)
{
    int to = user1;
    for (int i = 0; i < keysInBank; ++i)
        if (playKeys[(size_t) i]->getScreenBounds().contains (localPointToGlobal (juce::Point<int> (x, y))))
            to = bankShown() * keysInBank + i;
    for (const auto& f : files)
        if (to < numSounds && isInterestedInFileDrag ({ f }))
            loadFile (to++, juce::File (f));
}

void Sp12Editor::refresh()
{
    seen = processor.view();
    screen->show ({ seen.lcd.text.begin(), seen.lcd.text.end() }, clock / 6 % 2 == 0 ? seen.lcd.cursor : -1);
}
} // namespace omega::sp12
