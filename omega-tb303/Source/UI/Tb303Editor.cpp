#include "UI/Tb303Editor.h"
#include "UI/Tb303Print.h"

#include <omega_tb303_art.h>

namespace omega::tb303
{
using namespace omega::bassline;
using namespace omega::ui;
namespace
{
constexpr float degree = juce::MathConstants<float>::pi / 180.0f;
const juce::Colour red { 0xffff2a34 }, metal { 0xffb9b4a9 };

juce::Image imageOf (const char* data, int size) { return juce::ImageCache::getFromMemory (data, size); }
} // namespace

Tb303Editor::Tb303Editor (Tb303Processor& p) : BassLinePanel (p, print::picture, red)
{
    setInk (print::ink, print::paper, print::ink);
    setFace ({ omega_tb303_art::facetb303_jpg, omega_tb303_art::facetb303_jpgSize }, true);
    hideTitle();
    const auto& product = p.getProductInfo();
    paintExtras ([title = juce::String (product.panelTitle), line = juce::String (product.panelLine1), side = juce::String (product.panelLine2),
                  round = imageOf (omega_tb303_art::sticker1_png, omega_tb303_art::sticker1_pngSize),
                  wide = imageOf (omega_tb303_art::sticker2_png, omega_tb303_art::sticker2_pngSize),
                  torn = imageOf (omega_tb303_art::sticker3_png, omega_tb303_art::sticker3_pngSize),
                  black = imageOf (omega_tb303_art::sticker4_png, omega_tb303_art::sticker4_pngSize),
                  tall = imageOf (omega_tb303_art::sticker5_png, omega_tb303_art::sticker5_pngSize)] (juce::Graphics& g)
                 {
                     print::paint (g, title, line, side);
                     print::stickers (g, round, wide, torn, black, tall);
                 });

    static constexpr const char* small[] = { "tune", "cutoff", "resonance", "envelope", "decay", "accent" };
    for (size_t i = 0; i < print::smallKnobs.size(); ++i)
        turning (small[i], print::smallKnobs[i], print::smallRow, false);
    addSelectors();
    addBack();
    addKeys();
    finish();
}

omega::ui::PanelKnob& Tb303Editor::turning (const char* id, float px, float py, bool big)
{
    const auto c = print::picture.spot (px, py);
    auto& k = knob (id, {}, c.x, c.y, big ? 89 : 58);
    k.setBody (OmegaLookAndFeel::Body::silver);
    k.setTravel (210.0f * degree, 510.0f * degree); // from the first printed mark to the last
    return k;
}

void Tb303Editor::addSelectors()
{
    turning ("tempo", print::tempoAt, print::bigRow, true);
    turning ("volume", print::volumeAt, print::bigRow, true);

    auto& group = turning ("group", print::groupAt, print::bigRow, true);
    group.setBody (OmegaLookAndFeel::Body::silverBar);
    group.setTravel (255.0f * degree, 435.0f * degree);
    for (int i = 0; i < 7; ++i)
    {
        const auto& p = print::groups[(size_t) i];
        word (p.x - 10, p.y - 10, p.x + 10, p.y + 10, [i] { return "TRACK " + juce::String (i + 1) + ", PATTERN GROUP " + juce::StringArray { "I", "II", "III", "IV" }[i / 2]; },
              [this, i] { setChoice ("group", i); });
    }

    auto& m = turning ("mode", print::modeAt, print::bigRow, true);
    m.setBody (OmegaLookAndFeel::Body::silverBar);
    m.setTravel (405.0f * degree, 495.0f * degree);
    static constexpr struct { float l, r, y; const char* hint; } modes[] = {
        { 796, 854, 246, "TRACK WRITE: choose a pattern, then WRITE / NEXT puts it in and goes on. With none chosen WRITE steps through the bars and changes nothing. CLEAR, then WRITE, makes this bar the last" },
        { 816, 862, 280, "TRACK PLAY: plays the track the selector is at. While it stands still, FUNCTION and a number choose the bar to start from" },
        { 818, 860, 319, "PATTERN PLAY: the white keys choose the pattern, A and B its half of the group" },
        { 799, 850, 351, "PATTERN WRITE: PITCH MODE writes the notes, then TIME MODE their timing" } };
    for (int i = 0; i < 4; ++i)
        word (modes[i].l, modes[i].y - 10, modes[i].r, modes[i].y + 10, [i] { return juce::String (modes[i].hint); }, [this, i] { setChoice ("mode", i); });
}

// The strip of its back: the sockets, and the switch the front's WAVEFORM arrow points at.
void Tb303Editor::addBack()
{
    static const PatchBay bay = BassLineEngine::makePatchBay (original);
    const auto across = [] (float px) { return (double) print::picture.x (px); };
    const double down = print::backRow;
    patchBay (bay, { { "mixIn", false, across (90), down, true }, { "sync", false, across (335), down, true }, { "cv", true, across (1203), down, true }, { "gate", true, across (1275), down, true },
                     { "phones", true, across (1358), down, true }, { "output", true, across (1452), down, true } }, false);
    setJacksInFace();
    slide ("waveform", { juce::roundToInt (print::picture.x (202)), print::backRow }, 2, true, 26.0f, "WAVEFORM: saw or square");
    word (292, 44, 378, 63, [this] { return "SYNC IN: a cable in it is the clock, 24 pulses to a beat. Without one it follows " + juce::String (choiceOf ("clockSource") == 1 ? "the song; click for the TEMPO knob" : "the TEMPO knob; click for the song"); },
          [this] { setChoice ("clockSource", choiceOf ("clockSource") == 1 ? 0 : 1); });
}

void Tb303Editor::addKeys()
{
    using Look = LedButton::Look;
    key (keyClear, print::runAt, print::broadRow, Look::keyBroad, 29, metal, "PATTERN CLEAR: in PATTERN WRITE empties the pattern, or while it plays starts the metronome for tapping a timing in. BAR RESET: in TRACK WRITE goes back to the first bar");
    const auto s = print::picture.spot (print::runAt, print::whiteRow);
    auto& start = press (ids::start, {}, s.x, s.y, Look::keyBroad, colour::accent, 48);
    start.setLook (Look::keyBroad, 48).setBare().setRestColour (metal);
    start.setHint ("RUN / STOP: in a DAW the pattern plays while the DAW does, and this stops it or brings it back in time", &status);
    light (lightStart, print::runAt, print::whiteLamp);

    key (keyPitch, 286, print::broadRow, Look::keyBroad, 29, metal, "PITCH MODE: in PATTERN WRITE, write the notes one after another. In PATTERN PLAY, press it and then a key to move the pattern to that key");
    light (lightPitch, 286, 467);
    key (keyFunction, 252, print::whiteRow, Look::keyTall, 50, metal, "FUNCTION: back to NORMAL MODE. From there it blinks: in PATTERN WRITE, STEP or the triplet key; with a track, the lamps show the bar's number and the keys choose one, then DEL or INS");
    light (lightNormal, 337, print::whiteLamp);

    static constexpr const char* edits[] = { "DEL: after FUNCTION, takes a bar out of a track, or empties the pattern", "INS: after FUNCTION in TRACK WRITE, puts a bar in", "",
                                             "After FUNCTION in PATTERN WRITE, copies the pattern (ours: the original cannot)", "After FUNCTION in PATTERN WRITE, pastes the copied pattern (ours: the original cannot)" };
    int white = 0, black = 0;
    for (int i = 0; i <= keyHighC; ++i)
    {
        const float px = print::keyboard[(size_t) i];
        if (print::isBlack (i))
        {
            const auto hint = juce::String (edits[black++]);
            key (i, px, print::blackRow, Look::keyTall, 46, metal, hint + (hint.isEmpty() ? "In" : ". In") + " PITCH MODE, this note");
            light (i, px, print::blackLamp);
            continue;
        }
        const int number = ++white;
        key (i, px, print::whiteRow, Look::keyTall, 50, metal, {}).setHint ([this, number] { return "PATTERN " + juce::String (number) + ": right-click for a chain from the chosen one to this. In PITCH MODE, this note. Now " + describePattern(); }, &status);
        light (i, px, print::whiteLamp);
    }

    key (keyTime, 1392, 491, Look::keyBroad, 29, metal, "TIME MODE: write the timing one step after another: a note, a longer note, or a rest");
    light (lightTime, 1265, print::blackLamp);
    static constexpr struct { int key; const char* hint; } four[] = {
        { keyDown, "In TIME MODE a new note. In PITCH MODE an octave down. After FUNCTION, STEP: press once for every step the pattern should have" },
        { keyUp, "In TIME MODE the last note goes on. In PITCH MODE an octave up. After FUNCTION, triplets" },
        { keyAccent, "In TIME MODE a rest. In PITCH MODE an accent on the note just written. Otherwise PATTERN SECTION A" },
        { keySlide, "In PITCH MODE a slide from the note just written into the next. Otherwise PATTERN SECTION B" } };
    for (int i = 0; i < 4; ++i)
    {
        key (four[i].key, print::timeKeys[(size_t) i], print::whiteRow, Look::keyTall, 50, metal, four[i].hint);
        light (lightDown + i, print::timeKeys[(size_t) i], print::whiteLamp);
    }

    key (keyBack, print::tapAt, print::broadRow, Look::keyBroad, 29, metal, "BACK: one step back, in PITCH MODE or TIME MODE. In TRACK WRITE puts the sign on this bar, or takes it off: D.S. goes back there");
    key (keyWrite, print::tapAt, print::whiteRow, Look::keyBroad, 48, metal, "WRITE / NEXT: the next step as it is, or in TRACK WRITE the pattern into the track. TAP: with the metronome going, plays the timing in. D.S.: while a track plays, back to the bar with the sign");
}
} // namespace omega::tb303
