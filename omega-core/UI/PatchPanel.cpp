#include "UI/PatchPanel.h"
#include "UI/PanelArt.h"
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

class PatchPanel::JackView : public juce::Component, public art::ShadowCaster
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

    int nut() const { return index * 2 + (isOutput ? 1 : 0); } // which way its nut is turned
    juce::Point<int> centreInPanel() const { return getPosition() + juce::Point<int> (jackWidth / 2, jackCentreY); }

    void paintShadow (juce::Graphics& g) const override
    {
        if (panel.jacksInFace)
            return;
        if (panel.roundJacks)
            art::roundJackShadow (g, { (float) jackWidth * 0.5f, (float) jackCentreY });
        else if (! panel.cablesOnly)
            art::jackShadow (g, { (float) jackWidth * 0.5f, (float) jackCentreY }, nut());
    }

    void paint (juce::Graphics& g) override
    {
        if (panel.cablesOnly)
            return; // the panel under the layer draws this jack

        const juce::Point<float> c ((float) jackWidth * 0.5f, (float) jackCentreY);

        // The label sits above the jack; outputs are printed inverted, white box and dark text.
        const auto textArea = juce::Rectangle<int> (0, labelTop, jackWidth, labelHeight);
        if (isOutput && ! panel.hideNames)
        {
            g.setColour (OmegaLookAndFeel::ink (*this));
            g.fillRect (textArea.toFloat().reduced (1.0f, 1.0f));
        }
        g.setColour (isOutput ? OmegaLookAndFeel::paper (*this) : OmegaLookAndFeel::ink (*this));
        g.setFont (panelFont (10.0f));
        if (! panel.hideNames)
            g.drawFittedText (def.label, textArea, juce::Justification::centred, 1, 0.65f);

        if (panel.roundJacks)
            art::roundJack (g, c);
        else if (! panel.jacksInFace)
            art::jack (g, c, nut());

        if (railTag.isNotEmpty())
        {
            g.setColour (colour::accent);
            g.setFont (panelFont (9.0f));
            g.drawText (railTag, juce::Rectangle<int> (0, (int) c.y - 6, jackWidth, 12), juce::Justification::centred, false);
        }
    }

    bool takesMouse() const { return grabbable || lockedReason.isNotEmpty(); }
    bool hitTest (int x, int y) override
    {
        // Where jacks stand close together, as pins do, each has what is nearest to it.
        return takesMouse() && juce::Point<float> ((float) x, (float) y).getDistanceFrom ({ (float) jackWidth * 0.5f, (float) jackCentreY }) < jackRadius + 6.0f
            && panel.isNearest (*this, getPosition() + juce::Point<int> (x, y));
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
    }

    for (int lead = 0; lead < model.numLeads(); ++lead)
        ropes.push_back (std::make_unique<Rope>());
    for (int lead = 0; lead < model.numLeads(); ++lead)
        cableChanged (lead);
}

void PatchPanel::connectModel()
{
    // Once, from the constructor: a callback must never be replaced while it runs.
    model.onChoiceChanged = [this] (int lead) { cableChanged (lead); };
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

void PatchPanel::jacksMoved (juce::Point<float> delta, std::function<bool (int lead)> carried)
{
    if (carried && delta != juce::Point<float>())
        for (int i = 0; i < model.numLeads(); ++i)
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


void PatchPanel::cableChanged (int lead)
{
    const int input = model.inputOf (lead);
    auto& view = *inputViews[(size_t) input];
    view.railTag = {};
    for (int l = input; l < model.numLeads(); l += model.numInputs())
        if (const int choice = choiceOf (l); choice == CableModel::zeroVolts || choice == CableModel::fiveVolts)
            view.railTag = choice == CableModel::zeroVolts ? "0 V" : "+5 V";
    view.repaint();

    if (isPatched (lead) && view.getWidth() > 0)
        ropes[(size_t) lead]->start (farEndPosition (lead) + juce::Point<float> (0.0f, 4.0f), nearEndPosition (lead));
    wake();
}

// ---------------------------------------------------------------- Cables and stack links

std::vector<int> PatchPanel::leadsIn (int input) const
{
    std::vector<int> leads;
    for (int lead = input; lead < model.numLeads(); lead += model.numInputs())
        if (isPatched (lead))
            leads.push_back (lead);
    return leads;
}

int PatchPanel::freeLead (int input) const
{
    // The place tied to a rail first (a cable replaces the rail), then the first empty one.
    int empty = -1;
    for (int lead = input; lead < model.numLeads(); lead += model.numInputs())
    {
        const int choice = choiceOf (lead);
        if (choice == CableModel::zeroVolts || choice == CableModel::fiveVolts)
            return lead;
        if (choice == CableModel::normalled && empty < 0)
            empty = lead;
    }
    return empty;
}

juce::String PatchPanel::whyNotInto (int input, int choice, int moving) const
{
    for (int lead : leadsIn (input))
        if (lead != moving && choiceOf (lead) == choice)
            return outputLabel (sourceOutput (lead), model.bayOfInput (input)) + " is already in " + inputLabel (input, model.bayOfInput (input));
    if (freeLead (input) < 0 && (moving < 0 || model.inputOf (moving) != input))
        return inputLabel (input, model.bayOfInput (input)) + " is full: it takes " + juce::String (PatchBay::leadsPerInput) + " cables";
    return {};
}

int PatchPanel::sourceOutput (int lead) const
{
    const int output = choiceOf (lead) - firstOutputChoice;
    if (output < 0 || output >= (int) outputViews.size() || outputViews[(size_t) output] == nullptr)
        return -1;
    return output;
}

bool PatchPanel::isPatched (int lead) const { return sourceOutput (lead) >= 0; }

int PatchPanel::linkOf (int lead) const
{
    const int on = model.link (lead);
    return juce::isPositiveAndBelow (on, model.numLeads()) ? on : -1;
}

bool PatchPanel::wouldLoop (int lead, int onLead) const
{
    // Follow the links from onLead: reaching lead again means a cable stacked, through others, on itself.
    int at = onLead;
    for (int steps = 0; at >= 0 && steps <= model.numLeads(); ++steps)
    {
        if (at == lead)
            return true;
        at = linkOf (at);
    }
    return at >= 0; // a chain longer than the jacks is a loop elsewhere
}

int PatchPanel::stackedOn (int lead) const
{
    // A link holds while both ends carry a cable from the same output and the chain has no loop. A link
    // made stale by automation, a preset or the host is ignored (drawn from the output), not cleared.
    const int on = linkOf (lead);
    if (on < 0 || on == lead || ! isPatched (lead) || ! isPatched (on) || choiceOf (on) != choiceOf (lead))
        return -1;
    return wouldLoop (lead, on) ? -1 : on;
}

void PatchPanel::clearLinksOnto (int lead)
{
    for (int m = 0; m < model.numLeads(); ++m)
        if (m != lead && linkOf (m) == lead)
        {
            model.setLink (m, -1);
            makeNewest (m); // re-drawn from its output, at the top of that stack
        }
}

void PatchPanel::makeNewest (int lead)
{
    // One counter across every jack the model holds, so a stack mixing cables from different stores
    // still sorts.
    int newest = 0;
    for (int m = 0; m < model.numLeads(); ++m)
        newest = std::max (newest, cableOrder (m));
    model.setOrder (lead, newest + 1);
}

void PatchPanel::unplug (int lead)
{
    clearLinksOnto (lead);
    model.setChoice (lead, CableModel::normalled);
    model.setLink (lead, -1);
}

void PatchPanel::patchNew (int lead, int choice, int onLead)
{
    // A new cable in this place of its input; it may hold a rail, or an old cable's look.
    // The source first, then the look: where a model keeps a cable's look can depend on its source.
    clearLinksOnto (lead);
    model.setChoice (lead, choice);
    model.setLink (lead, onLead);
    resetCableColour (lead);
    makeNewest (lead);
}

// ---------------------------------------------------------------- Stacks

std::vector<int> PatchPanel::patchedLeads() const
{
    std::vector<int> leads;
    for (int lead = 0; lead < model.numLeads(); ++lead)
        if (isPatched (lead))
            leads.push_back (lead);
    return leads;
}

std::vector<PatchPanel::Plug> PatchPanel::stackOf (const JackView& jack) const
{
    if (frame.has_value())
        return (jack.isOutput ? frame->outputs : frame->inputs)[(size_t) jack.index];
    return stackOf (jack, patchedLeads());
}

std::vector<PatchPanel::Plug> PatchPanel::stackOf (const JackView& jack, const std::vector<int>& patched) const
{
    std::vector<int> nearEnds, farEnds;
    for (int m : patched)
    {
        if (jack.isOutput ? sourceOutput (m) != jack.index : false)
            continue;
        const int on = stackedOn (m);
        if (jack.isOutput ? on < 0 : on >= 0 && model.inputOf (on) == jack.index)
            farEnds.push_back (m);
        if (! jack.isOutput && model.inputOf (m) == jack.index)
            nearEnds.push_back (m);
    }

    // An input's own cables are at the bottom, in the order they went in, then the ones stacked on them.
    std::vector<Plug> stack;
    for (auto* ends : { &nearEnds, &farEnds })
    {
        std::sort (ends->begin(), ends->end(), [this] (int a, int b) { return cableOrder (a) < cableOrder (b); });
        for (int m : *ends)
            stack.push_back ({ m, ends == &farEnds });
    }
    return stack;
}

PatchPanel::FrameStacks PatchPanel::allStacks() const
{
    // As stackOf, for every jack in one pass over the cables.
    FrameStacks all;
    all.leads = patchedLeads();
    all.outputs.resize (outputViews.size());
    all.inputs.resize (inputViews.size());
    auto byOrder = all.leads;
    std::vector<int> orders ((size_t) model.numLeads());
    for (int m : byOrder)
        orders[(size_t) m] = cableOrder (m);
    std::sort (byOrder.begin(), byOrder.end(), [&orders] (int a, int b) { return orders[(size_t) a] < orders[(size_t) b]; });
    for (int m : byOrder)
        all.inputs[(size_t) model.inputOf (m)].push_back ({ m, false });
    for (int m : byOrder)
    {
        const int on = stackedOn (m);
        (on < 0 ? all.outputs[(size_t) sourceOutput (m)] : all.inputs[(size_t) model.inputOf (on)]).push_back ({ m, true });
    }
    return all;
}

juce::Point<float> PatchPanel::plugPosition (juce::Point<float> centre, int level) const
{
    const auto steps = (float) std::min (level, size::plugStackMaxSteps);
    return centre + juce::Point<float> (size::plugStackDx * steps, size::plugStackDy * steps);
}

juce::Point<float> PatchPanel::endPosition (const JackView& jack, Plug end) const
{
    const auto stack = stackOf (jack);
    for (size_t level = 0; level < stack.size(); ++level)
        if (stack[level].cable == end.cable && stack[level].farEnd == end.farEnd)
            return plugPosition (toFloat (jack.centreInPanel()), (int) level);
    return toFloat (jack.centreInPanel());
}

juce::Point<float> PatchPanel::farEndPosition (int lead) const
{
    const int on = stackedOn (lead);
    return endPosition (on >= 0 ? *inputViews[(size_t) model.inputOf (on)] : *outputViews[(size_t) sourceOutput (lead)], { lead, true });
}

juce::Point<float> PatchPanel::nearEndPosition (int lead) const { return endPosition (*inputViews[(size_t) model.inputOf (lead)], { lead, false }); }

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

int PatchPanel::leadUnder (const JackView& jack, juce::Point<float> p) const
{
    // The input's own cable a new one is stacked on here: the one under the pointer, or the one the
    // plug under the pointer is itself stacked on.
    const auto top = plugUnder (jack, p);
    return top.cable >= 0 && top.farEnd ? stackedOn (top.cable) : top.cable;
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
        case Drag::liftFar:       return nearEndPosition (dragCable);
        case Drag::none:          break;
    }
    return plug;
}

void PatchPanel::timerCallback()
{
    bool anyMoving = drag != Drag::none;
    frame = allStacks();

    for (int i : frame->leads)
    {
        if ((drag != Drag::none && i == dragCable && (drag == Drag::liftNear || drag == Drag::liftFar)))
            continue;
        ropes[(size_t) i]->step (farEndPosition (i), nearEndPosition (i));
        anyMoving = anyMoving || ropes[(size_t) i]->isMoving();
    }

    if (drag != Drag::none)
        dragRope.step (dragAnchor(), plug);
    frame.reset();

    repaint();
    if (! anyMoving)
        stopTimer();
}

void PatchPanel::paintOverChildren (juce::Graphics& g)
{
    if (jacksOnly)
        return; // another layer draws the cables

    // A rubber lead: strokes one inside another, each nearer the light (up and left) and lighter than
    // the last, which round it off, and a thin shine along the top.
    const auto drawTube = [&g] (const juce::Path& path, float width, juce::Colour c)
    {
        constexpr int layers = 6;
        const auto layer = [&g, &path] (float w, float towardsLight, juce::Colour ink)
        {
            g.setColour (ink);
            g.strokePath (path, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                          juce::AffineTransform::translation (-0.4f * towardsLight, -0.92f * towardsLight));
        };
        const auto dark = c.darker (strength::cableEdgeShade), light = c.brighter (strength::cableLift);
        for (int i = 0; i < layers; ++i)
        {
            const float t = (float) i / (float) (layers - 1);
            const auto ink = t < 0.5f ? dark.interpolatedWith (c, t * 2.0f) : c.interpolatedWith (light, t * 2.0f - 1.0f);
            layer (width * (1.0f - 0.78f * t), width * 0.24f * t, ink);
        }
        layer (width * 0.1f, width * 0.27f, juce::Colours::white.withAlpha (strength::cableShine));
    };

    // A patch lead: a smooth curve through the rope's points, its soft shadow on the panel, and at each
    // end the thicker sleeve of the plug's boot.
    const auto drawRope = [&g, &drawTube] (const Rope& rope, juce::Colour c, bool ghost)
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

        if (ghost)
            g.beginTransparencyLayer (strength::cableGhost);

        g.setColour (juce::Colours::black.withAlpha (strength::cableShadow));
        for (const float spread : { 1.0f, 0.66f, 0.33f, 0.0f })
            g.strokePath (path, juce::PathStrokeType (size::cableWidth + size::cableShadowSpread * spread - 1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                          juce::AffineTransform::translation (size::cableShadowDx, size::cableShadowDy));
        drawTube (path, size::cableWidth, c);

        const auto boot = [&] (bool fromStart)
        {
            // Towards the first point at least a boot's length from the end.
            const auto end = fromStart ? pts.front() : pts.back();
            auto towards = fromStart ? pts.back() : pts.front();
            for (size_t k = 1; k < pts.size(); ++k)
            {
                const auto q = fromStart ? pts[k] : pts[pts.size() - 1 - k];
                if (q.getDistanceFrom (end) >= size::cableBootLength)
                {
                    towards = q;
                    break;
                }
            }
            const auto d = towards - end;
            const float length = d.getDistanceFromOrigin();
            if (length < 0.5f)
                return;
            juce::Path sleeve;
            sleeve.startNewSubPath (end);
            sleeve.lineTo (end + d * (juce::jmin (size::cableBootLength, length) / length));
            drawTube (sleeve, size::cableWidth + size::cableBootWidth, c.darker (strength::cableBootShade));
        };
        boot (true);
        boot (false);

        if (ghost)
            g.endTransparencyLayer();
    };

    const bool lifting = drag == Drag::liftNear || drag == Drag::liftFar;
    const auto lifted = [&] (int cable) { return lifting && cable == dragCable; };

    frame = allStacks();
    for (int i : frame->leads)
        if (! lifted (i))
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
                    art::plug (g, plugPosition (centre, (int) level), cableColour (p.cable));
            }
        }
    frame.reset();

    if (drag != Drag::none)
    {
        // A lifted cable keeps its colour; a new one is the default until it is given another.
        const auto c = lifting ? cableColour (dragCable) : colour::cableDefault;
        drawRope (dragRope, c, true);
        art::plug (g, dragRope.points().front(), c);
        art::plug (g, plug, c);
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

bool PatchPanel::isNearest (const JackView& jack, juce::Point<int> p) const
{
    const auto away = [p] (const JackView& v) { return v.centreInPanel().getDistanceSquaredFrom (p); };
    for (const auto* views : { &outputViews, &inputViews })
        for (const auto& v : *views)
            if (v != nullptr && v.get() != &jack && v->takesMouse() && away (*v) < away (jack))
                return false;
    return true;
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
        feeds.add (inputLabel (model.inputOf (p.cable), here));
    if (feeds.isEmpty())
        return outputLabel (output, here) + " (output): drag to an input to patch";
    return outputLabel (output, here) + " (output): feeds " + feeds.joinIntoString (", ")
           + ". Drag for another cable, Ctrl-drag a plug to move it, right-click for the list";
}

juce::String PatchPanel::describeInput (int input) const
{
    const int here = model.bayOfInput (input);
    const auto name = inputLabel (input, here);
    const auto leads = leadsIn (input);
    if (leads.empty())
    {
        const auto& tag = inputViews[(size_t) input]->railTag;
        if (tag.isNotEmpty())
            return name + " (input): tied to " + tag;
        if (model.describeUnpatched (input).isNotEmpty())
            return model.describeUnpatched (input);
        return name + " (input): normalled, nothing plugged in. Click to choose a source, or drag a cable here";
    }

    juce::StringArray sources;
    for (int lead : leads)
        sources.add (outputLabel (sourceOutput (lead), here));
    auto text = name + " (input): patched from " + sources.joinIntoString (" + ") + (leads.size() > 1 ? " (added together)" : "")
                + ". Drag a plug to move it, Ctrl-drag to take " + (leads.size() > 1 ? juce::String ("its signal") : sources[0])
                + " on to another input, right-click for colour or unplug";
    juce::StringArray stacked;
    for (const auto& p : stackOf (*inputViews[(size_t) input]))
        if (p.farEnd)
            stacked.add (inputLabel (model.inputOf (p.cable), here));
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
            const int own = drag == Drag::newFromInput ? dragFrom->index : model.inputOf (dragCable);
            if (! target->isOutput && target->index != own && leadsIn (target->index).empty())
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
    const auto plan = planDrop (target, at);
    if (plan.refusal.isNotEmpty())
        return plan.refusal;
    const bool lifting = drag == Drag::liftNear || drag == Drag::liftFar;
    if (target == nullptr)
        return lifting ? "Drop to unplug" : "";
    if (plan.lead < 0)
        return lifting ? "Drop to put the plug back" : "";

    // Named as seen from the jack the drag started on.
    const int here = dragFrom == nullptr ? -1
                     : dragFrom->isOutput ? model.bayOfOutput (dragFrom->index) : model.bayOfInput (dragFrom->index);
    const int input = model.inputOf (plan.lead);
    const auto source = outputLabel (plan.choice - firstOutputChoice, here);
    if (plan.onLead >= 0 && ! target->isOutput && target->index == model.inputOf (plan.onLead))
        return "Drop to stack on " + inputLabel (target->index, here) + " (reads " + source + ")";

    juce::StringArray others;
    for (int lead : leadsIn (input))
        if (! (lifting && lead == dragCable))
            others.add (outputLabel (sourceOutput (lead), here));
    if (others.isEmpty())
        return "Drop to patch " + source + " into " + inputLabel (input, here);
    return "Drop to add " + source + " to " + others.joinIntoString (" + ") + " in " + inputLabel (input, here);
}

// What letting go over a jack would do: the place the cable goes in, what it reads and what it is
// stacked on; or why it can't; or nothing (lead -1).
PatchPanel::Plan PatchPanel::planDrop (const JackView* target, juce::Point<int> at) const
{
    Plan plan;
    if (target == nullptr)
        return plan;
    const int onto = target->isOutput ? -1 : leadUnder (*target, toFloat (at)); // the cable there to stack on

    // A cable going into an input: one of its places must be free.
    const auto into = [&] (int input, int choice, int onLead, int moving)
    {
        plan.refusal = whyNotInto (input, choice, moving);
        if (plan.refusal.isEmpty())
            plan = { freeLead (input), choice, onLead, {} };
    };
    switch (drag)
    {
        case Drag::newFromOutput:
            if (! target->isOutput)
                into (target->index, firstOutputChoice + dragFrom->index, -1, -1);
            break;
        case Drag::newFromInput:
            if (target->isOutput)
                into (dragFrom->index, firstOutputChoice + target->index, -1, -1);
            else if (target->index != dragFrom->index && onto >= 0)
                into (dragFrom->index, choiceOf (onto), onto, -1);
            break;
        case Drag::newStacked:
            if (! target->isOutput && target->index != model.inputOf (dragCable))
                into (target->index, choiceOf (dragCable), dragCable, -1);
            break;
        case Drag::liftNear:
            if (! target->isOutput && target->index != model.inputOf (dragCable))
                into (target->index, choiceOf (dragCable), stackedOn (dragCable), dragCable);
            break;
        case Drag::liftFar:
        {
            // It stays in its place and reads something else.
            const int own = model.inputOf (dragCable);
            const int choice = target->isOutput ? firstOutputChoice + target->index : onto >= 0 && target->index != own ? choiceOf (onto) : -1;
            if (choice < 0)
                break;
            plan.refusal = whyNotInto (own, choice, dragCable);
            if (plan.refusal.isEmpty())
                plan = { dragCable, choice, target->isOutput ? -1 : onto, {} };
            break;
        }
        case Drag::none:
            break;
    }
    // Only a cable already in its place can have others on it: a link left over to an empty place counts for nothing.
    if (plan.lead >= 0 && plan.onLead >= 0 && isPatched (plan.lead) && wouldLoop (plan.lead, plan.onLead))
        plan = { -1, 0, -1, "Can't stack a cable on itself" };
    return plan;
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

juce::Colour PatchPanel::cableColour (int lead) const
{
    return model.colour (lead).value_or (colour::cableDefault);
}

void PatchPanel::showSourceMenu (int input)
{
    const int here = model.bayOfInput (input);
    juce::PopupMenu menu;
    const auto rail = inputViews[(size_t) input]->railTag;
    std::vector<int> current; // every output patched to it
    for (int lead : leadsIn (input))
        current.push_back (sourceOutput (lead));
    const auto reads = [&current] (int output) { return std::find (current.begin(), current.end(), output) != current.end(); };
    menu.addSectionHeader (inputLabel (input, here) + " reads from (up to " + juce::String (PatchBay::leadsPerInput) + ", added together)");
    menu.addItem (1, "Normalled (no cable)", true, current.empty() && rail.isEmpty());
    menu.addItem (2, "0 V", true, rail == "0 V");
    menu.addItem (3, "+5 V", true, rail == "+5 V");
    menu.addSeparator();

    // This jack's own bay first, then one submenu for each other bay, in bay order.
    std::vector<int> otherBays;
    for (int o = 0; o < model.numOutputs(); ++o)
    {
        if (model.output (o).hidden)
            continue;
        const int bay = model.bayOfOutput (o);
        if (bay == here)
            menu.addItem (100 + o, model.output (o).label, true, reads (o));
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
                const bool isCurrent = reads (o);
                ticked = ticked || isCurrent;
                sub.addItem (100 + o, model.output (o).label, true, isCurrent);
            }
        menu.addSubMenu (model.bayName (bay), sub, true, nullptr, ticked);
    }

    juce::Component::SafePointer<PatchPanel> safe (this); // the window can close while the menu is open
    menu.showMenuAsync (juce::PopupMenu::Options(), [this, safe, input] (int result)
    {
        if (safe == nullptr || result == 0)
            return;
        if (result < 100)
        {
            // No cable, or a rail: everything in the input comes out.
            for (int lead = input; lead < model.numLeads(); lead += model.numInputs())
                if (choiceOf (lead) != CableModel::normalled)
                    unplug (lead);
            if (result > 1)
                model.setChoice (input, result - 1);
            return;
        }
        // An output: ticked, its cable comes out; else a cable from it goes in with the others.
        const int choice = firstOutputChoice + (result - 100);
        for (int lead : leadsIn (input))
            if (choiceOf (lead) == choice)
            {
                unplug (lead);
                return;
            }
        if (const auto refused = whyNotInto (input, choice, -1); refused.isNotEmpty())
            status.show (refused);
        else
            patchNew (freeLead (input), choice, -1);
    });
}

void PatchPanel::addColourMenu (juce::PopupMenu& menu, int lead, int firstId) const
{
    juce::PopupMenu colours;
    const auto current = cableColour (lead);
    const bool cabled = isPatched (lead);
    for (int i = 0; i < (int) std::size (swatches); ++i)
        colours.addColouredItem (firstId + i, swatches[i].name, juce::Colour (swatches[i].argb), cabled,
                                 current == juce::Colour (swatches[i].argb));
    menu.addSubMenu ("Cable colour", colours, cabled);
}

void PatchPanel::showCableMenu (int input)
{
    const int here = model.bayOfInput (input);
    const auto leads = leadsIn (input);
    juce::PopupMenu menu;
    menu.addSectionHeader (inputLabel (input, here));
    if (leads.size() > 1)
        addCableMenus (menu, leads, [this, here] (int lead) { return outputLabel (sourceOutput (lead), here); });
    else
    {
        const int only = leads.empty() ? input : leads.front();
        menu.addItem (1, "Unplug", ! leads.empty() || inputViews[(size_t) input]->railTag.isNotEmpty());
        addColourMenu (menu, only, 1000 + 10);
    }
    menu.addSeparator();
    menu.addItem (2, "Choose sources...");

    juce::Component::SafePointer<PatchPanel> safe (this); // the window can close while the menu is open
    menu.showMenuAsync (juce::PopupMenu::Options(), [this, safe, input, leads] (int result)
    {
        if (safe == nullptr)
            return;
        if (result == 1 && leads.empty())
            for (int lead = input; lead < model.numLeads(); lead += model.numInputs())
                unplug (lead); // a rail
        else if (result == 2)
            showSourceMenu (input);
        else
            cableMenuChosen (leads, result);
    });
}

void PatchPanel::showOutputMenu (int output)
{
    std::vector<int> fed;
    for (int m : patchedLeads())
        if (sourceOutput (m) == output)
            fed.push_back (m); // stacked ones too: they read this output
    if (fed.empty())
        return;

    juce::PopupMenu menu;
    const int here = model.bayOfOutput (output);
    menu.addSectionHeader (outputLabel (output, here) + " feeds");
    addCableMenus (menu, fed, [this, here] (int lead) { return inputLabel (model.inputOf (lead), here); });
    juce::Component::SafePointer<PatchPanel> safe (this); // the window can close while the menu is open
    menu.showMenuAsync (juce::PopupMenu::Options(), [safe, fed] (int result)
    {
        if (safe != nullptr)
            safe->cableMenuChosen (fed, result);
    });
}

// One submenu a cable. Ids: 1000 * (row + 1) + 1 unplugs a cable, + 10.. its colours; 1 unplugs them all.
void PatchPanel::addCableMenus (juce::PopupMenu& menu, const std::vector<int>& leads, const std::function<juce::String (int lead)>& name) const
{
    for (size_t row = 0; row < leads.size(); ++row)
    {
        juce::PopupMenu cable;
        const int base = 1000 * ((int) row + 1);
        cable.addItem (base + 1, "Unplug");
        addColourMenu (cable, leads[row], base + 10);
        menu.addSubMenu (name (leads[row]), cable);
    }
    menu.addSeparator();
    menu.addItem (1, "Unplug all");
}

void PatchPanel::cableMenuChosen (const std::vector<int>& leads, int result)
{
    if (result == 1)
    {
        for (int lead : leads)
            unplug (lead);
        return;
    }
    const int row = result / 1000 - 1, item = result % 1000;
    if (row < 0 || row >= (int) leads.size())
        return;
    if (item == 1)
        unplug (leads[(size_t) row]);
    else if (item >= 10 && item < 10 + (int) std::size (swatches))
        setCableColour (leads[(size_t) row], juce::Colour (swatches[item - 10].argb));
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
        else if (! hasPlug)
            drag = Drag::newFromInput;
        else if (pressedWithCommand)
        {
            drag = Drag::newStacked;
            dragCable = pressedPlug.farEnd ? stackedOn (pressedPlug.cable) : pressedPlug.cable;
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
    const auto plan = planDrop (target, at);
    if (plan.refusal.isNotEmpty())
    {
        status.show (plan.refusal);
        return;
    }
    const bool lifting = drag == Drag::liftNear || drag == Drag::liftFar;
    if (plan.lead < 0)
    {
        if (target == nullptr && lifting) // let go away from every jack
        {
            unplug (dragCable);
            status.show ("Cable unplugged");
        }
        return; // else a new cable just goes, and a lifted one goes back where it was
    }

    const int lead = plan.lead;
    if (! lifting)
        patchNew (lead, plan.choice, plan.onLead);
    else if (drag == Drag::liftFar)
    {
        if (plan.choice != choiceOf (lead))
            clearLinksOnto (lead);
        model.setChoice (lead, plan.choice);
        model.setLink (lead, plan.onLead);
        makeNewest (lead);
    }
    else
    {
        // The cable moves to its new place with its colour, its far end and the cables stacked on it.
        const int from = dragCable;
        const auto colour = cableColour (from);
        std::vector<int> riders;
        for (int m : patchedLeads())
            if (stackedOn (m) == from)
                riders.push_back (m);
        clearLinksOnto (lead);
        model.setChoice (lead, plan.choice);
        for (int m : riders)
            model.setLink (m, lead);
        model.setLink (lead, plan.onLead);
        setCableColour (lead, colour);
        makeNewest (lead);
        model.setChoice (from, CableModel::normalled);
        model.setLink (from, -1);
    }

    // The rope of the cable that landed keeps swinging from where the loose plug was let go.
    if (isPatched (lead))
        ropes[(size_t) lead]->start (farEndPosition (lead), plug);
}
} // namespace omega::ui
