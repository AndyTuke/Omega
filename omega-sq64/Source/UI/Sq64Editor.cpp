#include "UI/Sq64Editor.h"
#include "Plugin/Sq64Processor.h"
#include "UI/Sq64Print.h"

#include <omega_sq64_art.h>

#include <utility>

namespace omega::sq64
{
using namespace omega::ui;

namespace
{
juce::Colour colourOf (Sq64Surface::Colour c) { return juce::Colour (0xff000000 | c); }
const juce::Colour lit (0xffff5a68), resting (0xff9c4a50), dark (0xff5a4446), white (0xffffeef0);
} // namespace

// The clear bars at the front's top edge, one for each socket: as bright as what the socket carries.
class Sq64Editor::SocketLights : public juce::Component
{
public:
    explicit SocketLights (Sq64Processor& p) : sequencer (p) { setInterceptsMouseClicks (false, false); }

    void refresh()
    {
        for (size_t i = 0; i < bars.size(); ++i)
        {
            const float now = std::max (sequencer.takeLight ((int) i), bars[i] * 0.55f); // it dies away rather than going out
            const float next = now < 0.02f ? 0.0f : now;
            if (std::fabs (next - bars[i]) < 0.004f)
                continue;
            bars[i] = next;
            repaint (bar ((int) i).expanded (7.0f).getSmallestIntegerContainer());
        }
    }
    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < Sq64Processor::numLights; ++i)
        {
            const float strength = bars[(size_t) i];
            if (strength <= 0.0f)
                continue;
            const auto r = bar (i);
            for (int n = 3; n > 0; --n)
            {
                g.setColour (white.withAlpha (0.08f * strength));
                g.fillRoundedRectangle (r.expanded ((float) n * 1.8f), 2.0f + (float) n);
            }
            g.setColour (white.withAlpha (strength));
            g.fillRoundedRectangle (r, 1.0f);
        }
    }

private:
    juce::Rectangle<float> bar (int i) const
    {
        const float x = place::socket (i);
        return picture.box (x - 3.2f, place::barTop + 0.5f, x + 3.2f, place::barBottom).translated (-(float) getX(), -(float) getY());
    }
    Sq64Processor& sequencer;
    std::array<float, Sq64Processor::numLights> bars {};
};

Sq64Editor::Sq64Editor (Sq64Processor& p) : PanelEditor (p), sequencer (p), surface (p.project(), *this), loadsSeen (p.projectsLoaded())
{
    hideTitle();
    setFace ({ omega_sq64_art::facesq64_jpg, omega_sq64_art::facesq64_jpgSize }, true);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle), line = juce::String (p.getProductInfo().panelLine1)] (juce::Graphics& g) { printPanel (g, title, line); });

    auto bars = std::make_unique<SocketLights> (sequencer);
    lights = bars.get();
    addCustom (std::move (bars), picture.box (place::socket (0) - 10, place::barTop - 5, place::socket (Sq64Processor::numLights - 1) + 10, place::barBottom + 6).toNearestInt());
    auto small = std::make_unique<PixelScreen> (128, 32, juce::Colour (0xfff0f6fa));
    dots = small.get();
    addCustom (std::move (small), picture.box (548, 281, 718, 325).withSizeKeepingCentre (208, 52).toNearestInt());

    addKnobs();
    addKeys();
    addPads();
    addSockets();
    onTimer = [this]
    {
        surface.holdShift (juce::ModifierKeys::currentModifiers.isShiftDown() && isMouseOver (true));
        surface.second();
        lights->refresh();
        refresh();
    };
    refresh();
    finish();
}

void Sq64Editor::addPads()
{
    for (int row = 0; row < Sq64Surface::rows; ++row)
        for (int column = 0; column < Sq64Surface::columns; ++column)
        {
            const int index = row * Sq64Surface::columns + column;
            auto k = std::make_unique<LitKey> (status);
            auto* pad = pads[(size_t) index] = k.get();
            k->drawSigns = [] (juce::Graphics& g, juce::Rectangle<float> face, juce::Colour light, juce::Colour) { drawPad (g, face, light); };
            k->onDown = [this, index, column, row] (bool secondary) { padUnder = index; surface.padDown (column, row, secondary); refresh(); };
            k->onUp = [this] { surface.padUp(); refresh(); };
            k->onDrag = [this, pad] (juce::Point<int> at) // on to another with the button down
            {
                const auto p = pad->getPosition() + at;
                for (int i = 0; i < (int) pads.size(); ++i)
                    if (i != padUnder && pads[(size_t) i]->getBounds().contains (p))
                    {
                        padUnder = i;
                        surface.padDrag (i % Sq64Surface::columns, i / Sq64Surface::columns);
                        refresh();
                        return;
                    }
            };
            k->hint = [this, column, row] { return juce::String (surface.padHint (column, row)); };
            addCustom (std::move (k), juce::Rectangle<float> (place::padWidth, place::padHeight).withCentre (picture.at (place::column (column), place::row (row))).toNearestInt());
        }
}

void Sq64Editor::addKeys()
{
    for (int i = 0; i < numKeys; ++i)
    {
        const auto which = (Key) i;
        const auto spot = place::of (which);
        auto k = std::make_unique<LitKey> (status);
        keys[(size_t) i] = k.get();
        k->drawSigns = [which] (juce::Graphics& g, juce::Rectangle<float> face, juce::Colour light, juce::Colour) { drawKey (g, face, which, light); };
        k->onDown = [this, which] (bool secondary) { surface.keyDown (which, secondary, juce::Time::getMillisecondCounterHiRes() * 0.001); refresh(); };
        k->onUp = [this, which] { surface.keyUp (which); refresh(); };
        k->hint = [this, which] { return juce::String (surface.keyHint (which)); };
        addCustom (std::move (k), juce::Rectangle<float> (spot.width, spot.height).withCentre (picture.at (spot.x, spot.y)).toNearestInt());
    }
}

void Sq64Editor::addKnobs()
{
    for (int i = 0; i < numKnobs; ++i)
    {
        auto k = std::make_unique<TurningKnob> (status);
        k->onTurn = [this, i] (int by) { surface.turn (i, by); refresh(); };
        k->hint = [this, i] { return juce::String (surface.knobHint (i)); };
        addCustom (std::move (k), juce::Rectangle<int> (place::knobSize, place::knobSize).withCentre (picture.spot (place::knobs[i], place::glassRow)));
    }
}

void Sq64Editor::addSockets()
{
    static const PatchBay sockets = Sq64Engine::makePatchBay();
    const auto at = [] (const char* id, bool output, float x) { const auto p = picture.at (x, place::jackRow); return JackPlace { id, output, (double) p.x, (double) p.y, true }; };
    std::vector<JackPlace> jacks { at ("syncIn", false, place::syncJacks[0]), at ("syncOut", true, place::syncJacks[1]) };
    for (int o = 0; o < outSync; ++o)
        jacks.push_back (at (sockets.output (o).id.c_str(), true, place::socket (o)));
    patchBay (sockets, jacks, false);
    setRoundJacks();
}

// ---- What is seen

void Sq64Editor::refresh()
{
    for (const auto& ask : std::exchange (toDo, {}))
        ask();
    newTempo.reset();
    newSwing.reset();
    if (const int loads = sequencer.projectsLoaded(); loads != loadsSeen)
    {
        loadsSeen = loads;
        surface.projectWasLoaded();
    }
    for (int i = 0; i < (int) pads.size(); ++i)
        pads[(size_t) i]->setLight (juce::Colours::transparentBlack, colourOf (surface.padColour (i % Sq64Surface::columns, i / Sq64Surface::columns)), {});
    for (int i = 0; i < numKeys; ++i)
    {
        using Light = Sq64Surface::Light;
        const auto light = surface.keyLight ((Key) i);
        keys[(size_t) i]->setLight (juce::Colours::transparentBlack, light == Light::on ? lit : light == Light::white ? white : light == Light::dim ? resting : dark, {});
    }
    if (const auto now = surface.screen(); ! hasShown || ! (now == shown))
    {
        hasShown = true;
        shown = now;
        showScreen (now);
    }
}

void Sq64Editor::showScreen (const Sq64Surface::Screen& s)
{
    auto& d = *dots;
    d.clear();
    for (int i = 0; i < 4; ++i)
    {
        const auto& f = s.fields[(size_t) i];
        d.writeCentre (f.name, 16 + i * 32, 0);
        d.writeCentre (f.value, 16 + i * 32, 10);
    }
    d.box (0, 21, 128, 11);
    d.writeCentre (s.line, 64, 23, false);
    d.show();
}

// ---- What the panel asks of the processor

float Sq64Editor::valueOf (const char* id) const { return parameter (id)->convertFrom0to1 (parameter (id)->getValue()); }
void Sq64Editor::setValue (const char* id, float value)
{
    auto* p = parameter (id);
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 (value));
    p->endChangeGesture();
}

double Sq64Editor::tempo() const { return newTempo ? *newTempo : followsSong() ? sequencer.shownTempo() : (double) valueOf (knobSpecs[Param::tempo].id); }
void Sq64Editor::setTempo (double bpm)
{
    newTempo = bpm;
    toDo.push_back ([this, bpm] { setValue (knobSpecs[Param::tempo].id, (float) bpm); });
}
double Sq64Editor::swing() const { return newSwing ? *newSwing : (double) valueOf (knobSpecs[Param::swing].id) * 100.0; }
void Sq64Editor::setSwing (double percent)
{
    newSwing = percent;
    toDo.push_back ([this, percent] { setValue (knobSpecs[Param::swing].id, (float) (percent * 0.01)); });
}
bool Sq64Editor::followsSong() const { return syncSource() == StepClock::fromSong && sequencer.canSyncToHost(); }
int Sq64Editor::syncSource() const { return juce::roundToInt (valueOf (ids::syncSource)); }
void Sq64Editor::setSyncSource (int source) { toDo.push_back ([this, source] { setValue (ids::syncSource, (float) source); }); }
bool Sq64Editor::isMuted (int line) const { return valueOf (ids::mutes[line]) > 0.5f; }
void Sq64Editor::setMuted (int line, bool on) { toDo.push_back ([this, line, on] { setValue (ids::mutes[line], on ? 1.0f : 0.0f); }); }
void Sq64Editor::pressPlay() { toDo.push_back ([this] { sequencer.toggleRun(); }); }
void Sq64Editor::stop() { toDo.push_back ([this] { sequencer.stopSequencer(); }); }
bool Sq64Editor::isRunning() const { return sequencer.isRunning(); }
bool Sq64Editor::hasProject (int slot) const { return sequencer.hasProject (slot); }
int Sq64Editor::currentProject() const { return sequencer.currentProject(); }
std::string Sq64Editor::projectName (int slot) const { return sequencer.projectName (slot).toStdString(); }
void Sq64Editor::loadProject (int slot) { toDo.push_back ([this, slot] { sequencer.loadProject (slot); }); }
void Sq64Editor::saveProject (int slot) { toDo.push_back ([this, slot] { sequencer.saveProject (slot); }); }
void Sq64Editor::clearProject (int slot) { toDo.push_back ([this, slot] { sequencer.clearProject (slot); }); }
void Sq64Editor::changed() { toDo.push_back ([this] { sequencer.projectEdited(); }); }
} // namespace omega::sq64
