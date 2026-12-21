#include "UI/PatchPanel.h"
#include "UI/Theme.h"

#include <cmath>

namespace omega::ui
{
namespace
{
constexpr int jackWidth = 58, jackHeight = 50, jackCentreY = 31, labelTop = 1, labelHeight = 14;
constexpr float jackRadius = 15.0f;
constexpr int firstOutputChoice = 3;   // 0 normalled, 1 the 0 V rail, 2 the +5 V rail, then the outputs
constexpr float gravity = 0.55f;
constexpr float damping = 0.985f;
constexpr int relaxPasses = 12;

juce::Point<float> toFloat (juce::Point<int> p) { return { (float) p.x, (float) p.y }; }
} // namespace

// ---------------------------------------------------------------- Rope

void Rope::start (juce::Point<float> from, juce::Point<float> to)
{
    for (int i = 0; i < numPoints; ++i)
    {
        const float t = (float) i / (float) (numPoints - 1);
        pos[(size_t) i] = from + (to - from) * t;
    }
    previous = pos;
    movement = 1.0f;
}

void Rope::step (juce::Point<float> from, juce::Point<float> to)
{
    // The rope is longer than the gap between the plugs, so it hangs in a curve.
    const float gap = from.getDistanceFrom (to);
    const float length = gap * 1.12f + 46.0f;
    const float segment = length / (float) (numPoints - 1);

    float moved = 0.0f;
    for (int i = 1; i < numPoints - 1; ++i)
    {
        auto& p = pos[(size_t) i];
        const auto velocity = (p - previous[(size_t) i]) * damping;
        previous[(size_t) i] = p;
        p += velocity + juce::Point<float> (0.0f, gravity);
    }

    pos.front() = from;
    pos.back() = to;
    previous.front() = from;
    previous.back() = to;

    for (int pass = 0; pass < relaxPasses; ++pass)
    {
        for (int i = 0; i < numPoints - 1; ++i)
        {
            auto& a = pos[(size_t) i];
            auto& b = pos[(size_t) i + 1];
            const auto delta = b - a;
            const float distance = std::max (0.0001f, delta.getDistanceFromOrigin());
            if (distance <= segment)
                continue; // a slack rope is free to bend, only a stretched one is pulled in
            const auto correction = delta * ((distance - segment) / distance);
            const bool pinA = i == 0, pinB = i + 1 == numPoints - 1;
            if (pinA)
                b -= correction;
            else if (pinB)
                a += correction;
            else
            {
                a += correction * 0.5f;
                b -= correction * 0.5f;
            }
        }
        pos.front() = from;
        pos.back() = to;
    }

    for (int i = 1; i < numPoints - 1; ++i)
        moved = std::max (moved, pos[(size_t) i].getDistanceFrom (previous[(size_t) i]));
    movement = moved;
}

// ---------------------------------------------------------------- JackView

class PatchPanel::JackView : public juce::Component
{
public:
    JackView (PatchPanel& owner, bool output, int jackIndex, const JackDef& definition)
        : panel (owner), isOutput (output), index (jackIndex), def (definition)
    {
        setSize (jackWidth, jackHeight);
    }

    PatchPanel& panel;
    const bool isOutput;
    const int index;
    const JackDef def;
    juce::String railTag; // "0 V" or "+5 V" while the input is tied to a rail

    juce::Point<int> centreInPanel() const { return getPosition() + juce::Point<int> (jackWidth / 2, jackCentreY); }

    void paint (juce::Graphics& g) override
    {
        const juce::Point<float> c ((float) jackWidth * 0.5f, (float) jackCentreY);

        // The label sits above the jack; outputs are printed inverted, white box and dark text.
        const auto textArea = juce::Rectangle<int> (0, labelTop, jackWidth, labelHeight);
        if (isOutput)
        {
            g.setColour (colour::text);
            g.fillRect (textArea.toFloat().reduced (1.0f, 1.0f));
        }
        g.setColour (isOutput ? juce::Colours::black : colour::text);
        g.setFont (panelFont (10.0f));
        g.drawFittedText (def.label, textArea, juce::Justification::centred, 1, 0.65f);

        // A chrome hex nut round a black socket.
        juce::Path hex;
        hex.addPolygon (c, 6, jackRadius, juce::MathConstants<float>::pi / 6.0f);
        g.setGradientFill (juce::ColourGradient (colour::jackNut, c.x - jackRadius, c.y - jackRadius,
                                                 colour::jackNutDark, c.x + jackRadius, c.y + jackRadius, false));
        g.fillPath (hex);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.strokePath (hex, juce::PathStrokeType (1.2f));
        g.setColour (colour::jackNut);
        g.drawEllipse (c.x - 9.5f, c.y - 9.5f, 19.0f, 19.0f, 2.0f);
        g.setColour (colour::jackHole);
        g.fillEllipse (c.x - 7.5f, c.y - 7.5f, 15.0f, 15.0f);

        if (railTag.isNotEmpty())
        {
            g.setColour (colour::accent);
            g.setFont (panelFont (9.0f));
            g.drawText (railTag, juce::Rectangle<int> (0, (int) c.y - 6, jackWidth, 12), juce::Justification::centred, false);
        }
    }

    bool hitTest (int x, int y) override
    {
        return juce::Point<float> ((float) x, (float) y).getDistanceFrom ({ (float) jackWidth * 0.5f, (float) jackCentreY }) < jackRadius + 6.0f;
    }

    void mouseDown (const juce::MouseEvent& e) override { panel.jackPressed (*this, e); }
    void mouseDrag (const juce::MouseEvent& e) override { panel.jackDragged (*this, e); }
    void mouseUp (const juce::MouseEvent& e) override { panel.jackReleased (*this, e); }

    void mouseEnter (const juce::MouseEvent&) override
    {
        panel.status.show (isOutput ? def.label + " (output): drag to an input to patch"
                                    : panel.describeInput (index));
    }
    void mouseExit (const juce::MouseEvent&) override { panel.status.show ({}); }
};

// ---------------------------------------------------------------- PatchPanel

PatchPanel::PatchPanel (juce::AudioProcessorValueTreeState& s, const PatchBay& jackLayout, const juce::String& prefix,
                        StatusBar& bar)
    : state (s), layout (jackLayout), status (bar)
{
    for (int o = 0; o < layout.numOutputs(); ++o)
    {
        if (layout.output (o).hidden)
        {
            outputViews.push_back (nullptr);
            continue;
        }
        outputViews.push_back (std::make_unique<JackView> (*this, true, o, layout.output (o)));
        addAndMakeVisible (*outputViews.back());
    }

    for (int i = 0; i < layout.numInputs(); ++i)
    {
        inputViews.push_back (std::make_unique<JackView> (*this, false, i, layout.input (i)));
        addAndMakeVisible (*inputViews.back());

        auto* parameter = state.getParameter (prefix + juce::String (layout.input (i).id));
        jassert (parameter != nullptr);
        cableParameters.push_back (parameter);
        choices.push_back (0);
        ropes.push_back (std::make_unique<Rope>());
    }

    state.state.addListener (this);

    // Attach after every vector is sized: the first update arrives straight away.
    for (int i = 0; i < layout.numInputs(); ++i)
    {
        attachments.push_back (std::make_unique<juce::ParameterAttachment> (
            *cableParameters[(size_t) i], [this, i] (float value) { choices[(size_t) i] = (int) std::lround (value); cableChanged (i); }));
        attachments.back()->sendInitialUpdate();
    }
}

PatchPanel::~PatchPanel()
{
    state.state.removeListener (this);
    stopTimer();
}

void PatchPanel::placeOutput (int output, juce::Point<int> centre)
{
    if (auto* view = outputViews[(size_t) output].get())
        view->setTopLeftPosition (centre.x - jackWidth / 2, centre.y - jackCentreY);
}

void PatchPanel::placeInput (int input, juce::Point<int> centre)
{
    inputViews[(size_t) input]->setTopLeftPosition (centre.x - jackWidth / 2, centre.y - jackCentreY);
}

bool PatchPanel::hitTest (int x, int y)
{
    // Only the jacks take the mouse; the panel around them belongs to whatever is underneath.
    for (auto* views : { &outputViews, &inputViews })
        for (auto& view : *views)
            if (view != nullptr && view->getBounds().contains (x, y))
                return true;
    return false;
}

juce::Point<float> PatchPanel::centreOfOutput (int output) const { return toFloat (outputViews[(size_t) output]->centreInPanel()); }
juce::Point<float> PatchPanel::centreOfInput (int input) const { return toFloat (inputViews[(size_t) input]->centreInPanel()); }

int PatchPanel::cableChoice (int input) const { return choices[(size_t) input]; }

void PatchPanel::setCableChoice (int input, int choice)
{
    auto& p = *cableParameters[(size_t) input];
    p.beginChangeGesture();
    p.setValueNotifyingHost (p.convertTo0to1 ((float) choice));
    p.endChangeGesture();
}

void PatchPanel::cableChanged (int input)
{
    const int choice = choices[(size_t) input];
    auto& view = *inputViews[(size_t) input];
    view.railTag = choice == 1 ? "0 V" : choice == 2 ? "+5 V" : "";
    view.repaint();

    if (choice >= firstOutputChoice && inputViews[(size_t) input]->getWidth() > 0)
    {
        const int output = choice - firstOutputChoice;
        if (output < (int) outputViews.size() && outputViews[(size_t) output] != nullptr)
            ropes[(size_t) input]->start (centreOfOutput (output) + juce::Point<float> (0.0f, 4.0f), centreOfInput (input));
    }
    wake();
}

void PatchPanel::wake()
{
    if (! isTimerRunning())
        startTimerHz (60);
    repaint();
}

void PatchPanel::timerCallback()
{
    bool anyMoving = dragging;

    for (int i = 0; i < layout.numInputs(); ++i)
    {
        const int choice = choices[(size_t) i];
        const int output = choice - firstOutputChoice;
        if (choice < firstOutputChoice || output >= (int) outputViews.size() || outputViews[(size_t) output] == nullptr)
            continue;
        if (liftedCable && i == liftedInput)
            continue;
        ropes[(size_t) i]->step (centreOfOutput (output), centreOfInput (i));
        anyMoving = anyMoving || ropes[(size_t) i]->isMoving();
    }

    if (dragging && dragFrom != nullptr)
    {
        const auto anchor = toFloat (dragFrom->centreInPanel());
        dragRope.step (anchor, plug);
    }

    repaint();
    if (! anyMoving)
        stopTimer();
}

void PatchPanel::paintOverChildren (juce::Graphics& g)
{
    const auto drawRope = [&g] (const Rope& rope, juce::Colour c, bool ghost)
    {
        juce::Path path;
        const auto& pts = rope.points();
        path.startNewSubPath (pts.front());
        for (size_t i = 1; i < pts.size(); ++i)
            path.lineTo (pts[i]);

        g.setColour (juce::Colours::black.withAlpha (ghost ? 0.25f : 0.45f));
        g.strokePath (path, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c.withAlpha (ghost ? 0.75f : 1.0f));
        g.strokePath (path, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c.brighter (0.6f).withAlpha (0.55f));
        g.strokePath (path, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        for (const auto& end : { pts.front(), pts.back() })
        {
            g.setColour (colour::jackHole);
            g.fillEllipse (end.x - 7.0f, end.y - 7.0f, 14.0f, 14.0f);
            g.setColour (c);
            g.fillEllipse (end.x - 5.0f, end.y - 5.0f, 10.0f, 10.0f);
        }
    };

    for (int i = 0; i < layout.numInputs(); ++i)
    {
        const int output = choices[(size_t) i] - firstOutputChoice;
        if (output < 0 || output >= (int) outputViews.size() || outputViews[(size_t) output] == nullptr)
            continue;
        if (liftedCable && i == liftedInput)
            continue;
        drawRope (*ropes[(size_t) i], cableColour (i), false);
    }

    if (dragging && dragFrom != nullptr)
        drawRope (dragRope, colour::cableDefault, true);
}

PatchPanel::JackView* PatchPanel::jackNear (juce::Point<int> p, bool wantOutput) const
{
    JackView* best = nullptr;
    float bestDistance = jackRadius + 12.0f;
    const auto& views = wantOutput ? outputViews : inputViews;
    for (const auto& view : views)
    {
        if (view == nullptr)
            continue;
        const float d = toFloat (view->centreInPanel()).getDistanceFrom (toFloat (p));
        if (d < bestDistance)
        {
            bestDistance = d;
            best = view.get();
        }
    }
    return best;
}

juce::String PatchPanel::describeInput (int input) const
{
    const auto& name = layout.input (input).label;
    const int choice = choices[(size_t) input];
    if (choice == 0)
        return juce::String (name) + " (input): normalled, nothing plugged in. Click to choose a source, or drag a cable here";
    if (choice == 1)
        return juce::String (name) + " (input): tied to 0 V";
    if (choice == 2)
        return juce::String (name) + " (input): tied to +5 V";
    return juce::String (name) + " (input): patched from " + layout.output (choice - firstOutputChoice).label
           + ". Drag the plug to move it; right-click for colour or unplug";
}

void PatchPanel::showSourceMenu (int input)
{
    juce::PopupMenu menu;
    const int current = choices[(size_t) input];
    menu.addSectionHeader (juce::String (layout.input (input).label) + " reads from");
    menu.addItem (1, "Normalled (no cable)", true, current == 0);
    menu.addItem (2, "0 V", true, current == 1);
    menu.addItem (3, "+5 V", true, current == 2);
    menu.addSeparator();
    for (int o = 0; o < layout.numOutputs(); ++o)
        if (! layout.output (o).hidden)
            menu.addItem (100 + o, layout.output (o).label, true, current == firstOutputChoice + o);

    menu.showMenuAsync (juce::PopupMenu::Options(), [this, input] (int result)
    {
        if (result == 0)
            return;
        setCableChoice (input, result >= 100 ? firstOutputChoice + (result - 100) : result - 1);
    });
}

namespace
{
struct Swatch { const char* name; juce::uint32 argb; };
constexpr Swatch swatches[] =
{
    { "Red", 0xffd8352a }, { "Orange", 0xffe8802a }, { "Yellow", 0xffe8d23a }, { "Green", 0xff3fae4a },
    { "Blue", 0xff3a7be0 }, { "Purple", 0xff9a55d0 }, { "Pink", 0xffe66fa8 }, { "White", 0xfff0f0ec }, { "Black", 0xff202022 },
};
juce::String colourProperty (const juce::String& inputId) { return "cableColour." + inputId; }
} // namespace

juce::Colour PatchPanel::cableColour (int input) const
{
    const auto text = state.state.getProperty (colourProperty (layout.input (input).id)).toString();
    return text.isEmpty() ? colour::cableDefault : juce::Colour::fromString (text);
}

void PatchPanel::setCableColour (int input, juce::Colour c)
{
    // Stored in the plugin's state tree (not a parameter): the host saves it with the project.
    state.state.setProperty (colourProperty (layout.input (input).id), c.toString(), nullptr);
}

void PatchPanel::showCableMenu (int input)
{
    juce::PopupMenu menu;
    const bool cabled = choices[(size_t) input] >= firstOutputChoice;
    menu.addSectionHeader (juce::String (layout.input (input).label));
    menu.addItem (1, "Unplug", choices[(size_t) input] != 0);

    juce::PopupMenu colours;
    const auto current = cableColour (input);
    for (int i = 0; i < (int) std::size (swatches); ++i)
        colours.addColouredItem (10 + i, swatches[i].name, juce::Colour (swatches[i].argb), cabled,
                                 current == juce::Colour (swatches[i].argb));
    menu.addSubMenu ("Cable colour", colours, cabled);
    menu.addSeparator();
    menu.addItem (2, "Choose source...");

    menu.showMenuAsync (juce::PopupMenu::Options(), [this, input] (int result)
    {
        if (result == 1)
            setCableChoice (input, 0);
        else if (result == 2)
            showSourceMenu (input);
        else if (result >= 10 && result < 10 + (int) std::size (swatches))
            setCableColour (input, juce::Colour (swatches[result - 10].argb));
    });
}

void PatchPanel::jackPressed (JackView& jack, const juce::MouseEvent& e)
{
    dragFrom = &jack;
    dragging = false;
    liftedCable = false;

    if (! jack.isOutput && e.mods.isPopupMenu())
    {
        dragFrom = nullptr;
        showCableMenu (jack.index);
    }
}

void PatchPanel::jackDragged (JackView& jack, const juce::MouseEvent& e)
{
    if (dragFrom != &jack)
        return;

    plug = toFloat (e.getEventRelativeTo (this).getPosition());

    if (! dragging)
    {
        if (e.getDistanceFromDragStart() < 5)
            return;

        dragging = true;
        auto anchor = toFloat (jack.centreInPanel());

        // Dragging a plugged-in input's plug lifts the cable off: it stays hanging from its source.
        const int choice = jack.isOutput ? 0 : choices[(size_t) jack.index];
        if (! jack.isOutput && choice >= firstOutputChoice)
        {
            liftedCable = true;
            liftedInput = jack.index;
            liftedOutput = choice - firstOutputChoice;
            dragFrom = outputViews[(size_t) liftedOutput].get();
            anchor = toFloat (dragFrom->centreInPanel());
            setCableChoice (jack.index, 0);
        }
        dragRope.start (anchor, plug);
    }
    wake();
}

void PatchPanel::jackReleased (JackView& jack, const juce::MouseEvent& e)
{
    const auto from = dragFrom;
    const bool wasDragging = dragging;
    const bool wasLifted = liftedCable;
    dragFrom = nullptr;
    dragging = false;
    liftedCable = false;

    if (from == nullptr)
        return;

    if (! wasDragging)
    {
        if (! jack.isOutput && ! e.mods.isPopupMenu())
            showSourceMenu (jack.index);
        return;
    }

    // Dropped near a jack of the other kind: that is the patch. A jack of the same kind, or empty
    // panel, leaves the cable unplugged (a lifted cable falls away).
    const auto drop = e.getEventRelativeTo (this).getPosition();
    if (auto* target = jackNear (drop, ! from->isOutput))
    {
        const int input = from->isOutput ? target->index : from->index;
        const int output = from->isOutput ? from->index : target->index;
        setCableChoice (input, firstOutputChoice + output);

        // The rope keeps swinging from where the loose plug was let go.
        ropes[(size_t) input]->start (centreOfOutput (output), plug);
    }
    else if (wasLifted)
        status.show ("Cable unplugged");

    wake();
}
} // namespace omega::ui
