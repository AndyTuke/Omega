#include "UI/DrumtraksEditor.h"
#include "UI/DrumtraksPrint.h"

#include <UI/DigitDisplay.h>
#include <UI/PrintedWord.h>

#include <omega_drumtraks_art.h>

namespace omega::drumtraks
{
using namespace omega::ui;
using print::picture;
namespace
{
const juce::Colour red { 0xffff2a34 }, blackPlastic { 0xff060607 }, greyPlastic { 0xff98947f };
constexpr int big = 54, small = 37, pad = 32;
constexpr float from = 210.0f * juce::MathConstants<float>::pi / 180.0f, to = 510.0f * juce::MathConstants<float>::pi / 180.0f; // a knob's travel
} // namespace

DrumtraksEditor::DrumtraksEditor (DrumtraksProcessor& p) : PanelEditor (p), processor (p)
{
    setInk (print::ink, juce::Colour (0xff151516), print::ink);
    setFace ({ omega_drumtraks_art::facedrumtraks_jpg, omega_drumtraks_art::facedrumtraks_jpgSize });
    hideTitle();
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { print::paint (g, title); });
    addKnobs();
    addDisplay();
    addKeys();
    onTimer = [this]
    {
        // A tempo key held down goes on by itself after a moment.
        if (tempoHeld != numKeys && ++heldFor > 8 && heldFor % 2 == 0)
            stepTempo (tempoHeld);
        refresh();
    };
    refresh();
    finish();
}

PanelKnob& DrumtraksEditor::instrumentKnob (float px, int firstParameter, const juce::String& what)
{
    const auto idOf = [this, firstParameter] { return juce::String (knobSpecs[firstParameter + processor.view().chosenDrum].id); };
    auto made = std::make_unique<PanelKnob> (status, PanelKnob::Kind::knob, [this, idOf] (double turnedTo)
    {
        if (auto* p = parameter (idOf()))
            p->setValueNotifyingHost ((float) std::lround (turnedTo * topSetting) / (float) topSetting);
    });
    auto& k = *made;
    k.setDescription ([this, idOf, what]
    {
        return juce::String (drumNames[processor.view().chosenDrum]) + " " + what + ": " + juce::String (choiceOf (idOf())) + " of 15. The knob is for the drum pressed last";
    });
    k.setBody (OmegaLookAndFeel::Body::ringed);
    k.setScale (OmegaLookAndFeel::Scale::none);
    k.setTravel (from, to);
    addCustom (std::move (made), PanelKnob::boundsFor (picture.spot (px, print::instrumentKnobs), 46));
    return k;
}

void DrumtraksEditor::addKnobs()
{
    for (const auto& [k, y] : { std::pair { metronome, print::metronomeY }, std::pair { volume, print::masterY } })
    {
        const auto at = picture.spot (print::masterX, y);
        auto& made = knob (knobSpecs[k].id, {}, at.x, at.y, 46);
        made.setBody (OmegaLookAndFeel::Body::ringed);
        made.setScale (OmegaLookAndFeel::Scale::none);
        made.setTravel (from, to);
    }
    ofChosen = { &instrumentKnob (print::volumeX, firstVolume, "volume"), &instrumentKnob (print::tuningX, firstTuning, "tuning") };

    // The word TEMPO chooses whose tempo it is.
    addCustom (std::make_unique<PrintedWord> (status,
                   [this] { return "TEMPO: it follows " + juce::String (choiceOf (hostSyncId) == 1 ? "the DAW's song" + (processor.followedTempo() > 0.0 ? ", " + juce::String (processor.followedTempo(), 1) + " BPM" : juce::String()) + "; click for its own, set with SLOWER and FASTER" : "its own, " + juce::String (choiceOf (knobSpecs[tempo].id)) + " BPM; click to follow the DAW's song"); },
                   [this] { setChoice (hostSyncId, 1 - choiceOf (hostSyncId)); }),
               picture.box (326, 481, 382, 500).toNearestInt());
}

void DrumtraksEditor::addDisplay()
{
    for (int side = 0; side < 2; ++side)
    {
        auto d = std::make_unique<DigitDisplay> (status, [side]
        {
            return juce::String (side == 0 ? "The number chosen; while building a song, the step" : "The setting chosen; while building a song, its pattern or its change");
        }, [this] (int way) { processor.keyMoved (way > 0 ? keyMore : keyLess, true, false); processor.keyMoved (way > 0 ? keyMore : keyLess, false, false); }, 2);
        d->setOnLeft();
        digits[(size_t) side] = d.get();
        const float middle = side == 0 ? 768.0f : 868.0f;
        addCustom (std::move (d), picture.box (middle - 30, 335, middle + 30, 375).toNearestInt());
    }

    for (int f = 0; f < numFunctions; ++f)
    {
        const bool further = isBuilding ((Function) f) || f == eraseInstrument || f == errorCorrect;
        const float x = f < patternNumber ? (further ? print::songSubLamps : print::songLamps) : further ? print::patternSubLamps : print::patternLamps;
        const auto at = picture.spot (x, print::lampRows[(size_t) f]);
        lamp (at.x, at.y, red, [this, f] { return (seen.lamps >> f & 1) != 0 && ! seen.blinks; }, 9);
    }
    const auto run = picture.spot (print::runX, 756);
    lamp (run.x, run.y, red, [this] { return seen.plays && ! seen.blinks; }, 9);
    for (const float x : { 322.0f, 388.0f })
    {
        const auto at = picture.spot (x, 374);
        lamp (at.x, at.y, red, [] { return false; }, 7); // the cassette's
    }
}

LedButton& DrumtraksEditor::button (float px, float py, int height, juce::Colour plastic, const juce::String& hint)
{
    const auto at = picture.spot (px, py);
    auto& b = led ({}, at.x, at.y, LedButton::Look::keyBlock, plastic.brighter (0.25f), height);
    b.setLook (LedButton::Look::keyBlock, height).setBare().setRestColour (plastic);
    b.setHint (hint, &status);
    if (height == big) // its edges slope, and the light comes from above
        b.drawSign = [] (juce::Graphics& g, juce::Point<float> c)
        {
            constexpr float out = 24.5f, in = 17.5f;
            static constexpr struct { float x0, y0, x1, y1, light; } slopes[] = { { -1, -1, 1, -1, 0.30f }, { -1, -1, -1, 1, 0.10f }, { 1, -1, 1, 1, -0.35f }, { -1, 1, 1, 1, -0.55f } };
            for (const auto& s : slopes)
            {
                juce::Path edge;
                edge.addQuadrilateral (c.x + s.x0 * out, c.y + s.y0 * out, c.x + s.x1 * out, c.y + s.y1 * out, c.x + s.x1 * in, c.y + s.y1 * in, c.x + s.x0 * in, c.y + s.y0 * in);
                g.setColour (s.light > 0.0f ? juce::Colours::white.withAlpha (s.light) : juce::Colours::black.withAlpha (-s.light));
                g.fillPath (edge);
            }
        };
    return b;
}

void DrumtraksEditor::key (Key k, float px, float py, int height, juce::Colour plastic, const juce::String& hint)
{
    auto& b = button (px, py, height, plastic, hint);
    b.onDown = [this, k] (bool secondary) { processor.keyMoved (k, true, secondary); };
    b.onUp = [this, k] { processor.keyMoved (k, false, false); };
    if (k > keyMore)
        return;
    // Printed on the key: a digit in its middle, an arrow low at its side.
    b.drawSign = [k] (juce::Graphics& g, juce::Point<float> c)
    {
        g.setColour (print::ink);
        if (k <= key9)
            return PanelPrinter::heavy (g, juce::String ((int) k), c, 9.0f);
        const float way = k == keyLess ? -1.0f : 1.0f;
        juce::Path arrow;
        arrow.addTriangle (c.x + way * 6.0f, c.y, c.x - way * 5.0f, c.y - 4.2f, c.x - way * 5.0f, c.y + 4.2f);
        g.fillPath (arrow);
    };
}

// A song's tempo change takes the key itself; otherwise it moves the tempo parameter to the next of the speeds there are.
void DrumtraksEditor::stepTempo (Key k)
{
    processor.keyMoved (k, true, false); // the display shows the tempo until the key is let go
    auto* p = parameter (knobSpecs[tempo].id);
    if (processor.view().setsSongTempo || p == nullptr)
        return;
    const int now = nearestTempo ((double) p->convertFrom0to1 (p->getValue()));
    const int next = juce::jlimit (0, numTempos - 1, now + (k == keyFaster ? 1 : -1));
    p->setValueNotifyingHost (p->convertTo0to1 ((float) tempos[next]));
}

void DrumtraksEditor::tempoKey (Key k, bool down)
{
    tempoHeld = down ? k : numKeys;
    heldFor = 0;
    if (down)
        stepTempo (k);
    else
        processor.keyMoved (k, false, false);
}

void DrumtraksEditor::addKeys()
{
    button (322, 405, small, blackPlastic, "SAVE: the original saved its memory on a cassette. Here it is in the project; this saves it all as a preset, patterns and songs too").onDown = [this] (bool) { savePreset(); };
    button (388, 405, small, blackPlastic, "LOAD: presets are at the top of the window; patterns and songs come with the project").onDown = [] (bool) {};
    for (const auto& [k, x] : { std::pair { keySlower, 320.0f }, std::pair { keyFaster, 386.0f } })
    {
        auto& b = button (x, 537, small, blackPlastic, k == keySlower ? "SLOWER: its own tempo; hold it to go on. In TEMPO CHANGE, the song gets slower at this step" : "FASTER: its own tempo; hold it to go on. In TEMPO CHANGE, the song gets faster at this step");
        b.onDown = [this, k = k] (bool) { tempoKey (k, true); };
        b.onUp = [this, k = k] { tempoKey (k, false); };
    }
    key (keySongs, 496, 380, small, blackPlastic, "SELECT SONG FUNCTIONS: each press goes to the next of the first four. From patterns, it goes to songs. Once ENTER has begun BUILD MODE, it goes round the five under it");
    key (keyEnter, 568, 537, small, blackPlastic, "ENTER: with BUILD MODE chosen, begins building the song. Then it puts the pattern or the change into the song and goes to the next step; at the end, it is done");
    key (keyPatterns, 974, 380, small, blackPlastic, "SELECT PATTERN FUNCTIONS: each press goes to the next. To record: choose a pattern, RECORD MODE, RUN/STOP, and play the drums");

    for (int i = 0; i < 9; ++i)
        key ((Key) (key0 + 1 + i), print::padColumns[(size_t) (i % 3)], print::padRows[(size_t) (i / 3)], pad, greyPlastic, "A number: two digits for a pattern or a song, 00 to 98");
    key (key0, print::padColumns[1], print::padRows[3], pad, greyPlastic, "A number: two digits for a pattern or a song, 00 to 98");
    key (keyLess, print::padColumns[0], print::padRows[3], pad, greyPlastic, "Less, or the one before. Right-click, both arrows: how much memory is left, in hundredths");
    key (keyMore, print::padColumns[2], print::padRows[3], pad, greyPlastic, "More, or the next one. Right-click, both arrows: how much memory is left, in hundredths");

    key (keyRun, print::runX, print::keyRow, big, blackPlastic, "RUN/STOP: plays the pattern or the song. In a DAW it plays while the DAW does, at the song's place");
    key (keyAccent, print::accentX, print::keyRow, big, blackPlastic, "ACCENT: held while a drum is played, makes it louder. With the mouse, right-click the drum instead");
    for (int d = 0; d < numDrums; ++d)
        key (keyOf (d), print::drumKeys[(size_t) d], print::keyRow, big, blackPlastic,
             juce::String (drumNames[d]) + ": plays it, and gives it the VOLUME and TUNING knobs. Right-click for an accent. In ERASE INSTRUMENT, hold it while the pattern plays");
}

void DrumtraksEditor::refresh()
{
    seen = processor.view();
    for (size_t side = 0; side < digits.size(); ++side)
    {
        juce::String text;
        for (size_t i = 0; i < 2; ++i)
        {
            const char c = seen.blinks ? ' ' : seen.display[2 * side + i];
            text += juce::String::charToString ((juce::juce_wchar) (c == 0 ? ' ' : c));
        }
        digits[side]->show (text);
    }
    for (size_t i = 0; i < ofChosen.size(); ++i)
        if (! ofChosen[i]->isBeingTurned())
            ofChosen[i]->showValue ((double) choiceOf (knobSpecs[(i == 0 ? firstVolume : firstTuning) + seen.chosenDrum].id) / topSetting);
}
} // namespace omega::drumtraks
