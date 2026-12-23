#include "UI/PatchPanel.h"
#include "UI/ParameterCableModel.h"
#include "UI/Theme.h"

#include <algorithm>
#include <cmath>

namespace omega::ui
{
namespace
{
constexpr int jackWidth = 58, jackHeight = 50, jackCentreY = 31, labelTop = 1, labelHeight = 14;
constexpr float jackRadius = 15.0f;
constexpr int firstOutputChoice = CableModel::firstOutput; // 0 normalled, 1 the 0 V rail, 2 the +5 V rail, then the outputs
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
    // The rope is longer than the gap between the plugs, so it hangs in a curve. A long rope gets less
    // slack in proportion, so it never hangs much more than size::ropeMaxSag below its ends (a rope of span s and
    // slack d sags about sqrt (3 s d / 8)): across the rack it would otherwise cover the mixer.
    const float gap = from.getDistanceFrom (to);
    const float slack = std::min (gap * 0.12f + 46.0f, size::ropeMaxSag * size::ropeMaxSag * (8.0f / 3.0f) / std::max (gap, 1.0f));
    const float length = gap + slack;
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

void Rope::shift (juce::Point<float> delta)
{
    for (auto& p : pos)
        p += delta;
    for (auto& p : previous)
        p += delta;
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
    bool grabbable = true;
    juce::String lockedReason; // shown over a jack that cannot be grabbed

    juce::Point<int> centreInPanel() const { return getPosition() + juce::Point<int> (jackWidth / 2, jackCentreY); }

    void paint (juce::Graphics& g) override
    {
        if (panel.cablesOnly)
            return; // the panel under the layer draws this jack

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
        return (grabbable || lockedReason.isNotEmpty()) && juce::Point<float> ((float) x, (float) y).getDistanceFrom ({ (float) jackWidth * 0.5f, (float) jackCentreY }) < jackRadius + 6.0f;
    }

    void mouseDown (const juce::MouseEvent& e) override { if (grabbable) panel.jackPressed (*this, e); }
    // A drag that has started carries on even if its jack scrolls out of reach meanwhile.
    void mouseDrag (const juce::MouseEvent& e) override { panel.jackDragged (*this, e); }
    void mouseUp (const juce::MouseEvent& e) override { panel.jackReleased (*this, e); }

    void mouseEnter (const juce::MouseEvent&) override
    {
        if (! grabbable)
            panel.status.show (lockedReason);
        else
            panel.status.show (isOutput ? panel.describeOutput (index) : panel.describeInput (index));
    }
    void mouseExit (const juce::MouseEvent&) override { panel.status.show ({}); }
};

// ---------------------------------------------------------------- PatchPanel

PatchPanel::PatchPanel (omega::ProcessorBase& s, const PatchBay& jackLayout, const juce::String& prefix,
                        StatusBar& bar)
    : ownedModel (std::make_unique<ParameterCableModel> (s, jackLayout, prefix)), model (*ownedModel), status (bar)
{
    buildJacks();
    connectModel();
}

PatchPanel::PatchPanel (CableModel& m, StatusBar& bar)
    : model (m), status (bar)
{
    buildJacks();
    connectModel();
}

PatchPanel::~PatchPanel()
{
    model.onChoiceChanged = nullptr;
    model.onAppearanceChanged = nullptr;
    model.onJacksChanged = nullptr;
    stopTimer();
}

void PatchPanel::buildJacks()
{
    cancelDrag();
    outputViews.clear();
    inputViews.clear();
    ropes.clear();

    for (int o = 0; o < model.numOutputs(); ++o)
    {
        if (model.output (o).hidden)
        {
            outputViews.push_back (nullptr);
            continue;
        }
        outputViews.push_back (std::make_unique<JackView> (*this, true, o, model.output (o)));
        addAndMakeVisible (*outputViews.back());
    }

    for (int i = 0; i < model.numInputs(); ++i)
    {
        inputViews.push_back (std::make_unique<JackView> (*this, false, i, model.input (i)));
        addAndMakeVisible (*inputViews.back());
        ropes.push_back (std::make_unique<Rope>());
    }

    for (int i = 0; i < model.numInputs(); ++i)
        cableChanged (i);
}

void PatchPanel::connectModel()
{
    // Once, from the constructor: a callback must never be replaced while it runs.
    model.onChoiceChanged = [this] (int input) { cableChanged (input); };
    model.onAppearanceChanged = [this] { wake(); };
    model.onJacksChanged = [this]
    {
        buildJacks();
        if (onJacksRebuilt)
            onJacksRebuilt();
    };
}

void PatchPanel::cancelDrag()
{
    dragFrom = nullptr;
    drag = Drag::none;
    dragCable = -1;
    if (onDragEnded)
        onDragEnded();
}

void PatchPanel::placeOutput (int output, juce::Point<int> centre)
{
    if (! juce::isPositiveAndBelow (output, (int) outputViews.size()))
        return;
    if (auto* view = outputViews[(size_t) output].get())
        view->setTopLeftPosition (centre.x - jackWidth / 2, centre.y - jackCentreY);
}

void PatchPanel::placeInput (int input, juce::Point<int> centre)
{
    if (juce::isPositiveAndBelow (input, (int) inputViews.size()))
        inputViews[(size_t) input]->setTopLeftPosition (centre.x - jackWidth / 2, centre.y - jackCentreY);
}

juce::Point<int> PatchPanel::outputCentre (int output) const
{
    if (! juce::isPositiveAndBelow (output, (int) outputViews.size()) || outputViews[(size_t) output] == nullptr)
        return {};
    return outputViews[(size_t) output]->centreInPanel();
}

juce::Point<int> PatchPanel::inputCentre (int input) const
{
    if (! juce::isPositiveAndBelow (input, (int) inputViews.size()))
        return {};
    return inputViews[(size_t) input]->centreInPanel();
}

void PatchPanel::jacksMoved (juce::Point<float> delta, std::function<bool (int input)> carried)
{
    if (carried && delta != juce::Point<float>())
        for (int i = 0; i < model.numInputs(); ++i)
            if (isPatched (i) && carried (i))
                ropes[(size_t) i]->shift (delta);
    wake();
}

void PatchPanel::setJacksOnly (bool only)
{
    jacksOnly = only;
    if (only)
    {
        cancelDrag();
        stopTimer();
    }
    repaint();
}

void PatchPanel::setCablesOnly (bool only)
{
    cablesOnly = only;
    for (auto* views : { &outputViews, &inputViews })
        for (auto& view : *views)
            if (view != nullptr)
                view->repaint();
    repaint();
}

void PatchPanel::setInputGrabbable (int input, bool can, const juce::String& reason)
{
    if (juce::isPositiveAndBelow (input, (int) inputViews.size()))
    {
        inputViews[(size_t) input]->grabbable = can;
        inputViews[(size_t) input]->lockedReason = can ? juce::String() : reason;
    }
}

void PatchPanel::setOutputGrabbable (int output, bool can, const juce::String& reason)
{
    if (juce::isPositiveAndBelow (output, (int) outputViews.size()))
        if (auto* view = outputViews[(size_t) output].get())
        {
            view->grabbable = can;
            view->lockedReason = can ? juce::String() : reason;
        }
}

bool PatchPanel::hitTest (int x, int y)
{
    if (jacksOnly)
        return false;

    // Only the jacks take the mouse; the panel around them belongs to whatever is underneath.
    for (auto* views : { &outputViews, &inputViews })
        for (auto& view : *views)
            if (view != nullptr && view->getBounds().contains (x, y))
                return true;
    return false;
}

juce::Point<float> PatchPanel::centreOfOutput (int output) const { return toFloat (outputViews[(size_t) output]->centreInPanel()); }
juce::Point<float> PatchPanel::centreOfInput (int input) const { return toFloat (inputViews[(size_t) input]->centreInPanel()); }

void PatchPanel::cableChanged (int input)
{
    const int choice = choiceOf (input);
    auto& view = *inputViews[(size_t) input];
    view.railTag = choice == 1 ? "0 V" : choice == 2 ? "+5 V" : "";
    view.repaint();

    if (isPatched (input) && view.getWidth() > 0)
        ropes[(size_t) input]->start (farEndPosition (input) + juce::Point<float> (0.0f, 4.0f), centreOfInput (input));
    wake();
}

// ---------------------------------------------------------------- Cables and stack links

int PatchPanel::sourceOutput (int input) const
{
    const int output = choiceOf (input) - firstOutputChoice;
    if (output < 0 || output >= (int) outputViews.size() || outputViews[(size_t) output] == nullptr)
        return -1;
    return output;
}

bool PatchPanel::isPatched (int input) const { return sourceOutput (input) >= 0; }

int PatchPanel::linkOf (int input) const
{
    const int on = model.link (input);
    return juce::isPositiveAndBelow (on, model.numInputs()) ? on : -1;
}

bool PatchPanel::wouldLoop (int input, int onInput) const
{
    // Follow the links from onInput: reaching input again means a cable stacked, through others, on itself.
    int at = onInput;
    for (int steps = 0; at >= 0 && steps <= model.numInputs(); ++steps)
    {
        if (at == input)
            return true;
        at = linkOf (at);
    }
    return at >= 0; // a chain longer than the jacks is a loop elsewhere
}

int PatchPanel::stackedOn (int input) const
{
    // A link holds while both ends carry a cable from the same output and the chain has no loop. A link
    // made stale by automation, a preset or the host is ignored (drawn from the output), not cleared.
    const int on = linkOf (input);
    if (on < 0 || on == input || ! isPatched (input) || ! isPatched (on) || choiceOf (on) != choiceOf (input))
        return -1;
    return wouldLoop (input, on) ? -1 : on;
}

void PatchPanel::clearLinksOnto (int input)
{
    for (int m = 0; m < model.numInputs(); ++m)
        if (m != input && linkOf (m) == input)
        {
            model.setLink (m, -1);
            makeNewest (m); // re-drawn from its output, at the top of that stack
        }
}

void PatchPanel::makeNewest (int input)
{
    // One counter across every jack the model holds, so a stack mixing cables from different stores
    // still sorts.
    int newest = 0;
    for (int m = 0; m < model.numInputs(); ++m)
        newest = std::max (newest, cableOrder (m));
    model.setOrder (input, newest + 1);
}

void PatchPanel::unplug (int input)
{
    clearLinksOnto (input);
    model.setChoice (input, CableModel::normalled);
    model.setLink (input, -1);
}

void PatchPanel::patchNew (int input, int choice, int onInput)
{
    // A new cable into an input replaces whatever was there; cables stacked on the old one keep their source.
    // The source first, then the look: where a model keeps a cable's look can depend on its source.
    clearLinksOnto (input);
    model.setChoice (input, choice);
    model.setLink (input, onInput);
    resetCableColour (input);
    makeNewest (input);
}

// ---------------------------------------------------------------- Stacks

std::vector<PatchPanel::Plug> PatchPanel::stackOf (const JackView& jack) const
{
    std::vector<Plug> stack;
    std::vector<int> farEnds;

    if (jack.isOutput)
    {
        for (int m = 0; m < model.numInputs(); ++m)
            if (sourceOutput (m) == jack.index && stackedOn (m) < 0)
                farEnds.push_back (m);
    }
    else
    {
        if (isPatched (jack.index))
            stack.push_back ({ jack.index, false }); // its own plug is at the bottom
        for (int m = 0; m < model.numInputs(); ++m)
            if (stackedOn (m) == jack.index)
                farEnds.push_back (m);
    }

    std::sort (farEnds.begin(), farEnds.end(), [this] (int a, int b) { return cableOrder (a) < cableOrder (b); });
    for (int m : farEnds)
        stack.push_back ({ m, true });
    return stack;
}

juce::Point<float> PatchPanel::plugPosition (juce::Point<float> centre, int level) const
{
    const auto steps = (float) std::min (level, size::plugStackMaxSteps);
    return centre + juce::Point<float> (size::plugStackDx * steps, size::plugStackDy * steps);
}

juce::Point<float> PatchPanel::farEndPosition (int input) const
{
    const int on = stackedOn (input);
    const auto& jack = on >= 0 ? *inputViews[(size_t) on] : *outputViews[(size_t) sourceOutput (input)];
    const auto stack = stackOf (jack);
    for (size_t level = 0; level < stack.size(); ++level)
        if (stack[level].cable == input && stack[level].farEnd)
            return plugPosition (toFloat (jack.centreInPanel()), (int) level);
    return toFloat (jack.centreInPanel());
}

juce::Point<float> PatchPanel::nextPlugPosition (const JackView& jack) const
{
    return plugPosition (toFloat (jack.centreInPanel()), (int) stackOf (jack).size());
}

PatchPanel::Plug PatchPanel::plugUnder (const JackView& jack, juce::Point<float> p) const
{
    // The topmost plug under the pointer, else the top of the stack.
    const auto stack = stackOf (jack);
    const auto centre = toFloat (jack.centreInPanel());
    for (int level = (int) stack.size() - 1; level >= 0; --level)
        if (plugPosition (centre, level).getDistanceFrom (p) <= size::plugRadius)
            return stack[(size_t) level];
    return stack.empty() ? Plug {} : stack.back();
}

// ---------------------------------------------------------------- Animation and drawing

void PatchPanel::wake()
{
    if (jacksOnly)
        return;
    if (! isTimerRunning())
        startTimerHz (60);
    repaint();
}

juce::Point<float> PatchPanel::dragAnchor() const
{
    switch (drag)
    {
        case Drag::newFromOutput:
        case Drag::newStacked:    return dragFrom != nullptr ? nextPlugPosition (*dragFrom) : plug;
        case Drag::newFromInput:  return dragFrom != nullptr ? toFloat (dragFrom->centreInPanel()) : plug;
        case Drag::liftNear:      return farEndPosition (dragCable);
        case Drag::liftFar:       return centreOfInput (dragCable);
        case Drag::none:          break;
    }
    return plug;
}

void PatchPanel::timerCallback()
{
    bool anyMoving = drag != Drag::none;

    for (int i = 0; i < model.numInputs(); ++i)
    {
        if (! isPatched (i) || (drag != Drag::none && i == dragCable && (drag == Drag::liftNear || drag == Drag::liftFar)))
            continue;
        ropes[(size_t) i]->step (farEndPosition (i), centreOfInput (i));
        anyMoving = anyMoving || ropes[(size_t) i]->isMoving();
    }

    if (drag != Drag::none)
        dragRope.step (dragAnchor(), plug);

    repaint();
    if (! anyMoving)
        stopTimer();
}

void PatchPanel::paintOverChildren (juce::Graphics& g)
{
    if (jacksOnly)
        return; // another layer draws the cables

    // A patch lead: a smooth curve through the rope's points, its soft shadow on the panel (the light
    // up and left), a dark edge, its colour, and a shine along the top. Each end thickens into the
    // plug's boot.
    const auto drawRope = [&g] (const Rope& rope, juce::Colour c, bool ghost)
    {
        const auto& pts = rope.points();
        if (pts.size() < 2)
            return;
        juce::Path path;
        path.startNewSubPath (pts.front());
        if (pts.size() == 2)
            path.lineTo (pts.back());
        else
        {
            for (size_t i = 1; i + 1 < pts.size(); ++i)
                path.quadraticTo (pts[i], (pts[i] + pts[i + 1]) * 0.5f);
            path.lineTo (pts.back());
        }

        const float w = size::cableWidth, alpha = ghost ? strength::cableGhost : 1.0f;
        const juce::PathStrokeType stroke (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        const auto strokeOf = [] (float width) { return juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
        const auto shifted = [&path] (float dx, float dy)
        {
            auto p = path;
            p.applyTransform (juce::AffineTransform::translation (dx, dy));
            return p;
        };

        g.setColour (juce::Colours::black.withAlpha (strength::cableShadowSoft * alpha));
        g.strokePath (shifted (size::cableShadowDx, size::cableShadowDy), strokeOf (w + size::cableShadowSpread));
        g.setColour (juce::Colours::black.withAlpha (strength::cableShadowCore * alpha));
        g.strokePath (shifted (size::cableShadowDx * size::cableShadowCoreShift, size::cableShadowDy * size::cableShadowCoreShift),
                      strokeOf (w + size::cableShadowCoreWidth));

        g.setColour (c.darker (strength::cableEdgeShade).withAlpha (alpha));
        g.strokePath (path, strokeOf (w + size::cableEdgeWidth));
        g.setColour (c.withAlpha (alpha));
        g.strokePath (path, stroke);
        g.setColour (c.darker (strength::cableUndersideShade).withAlpha (strength::cableUnderside * alpha));
        g.strokePath (shifted (size::cableUndersideDx, size::cableUndersideDy), strokeOf (w * size::cableUndersideWidth));
        g.setColour (c.brighter (strength::cableShineLift).withAlpha (strength::cableShine * alpha));
        g.strokePath (shifted (size::cableShineDx, size::cableShineDy), strokeOf (w * size::cableShineWidth));

        // The boots: a short, thicker sleeve where the lead leaves each plug.
        const auto boot = [&] (juce::Point<float> end, juce::Point<float> towards)
        {
            const auto d = towards - end;
            const float len = d.getDistanceFromOrigin();
            if (len < 0.5f)
                return;
            const auto tip = end + d * (juce::jmin (size::cableBootLength, len) / len);
            const juce::Line<float> sleeve (end, tip);
            g.setColour (c.darker (strength::cableEdgeShade).withAlpha (alpha));
            g.drawLine (sleeve, w + size::cableBootEdgeWidth);
            g.setColour (c.darker (strength::cableBootShade).withAlpha (alpha));
            g.drawLine (sleeve, w + size::cableBootWidth);
        };
        const auto along = [&pts] (bool fromStart)
        {
            // The first point at least a boot's length from the end, for the boot's direction.
            const auto end = fromStart ? pts.front() : pts.back();
            for (size_t k = 1; k < pts.size(); ++k)
            {
                const auto q = fromStart ? pts[k] : pts[pts.size() - 1 - k];
                if (q.getDistanceFrom (end) >= size::cableBootLength)
                    return q;
            }
            return fromStart ? pts.back() : pts.front();
        };
        boot (pts.front(), along (true));
        boot (pts.back(), along (false));
    };
    // A plug seen from above: a metal collar, its cap in the cable's colour lit from up and left, and the
    // socket in its back another lead can go in.
    const auto drawPlug = [&g] (juce::Point<float> at, juce::Colour c)
    {
        const auto circle = [at] (float r) { return juce::Rectangle<float> (at.x - r, at.y - r, 2.0f * r, 2.0f * r); };
        g.setColour (juce::Colours::black.withAlpha (strength::plugShadow));
        g.fillEllipse (circle (size::plugRadius + 1.0f).translated (size::cableShadowDx * size::cableShadowCoreShift,
                                                                    size::cableShadowDy * size::cableShadowCoreShift));
        const float R = size::plugRadius;
        g.setGradientFill (juce::ColourGradient (colour::capLight, at.x - R * 0.7f, at.y - R * 0.8f,
                                                 colour::capDark.darker (strength::plugCollarShade), at.x + R * 0.7f, at.y + R * 0.8f, false));
        g.fillEllipse (circle (R));
        g.setColour (juce::Colours::black.withAlpha (strength::plugCollarOutline));
        g.drawEllipse (circle (R - 0.4f), 0.8f);
        const float r = size::plugBodyRadius;
        g.setColour (juce::Colours::black.withAlpha (strength::plugCapRing));
        g.fillEllipse (circle (r + 1.0f));
        g.setGradientFill (juce::ColourGradient (c.brighter (strength::plugCapLift), at.x - r * 0.6f, at.y - r * 0.7f,
                                                 c.darker (strength::plugCapShade), at.x + r * 0.7f, at.y + r * 0.8f, true));
        g.fillEllipse (circle (r));
        g.setColour (juce::Colours::white.withAlpha (strength::plugCapHighlight));
        g.drawEllipse (circle (r - 0.6f), 0.8f);
        g.setColour (colour::jackHole);
        g.fillEllipse (circle (size::plugSocketRadius));
    };

    const bool lifting = drag == Drag::liftNear || drag == Drag::liftFar;
    const auto lifted = [&] (int cable) { return lifting && cable == dragCable; };

    for (int i = 0; i < model.numInputs(); ++i)
        if (isPatched (i) && ! lifted (i))
        {
            juce::Graphics::ScopedSaveState saved (g);
            if (ropeArea)
                g.reduceClipRegion (ropeArea (i));
            drawRope (*ropes[(size_t) i], cableColour (i), false);
        }

    // Every jack's stack, bottom first, so a higher plug covers the one below. A lifted cable keeps the
    // plug that stays put and loses the one in the hand.
    for (auto* views : { &outputViews, &inputViews })
        for (const auto& view : *views)
        {
            if (view == nullptr)
                continue;
            const auto stack = stackOf (*view);
            const auto centre = toFloat (view->centreInPanel());
            juce::Graphics::ScopedSaveState saved (g);
            if (plugArea)
                g.reduceClipRegion (plugArea (view->isOutput, view->index));
            for (size_t level = 0; level < stack.size(); ++level)
            {
                const auto& p = stack[level];
                const bool inHand = lifting && p.cable == dragCable && p.farEnd == (drag == Drag::liftFar);
                if (! inHand)
                    drawPlug (plugPosition (centre, (int) level), cableColour (p.cable));
            }
        }

    if (drag != Drag::none)
    {
        // A lifted cable keeps its colour; a new one is the default until it is given another.
        const auto c = lifting ? cableColour (dragCable) : colour::cableDefault;
        drawRope (dragRope, c, true);
        drawPlug (dragRope.points().front(), c);
        drawPlug (plug, c);
    }
}

// ---------------------------------------------------------------- Finding jacks and describing them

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

PatchPanel::JackView* PatchPanel::anyJackNear (juce::Point<int> p) const
{
    auto* out = jackNear (p, true);
    auto* in = jackNear (p, false);
    if (out == nullptr || in == nullptr)
        return out != nullptr ? out : in;
    const auto at = toFloat (p);
    return toFloat (out->centreInPanel()).getDistanceFrom (at) <= toFloat (in->centreInPanel()).getDistanceFrom (at) ? out : in;
}

namespace
{
juce::String named (const juce::String& bayName, const std::string& label, bool sameBay)
{
    return sameBay || bayName.isEmpty() ? juce::String (label) : bayName + " " + label;
}
} // namespace

juce::String PatchPanel::outputLabel (int output, int seenFrom) const
{
    const int bay = model.bayOfOutput (output);
    return named (model.bayName (bay), model.output (output).label, bay == seenFrom);
}

juce::String PatchPanel::inputLabel (int input, int seenFrom) const
{
    const int bay = model.bayOfInput (input);
    return named (model.bayName (bay), model.input (input).label, bay == seenFrom);
}

juce::String PatchPanel::describeOutput (int output) const
{
    const int here = model.bayOfOutput (output);
    juce::StringArray feeds;
    for (const auto& p : stackOf (*outputViews[(size_t) output]))
        feeds.add (inputLabel (p.cable, here));
    if (feeds.isEmpty())
        return outputLabel (output, here) + " (output): drag to an input to patch";
    return outputLabel (output, here) + " (output): feeds " + feeds.joinIntoString (", ")
           + ". Drag for another cable, Ctrl-drag a plug to move it, right-click for the list";
}

juce::String PatchPanel::describeInput (int input) const
{
    const int here = model.bayOfInput (input);
    const auto name = inputLabel (input, here);
    const int choice = choiceOf (input);
    if (choice == CableModel::normalled && model.describeUnpatched (input).isNotEmpty())
        return model.describeUnpatched (input);
    if (choice == CableModel::normalled)
        return name + " (input): normalled, nothing plugged in. Click to choose a source, or drag a cable here";
    if (choice == CableModel::zeroVolts)
        return name + " (input): tied to 0 V";
    if (choice == CableModel::fiveVolts)
        return name + " (input): tied to +5 V";

    const auto source = outputLabel (choice - firstOutputChoice, here);
    auto text = name + " (input): patched from " + source + ". Drag the plug to move it, Ctrl-drag to take " + source
                + " on to another input, right-click for colour or unplug";
    juce::StringArray stacked;
    for (const auto& p : stackOf (*inputViews[(size_t) input]))
        if (p.farEnd)
            stacked.add (inputLabel (p.cable, here));
    if (! stacked.isEmpty())
        text << ". Stacked on it: " << stacked.joinIntoString (", ") << ".";
    return text;
}

juce::String PatchPanel::refusalAt (const JackView* target) const
{
    if (target == nullptr)
        return {};
    switch (drag)
    {
        // The plug going in an input: an output can't take it.
        case Drag::newFromOutput:
        case Drag::newStacked:
        case Drag::liftNear:
            if (target->isOutput)
                return "Can't patch into an output: drop it on an input";
            break;
        // The plug that reads an output: an input only gives it a signal if it has a cable to share.
        case Drag::newFromInput:
        case Drag::liftFar:
        {
            const int own = drag == Drag::newFromInput ? dragFrom->index : dragCable;
            if (! target->isOutput && target->index != own && ! isPatched (target->index))
                return "Can't patch an input into an input: drop it on an output, or on a patched input to share its signal";
            break;
        }
        case Drag::none:
            break;
    }
    return {};
}

juce::String PatchPanel::describeDrop (juce::Point<int> at) const
{
    const auto* target = anyJackNear (at);
    if (const auto refused = refusalAt (target); refused.isNotEmpty())
        return refused;
    // Named as seen from the jack the drag started on.
    const int here = dragFrom == nullptr ? -1
                     : dragFrom->isOutput ? model.bayOfOutput (dragFrom->index) : model.bayOfInput (dragFrom->index);
    const auto outputLabel = [this, here] (int output) { return PatchPanel::outputLabel (output, here); };
    const auto inputLabel = [this, here] (int input) { return PatchPanel::inputLabel (input, here); };
    const auto sourceName = [&] (int input) { return outputLabel (sourceOutput (input)); };
    const bool targetPatched = target != nullptr && ! target->isOutput && isPatched (target->index);

    switch (drag)
    {
        case Drag::newFromOutput:
            if (target != nullptr && ! target->isOutput)
                return "Drop to patch " + outputLabel (dragFrom->index) + " into " + inputLabel (target->index);
            break;
        case Drag::newFromInput:
            if (target != nullptr && target->isOutput)
                return "Drop to patch " + outputLabel (target->index) + " into " + inputLabel (dragFrom->index);
            if (targetPatched && target->index != dragFrom->index && ! wouldLoop (dragFrom->index, target->index))
                return "Drop to stack on " + inputLabel (target->index) + " (reads " + sourceName (target->index) + ")";
            break;
        case Drag::newStacked:
            if (target != nullptr && ! target->isOutput && target->index != dragCable)
                return wouldLoop (target->index, dragCable) ? juce::String ("Can't stack a cable on itself")
                                                            : "Drop to patch " + sourceName (dragCable) + " into " + inputLabel (target->index);
            break;
        case Drag::liftNear:
            if (target != nullptr && ! target->isOutput)
                return target->index == dragCable ? juce::String ("Drop to put the plug back")
                                                  : "Drop to patch " + sourceName (dragCable) + " into " + inputLabel (target->index);
            return "Drop to unplug";
        case Drag::liftFar:
            if (target != nullptr && target->isOutput)
                return "Drop to patch " + outputLabel (target->index) + " into " + inputLabel (dragCable);
            if (targetPatched && target->index != dragCable)
                return wouldLoop (dragCable, target->index) ? juce::String ("Can't stack a cable on itself")
                                                            : "Drop to stack on " + inputLabel (target->index) + " (reads " + sourceName (target->index) + ")";
            if (target == nullptr)
                return "Drop to unplug";
            break;
        case Drag::none:
            break;
    }
    return {};
}

// ---------------------------------------------------------------- Menus

namespace
{
struct Swatch { const char* name; juce::uint32 argb; };
constexpr Swatch swatches[] =
{
    // Muted, as real patch leads are: they read against the black panel without shouting over it.
    { "Red", 0xffb83a30 }, { "Orange", 0xffc27a3a }, { "Yellow", 0xffc8b04c }, { "Green", 0xff55935a },
    { "Teal", 0xff3f938f }, { "Blue", 0xff4672b4 }, { "Purple", 0xff7e5ca8 }, { "Pink", 0xffbf6c93 },
    { "Brown", 0xff8a6648 }, { "Grey", 0xff8d8f92 }, { "White", 0xffd9d7d0 }, { "Black", 0xff2a2a2d },
};
} // namespace

juce::Colour PatchPanel::cableColour (int input) const
{
    return model.colour (input).value_or (colour::cableDefault);
}

void PatchPanel::showSourceMenu (int input)
{
    const int here = model.bayOfInput (input);
    juce::PopupMenu menu;
    const int current = choiceOf (input);
    menu.addSectionHeader (inputLabel (input, here) + " reads from");
    menu.addItem (1, "Normalled (no cable)", true, current == CableModel::normalled);
    menu.addItem (2, "0 V", true, current == CableModel::zeroVolts);
    menu.addItem (3, "+5 V", true, current == CableModel::fiveVolts);
    menu.addSeparator();

    // This jack's own bay first, then one submenu for each other bay, in bay order.
    std::vector<int> otherBays;
    for (int o = 0; o < model.numOutputs(); ++o)
    {
        if (model.output (o).hidden)
            continue;
        const int bay = model.bayOfOutput (o);
        if (bay == here)
            menu.addItem (100 + o, model.output (o).label, true, current == firstOutputChoice + o);
        else if (std::find (otherBays.begin(), otherBays.end(), bay) == otherBays.end())
            otherBays.push_back (bay);
    }
    for (int bay : otherBays)
    {
        juce::PopupMenu sub;
        bool ticked = false;
        for (int o = 0; o < model.numOutputs(); ++o)
            if (! model.output (o).hidden && model.bayOfOutput (o) == bay)
            {
                const bool isCurrent = current == firstOutputChoice + o;
                ticked = ticked || isCurrent;
                sub.addItem (100 + o, model.output (o).label, true, isCurrent);
            }
        menu.addSubMenu (model.bayName (bay), sub, true, nullptr, ticked);
    }

    menu.showMenuAsync (juce::PopupMenu::Options(), [this, input] (int result)
    {
        if (result == 0)
            return;
        const int choice = result >= 100 ? firstOutputChoice + (result - 100) : result - 1;
        if (choice == choiceOf (input))
            return;
        // Re-sourced by the user: the cables stacked on it keep their own source.
        clearLinksOnto (input);
        model.setChoice (input, choice);
        model.setLink (input, -1);
    });
}

void PatchPanel::addColourMenu (juce::PopupMenu& menu, int input, int firstId) const
{
    juce::PopupMenu colours;
    const auto current = cableColour (input);
    const bool cabled = isPatched (input);
    for (int i = 0; i < (int) std::size (swatches); ++i)
        colours.addColouredItem (firstId + i, swatches[i].name, juce::Colour (swatches[i].argb), cabled,
                                 current == juce::Colour (swatches[i].argb));
    menu.addSubMenu ("Cable colour", colours, cabled);
}

void PatchPanel::showCableMenu (int input)
{
    juce::PopupMenu menu;
    menu.addSectionHeader (inputLabel (input, model.bayOfInput (input)));
    menu.addItem (1, "Unplug", choiceOf (input) != 0);
    addColourMenu (menu, input, 10);
    menu.addSeparator();
    menu.addItem (2, "Choose source...");

    menu.showMenuAsync (juce::PopupMenu::Options(), [this, input] (int result)
    {
        if (result == 1)
            unplug (input);
        else if (result == 2)
            showSourceMenu (input);
        else if (result >= 10 && result < 10 + (int) std::size (swatches))
            setCableColour (input, juce::Colour (swatches[result - 10].argb));
    });
}

void PatchPanel::showOutputMenu (int output)
{
    const auto stack = stackOf (*outputViews[(size_t) output]);
    std::vector<int> fed;
    for (int m = 0; m < model.numInputs(); ++m)
        if (sourceOutput (m) == output)
            fed.push_back (m); // stacked ones too: they read this output
    if (fed.empty())
        return;

    // Ids: 1000 * (row + 1) + 1 unplugs a cable, + 10.. its colours; 1 unplugs them all.
    juce::PopupMenu menu;
    const int here = model.bayOfOutput (output);
    menu.addSectionHeader (outputLabel (output, here) + " feeds");
    for (size_t row = 0; row < fed.size(); ++row)
    {
        juce::PopupMenu cable;
        const int base = 1000 * ((int) row + 1);
        cable.addItem (base + 1, "Unplug");
        addColourMenu (cable, fed[row], base + 10);
        menu.addSubMenu (inputLabel (fed[row], here), cable);
    }
    menu.addSeparator();
    menu.addItem (1, "Unplug all");

    menu.showMenuAsync (juce::PopupMenu::Options(), [this, fed] (int result)
    {
        if (result == 1)
        {
            for (int m : fed)
                unplug (m);
            return;
        }
        const int row = result / 1000 - 1, item = result % 1000;
        if (row < 0 || row >= (int) fed.size())
            return;
        if (item == 1)
            unplug (fed[(size_t) row]);
        else if (item >= 10 && item < 10 + (int) std::size (swatches))
            setCableColour (fed[(size_t) row], juce::Colour (swatches[item - 10].argb));
    });
}

// ---------------------------------------------------------------- Gestures

void PatchPanel::jackPressed (JackView& jack, const juce::MouseEvent& e)
{
    dragFrom = &jack;
    drag = Drag::none;
    pressedWithCommand = e.mods.isCommandDown();
    pressedPlug = plugUnder (jack, toFloat (e.getEventRelativeTo (this).getPosition()));

    if (e.mods.isPopupMenu())
    {
        dragFrom = nullptr;
        if (jack.isOutput)
            showOutputMenu (jack.index);
        else
            showCableMenu (jack.index);
    }
}

void PatchPanel::jackDragged (JackView& jack, const juce::MouseEvent& e)
{
    if (dragFrom != &jack)
        return;

    const auto at = e.getEventRelativeTo (this).getPosition();
    plug = toFloat (at);

    if (drag == Drag::none)
    {
        if (e.getDistanceFromDragStart() < 5)
            return;

        // Plain drag does what the jack's kind suggests, Ctrl-drag the other thing (design doc, "Gestures").
        const bool hasPlug = pressedPlug.cable >= 0;
        if (jack.isOutput)
        {
            if (pressedWithCommand && hasPlug)
            {
                drag = Drag::liftFar;
                dragCable = pressedPlug.cable;
            }
            else
                drag = Drag::newFromOutput;
        }
        else if (! isPatched (jack.index))
            drag = Drag::newFromInput;
        else if (pressedWithCommand)
        {
            drag = Drag::newStacked;
            dragCable = jack.index;
        }
        else
        {
            drag = pressedPlug.farEnd ? Drag::liftFar : Drag::liftNear;
            dragCable = pressedPlug.cable;
        }
        dragRope.start (dragAnchor(), plug);
    }
    status.show (describeDrop (at));
    if (onDragMoved)
        onDragMoved (at);
    wake();
}

void PatchPanel::jackReleased (JackView& jack, const juce::MouseEvent& e)
{
    const auto at = e.getEventRelativeTo (this).getPosition();
    const auto was = drag;

    if (dragFrom == nullptr)
        return;

    if (was == Drag::none)
    {
        dragFrom = nullptr;
        if (! jack.isOutput && ! e.mods.isPopupMenu())
            showSourceMenu (jack.index);
        return;
    }

    drop (at);
    dragFrom = nullptr;
    drag = Drag::none;
    dragCable = -1;
    if (onDragEnded)
        onDragEnded();
    wake();
}

void PatchPanel::drop (juce::Point<int> at)
{
    auto* target = anyJackNear (at);
    // A plug let go on a jack of the wrong kind changes nothing: a lifted cable goes back where it was.
    if (const auto refused = refusalAt (target); refused.isNotEmpty())
    {
        status.show (refused);
        return;
    }
    const bool onInput = target != nullptr && ! target->isOutput;
    const bool onOutput = target != nullptr && target->isOutput;
    const int k = onInput ? target->index : -1;

    // The rope of the cable that lands keeps swinging from where the loose plug was let go.
    const auto settle = [this] (int input) { if (isPatched (input)) ropes[(size_t) input]->start (farEndPosition (input), plug); };

    switch (drag)
    {
        case Drag::newFromOutput:
            if (onInput)
            {
                patchNew (k, firstOutputChoice + dragFrom->index, -1);
                settle (k);
            }
            break;

        case Drag::newFromInput:
        {
            const int i = dragFrom->index;
            if (onOutput)
                patchNew (i, firstOutputChoice + target->index, -1);
            else if (onInput && k != i && isPatched (k) && ! wouldLoop (i, k))
                patchNew (i, choiceOf (k), k);
            settle (i);
            break;
        }

        case Drag::newStacked:
            if (onInput && k != dragCable)
            {
                if (wouldLoop (k, dragCable))
                    status.show ("Can't stack a cable on itself");
                else
                {
                    patchNew (k, choiceOf (dragCable), dragCable);
                    settle (k);
                }
            }
            break;

        case Drag::liftNear:
        {
            const int i = dragCable;
            if (onInput && k == i)
                break; // put back where it was
            if (! onInput)
            {
                unplug (i);
                status.show ("Cable unplugged");
                break;
            }
            const int on = stackedOn (i);
            if (on == k || (on >= 0 && wouldLoop (k, on)))
            {
                status.show ("Can't stack a cable on itself");
                break;
            }
            // The cable moves to k with its colour, its far end and the cables stacked on it.
            const int choice = choiceOf (i);
            const auto colour = cableColour (i);
            std::vector<int> riders;
            for (const auto& p : stackOf (*inputViews[(size_t) i]))
                if (p.farEnd)
                    riders.push_back (p.cable);

            clearLinksOnto (k);
            model.setChoice (k, choice);
            for (int m : riders)
                model.setLink (m, k);
            model.setLink (k, on);
            setCableColour (k, colour);
            makeNewest (k);
            model.setChoice (i, CableModel::normalled);
            model.setLink (i, -1);
            settle (k);
            break;
        }

        case Drag::liftFar:
        {
            const int i = dragCable;
            if (onOutput)
            {
                if (firstOutputChoice + target->index != choiceOf (i))
                    clearLinksOnto (i);
                model.setChoice (i, firstOutputChoice + target->index);
                model.setLink (i, -1);
                makeNewest (i);
                settle (i);
            }
            else if (onInput && k != i && isPatched (k))
            {
                if (wouldLoop (i, k))
                {
                    status.show ("Can't stack a cable on itself");
                    break;
                }
                if (choiceOf (k) != choiceOf (i))
                    clearLinksOnto (i);
                model.setChoice (i, choiceOf (k));
                model.setLink (i, k);
                makeNewest (i);
                settle (i);
            }
            else if (! onInput)
            {
                unplug (i);
                status.show ("Cable unplugged");
            }
            break; // on an input with no cable, or its own: nothing changes
        }

        case Drag::none:
            break;
    }
}
} // namespace omega::ui
