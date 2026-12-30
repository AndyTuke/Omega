#include "UI/OxiOneEditor.h"
#include "Persistence/OxiOneMidiFile.h"
#include "Plugin/OxiOneProcessor.h"
#include "UI/OxiOnePrint.h"

#include <omega_oxione_art.h>

namespace omega::oxione
{
using namespace omega::ui;

namespace
{
juce::Colour colourOf (OxiOneSurface::Colour c) { return juce::Colour (0xff000000 | c); }
const juce::Colour lit (0xfff2f6ff), resting (0xffaebcd8), gone (0xff39424f), blue (0xff38c4e0), blueResting (0xff2f9db6), playGreen (0xff58f0a0), recordRed (0xffff4458);
} // namespace

OxiOneEditor::OxiOneEditor (OxiOneProcessor& p) : PanelEditor (p), sequencer (p), surface (p.project(), *this), loadsSeen (p.projectsLoaded())
{
    hideTitle();
    setFace ({ omega_oxione_art::faceoxione_jpg, omega_oxione_art::faceoxione_jpgSize }, true);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });

    auto pads = std::make_unique<PadGrid> (status, OxiOneSurface::columns, OxiOneSurface::rows, place::padSize);
    grid = pads.get();
    grid->onDown = [this] (int column, int row, bool secondary) { surface.padDown (column, row, secondary); refresh(); };
    grid->onDrag = [this] (int column, int row) { surface.padDrag (column, row); refresh(); };
    grid->onUp = [this] { surface.padUp(); refresh(); };
    grid->hint = [this] (int column, int row) { return juce::String (surface.padHint (column, row)); };
    addCustom (std::move (pads), { place::gridLeft, place::gridTop, place::gridWidth, place::gridHeight });

    auto small = std::make_unique<PixelScreen> (128, 64, juce::Colour (0xffeaf4ff));
    dots = small.get();
    addCustom (std::move (small), picture.box (385, 507, 633, 624).withSizeKeepingCentre (176, 88).toNearestInt());

    addKnobs();
    addKeys();
    addSockets();
    onTimer = [this]
    {
        surface.holdShift (juce::ModifierKeys::currentModifiers.isShiftDown() && isMouseOver (true));
        surface.second();
        refresh();
    };
    refresh();
    finish();
}

void OxiOneEditor::addKnobs()
{
    for (int i = 0; i < OxiOneSurface::numKnobs; ++i)
    {
        auto k = std::make_unique<TurningKnob> (status);
        k->onTurn = [this, i] (int by) { surface.turn (i, by); refresh(); };
        k->onPush = [this, i] { surface.tap (i); refresh(); };
        k->hint = [this, i]
        {
            const auto s = surface.screen();
            juce::String now = s.isHome ? juce::String (s.bar[(size_t) i]) : juce::String();
            for (size_t f = (size_t) i; f < s.fields.size(); f += 4)
                if (s.fields[f].focused)
                    now = s.fields[f].name + ": " + s.fields[f].value;
            return (now.isEmpty() ? "KNOB " + juce::String (i + 1) : now) + ".  Drag or use the wheel; click to push it"
                 + (s.isHome ? ".  Turns every step at once; with a pad held by a right-click, that step's" : s.fields.size() > 4 ? ", for the other of its two settings" : "");
        };
        addCustom (std::move (k), juce::Rectangle<int> (place::knobSize, place::knobSize).withCentre (picture.spot (place::knobs[i], place::knobRow)));
    }
}

void OxiOneEditor::addKeys()
{
    for (int i = 0; i < numKeys; ++i)
    {
        const auto which = (Key) i;
        const auto spot = place::of (which);
        auto k = std::make_unique<LitKey> (status);
        keys[(size_t) i] = k.get();
        k->drawSigns = [which] (juce::Graphics& g, juce::Rectangle<float> face, juce::Colour sign, juce::Colour second) { drawSigns (g, face, which, sign, second); };
        k->onDown = [this, which] (bool secondary) { surface.keyDown (which, secondary, juce::Time::getMillisecondCounterHiRes() * 0.001); refresh(); };
        k->onUp = [this, which] { surface.keyUp (which); refresh(); };
        k->hint = [this, which] { return juce::String (surface.keyHint (which)); };
        addCustom (std::move (k), juce::Rectangle<float> (spot.width, spot.height).withCentre (picture.at (spot.x, spot.y)).toNearestInt());
    }
}

void OxiOneEditor::addSockets()
{
    using namespace place;
    static const PatchBay sockets = OxiOneEngine::makePatchBay();
    static const auto names = []
    {
        std::array<juce::String, 16> all;
        for (int i = 0; i < 8; ++i)
        {
            all[(size_t) i] = "cv" + juce::String (i + 1);
            all[(size_t) i + 8] = "gate" + juce::String (i + 1);
        }
        return all;
    }();
    const auto at = [] (const char* id, bool output, float x) { return JackPlace { id, output, (double) x, (double) jackRow, true }; };
    std::vector<JackPlace> jacks { at ("clockIn", false, clockJacks[0]), at ("clockOut", true, clockJacks[1]), at ("cvIn1", false, cvInJacks[0]), at ("cvIn2", false, cvInJacks[1]) };
    for (int i = 0; i < 8; ++i)
    {
        jacks.push_back (at (names[(size_t) i].toRawUTF8(), true, cvJack + (float) i * jackStep));
        jacks.push_back (at (names[(size_t) i + 8].toRawUTF8(), true, gateJack + (float) i * jackStep));
    }
    patchBay (sockets, jacks, false);
    setRoundJacks();
}

// ---- What is seen

void OxiOneEditor::refresh()
{
    for (const auto& ask : std::exchange (toDo, {}))
        ask();
    newTempo.reset();
    if (const int loads = sequencer.projectsLoaded(); loads != loadsSeen)
    {
        loadsSeen = loads;
        surface.projectWasLoaded();
    }
    for (int row = 0; row < OxiOneSurface::rows; ++row)
        for (int column = 0; column < OxiOneSurface::columns; ++column)
            grid->setColour (column, row, colourOf (surface.padColour (column, row)));

    for (int i = 0; i < numKeys; ++i)
    {
        const auto k = (Key) i;
        const auto light = surface.keyLight (k);
        const bool isOn = light == OxiOneSurface::Light::on;
        auto sign = isOn ? lit : light == OxiOneSurface::Light::dim ? resting : gone;
        const auto second = light == OxiOneSurface::Light::shifted ? blue.brighter (0.4f) : isOn || light == OxiOneSurface::Light::dim ? blueResting : gone;
        auto frame = place::of (k).hasFrame ? sign.withMultipliedBrightness (isOn ? 1.0f : 0.6f) : juce::Colours::transparentBlack;
        if (k >= keySeq1 && isOn)
            sign = frame = colourOf (OxiOneSurface::sequencerColour (k - keySeq1));
        else if (isOn)
        {
            sign = k == keyRec ? recordRed : k == keyPlay ? playGreen : k == keyShift ? blue : lit;
            if (k == keyShift)
                frame = blue;
        }
        keys[(size_t) i]->setLight (frame, sign, second);
    }

    if (const auto now = surface.screen(); ! hasShown || ! (now == shown))
    {
        hasShown = true;
        shown = now;
        showScreen (now);
    }
}

void OxiOneEditor::showScreen (const OxiOneSurface::Screen& s)
{
    auto& d = *dots;
    d.clear();
    if (s.isHome)
    {
        d.write (s.mode, 1, 3);
        d.writeRight (s.source, 127, 3);
        d.write (s.tempo, 1, 15, true, 2);
        d.writeRight (s.pattern, 127, 19);
        d.write (s.division, 1, 36);
        d.writeRight (s.scale, 127, 36);
        d.box (0, 50, 128, 12);
        for (int i = 0; i < 4; ++i)
            d.writeCentre (s.bar[(size_t) i], 16 + i * 32, 53, false);
    }
    else
    {
        d.box (0, 0, 128, 11);
        d.write (s.title, 3, 2, false);
        const int across = s.fields.size() <= 3 ? 42 : 32;
        for (size_t i = 0; i < s.fields.size(); ++i)
        {
            const auto& f = s.fields[i];
            const int middle = (int) (i % 4) * across + across / 2, top = f.lower ? 40 : 14;
            if (f.focused)
                d.box (middle - across / 2 + 1, top + 10, across - 2, 11);
            d.writeCentre (f.name, middle, top + 1);
            d.writeCentre (f.value, middle, top + 12, ! f.focused);
        }
    }
    if (! s.message.empty())
    {
        const int wide = std::min (128, PixelScreen::widthOf (s.message) + 12);
        d.box (64 - wide / 2, 22, wide, 19);
        d.box (65 - wide / 2, 23, wide - 2, 17, false);
        d.writeCentre (s.message, 64, 28);
    }
    d.show();
}

// ---- What the panel asks of the processor

int OxiOneEditor::whole (const char* id) const { return juce::roundToInt (parameter (id)->convertFrom0to1 (parameter (id)->getValue())); }
void OxiOneEditor::setWhole (const char* id, int value)
{
    auto* p = parameter (id);
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 ((float) value));
    p->endChangeGesture();
}

double OxiOneEditor::tempo() const
{
    if (newTempo)
        return *newTempo;
    const auto* p = parameter (knobSpecs[Knob::tempo].id);
    return followsSong() ? sequencer.shownTempo() : (double) p->convertFrom0to1 (p->getValue());
}
void OxiOneEditor::setTempo (double bpm)
{
    newTempo = bpm;
    toDo.push_back ([this, bpm]
    {
        auto* p = parameter (knobSpecs[Knob::tempo].id);
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) bpm));
        p->endChangeGesture();
    });
}
bool OxiOneEditor::followsSong() const { return syncSource() == StepClock::fromSong && sequencer.canSyncToHost(); }
int OxiOneEditor::syncSource() const { return whole (ids::syncSource); }
void OxiOneEditor::setSyncSource (int source) { toDo.push_back ([this, source] { setWhole (ids::syncSource, source); }); }
bool OxiOneEditor::isMuted (int s) const { return whole (ids::mutes[s]) != 0; }
void OxiOneEditor::setMuted (int s, bool on) { toDo.push_back ([this, s, on] { setWhole (ids::mutes[s], on ? 1 : 0); }); }
int OxiOneEditor::transposeOf (int s) const { return whole (ids::transposes[s]); }
void OxiOneEditor::setTranspose (int s, int by) { toDo.push_back ([this, s, by] { setWhole (ids::transposes[s], by); }); }
void OxiOneEditor::pressPlay() { toDo.push_back ([this] { sequencer.toggleRun(); }); }
void OxiOneEditor::stop() { toDo.push_back ([this] { sequencer.stopSequencer(); }); }
bool OxiOneEditor::isRunning() const { return sequencer.isRunning(); }
int OxiOneEditor::playingStep (int s, int row) const { return sequencer.playingStep (s, row); }
void OxiOneEditor::chooseMidiFile (int s)
{
    toDo.push_back ([this, s]
    {
        chooser = std::make_unique<juce::FileChooser> ("Load a MIDI file into sequencer " + juce::String (s + 1), juce::File(), "*.mid;*.midi");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe = juce::Component::SafePointer<OxiOneEditor> (this), s] (const juce::FileChooser& c)
        {
            if (safe != nullptr && c.getResult() != juce::File())
                safe->loadFile (s, c.getResult());
        });
    });
}
void OxiOneEditor::loadFile (int s, const juce::File& file)
{
    surface.takeClip (s, readMidiFile (file));
    refresh();
}
bool OxiOneEditor::isInterestedInFileDrag (const juce::StringArray& files) { return files.size() == 1 && juce::File (files[0]).hasFileExtension ("mid;midi"); }
void OxiOneEditor::filesDropped (const juce::StringArray& files, int, int)
{
    if (isInterestedInFileDrag (files))
        loadFile (surface.selected(), juce::File (files[0]));
}
void OxiOneEditor::changed() { toDo.push_back ([this] { sequencer.projectEdited(); }); }
} // namespace omega::oxione
