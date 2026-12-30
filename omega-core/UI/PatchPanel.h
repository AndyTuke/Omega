#pragma once

#include "UI/CableModel.h"
#include "UI/PanelControls.h"

#include <Modulation/PatchBay.h>

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <memory>
#include <optional>
#include <vector>

namespace omega
{
class ProcessorBase;
}

namespace omega::ui
{
// A hanging cable: a chain of points pulled down by gravity, held at both ends. Verlet integration,
// so it swings and settles like a real lead when a plug moves or is dropped.
class Rope
{
public:
    static constexpr int numPoints = 18;

    void start (juce::Point<float> from, juce::Point<float> to);
    // Moves the ends (pinned) and advances the physics one frame.
    void step (juce::Point<float> from, juce::Point<float> to);
    bool isMoving() const noexcept { return movement > 0.03f; }
    // Carries the whole rope along (both its ends moved by the same amount), so it does not swing.
    void shift (juce::Point<float> delta);
    const std::array<juce::Point<float>, numPoints>& points() const noexcept { return pos; }

private:
    std::array<juce::Point<float>, numPoints> pos, previous;
    float movement = 1.0f;
};

// The patch area of a panel: a jack for every input and output of a CableModel, and the cables between.
// Drag from an output to an input (or back) and a cable hangs between them; drag a cabled input's plug
// to move or drop it; Ctrl-drag a cabled input to stack a new cable on its plug, taking the same signal
// on to another input; Ctrl-drag an output's plug to move that cable's far end. Several plugs on one
// jack fan out as a stack, so each can be grabbed. Click an input for a list of sources; right-click a
// jack for its cables. Several cables in one input add together (PatchBay). Rules: docs/design-ui-family.md, "Patch cables".
//
// Where the cables are kept is the model's business (docs/design-plugin-family.md, "Cable layer"): an
// instrument's panel keeps them as its own cable parameters (ParameterCableModel); Omega Rack's one
// cable layer spans every panel in the rack. A stack link is only drawing: the stacked cable still
// reads its own source.
class PatchPanel : public juce::Component, private juce::Timer
{
public:
    // An instrument's own cables: each input's parameter is `<cableIdPrefix><id>` in the state.
    PatchPanel (omega::ProcessorBase&, const PatchBay& jackLayout, const juce::String& cableIdPrefix,
                StatusBar&);
    // Cables kept by another model, which must outlive the panel.
    PatchPanel (CableModel&, StatusBar&);
    ~PatchPanel() override;

    // Where a jack's centre sits, in this component's coordinates (flat numbers, as the model gives
    // them). Call for every jack, then resized().
    void placeOutput (int output, juce::Point<int> centre);
    void placeInput (int input, juce::Point<int> centre);
    juce::Point<int> outputCentre (int output) const; // as placed; (0, 0) for a hidden output
    juce::Point<int> inputCentre (int input) const;

    // Jacks only: the jacks are drawn but no cable, and the mouse goes through to what is under the
    // panel (an instrument panel inside Omega Rack, whose cables the rack's layer draws).
    void setJacksOnly (bool);
    // Plain black jacks with no names over them (the panel prints its own).
    void setRoundJacks() { roundJacks = hideNames = true; repaint(); }
    // The panel's face shows the jacks itself: they only take the mouse and the plugs.
    void setJacksInFace() { jacksInFace = hideNames = true; repaint(); }
    // The same metal jacks, but the panel prints their names itself.
    void setNamesHidden() { hideNames = true; repaint(); }
    // Cables only: the jacks take the mouse but are not drawn (the rack's layer, over panels that draw
    // their own jacks).
    void setCablesOnly (bool);
    // A jack that cannot be grabbed (its panel is folded away, or scrolled out of view); its plugs are
    // still drawn. With a reason, the jack still shows it when the pointer is over it.
    void setInputGrabbable (int input, bool, const juce::String& reasonIfNot = {});
    void setOutputGrabbable (int output, bool, const juce::String& reasonIfNot = {});

    // A cable is being dragged: where the loose plug is (this panel's coordinates), and when the drag
    // ends. The rack scrolls when the plug nears an edge.
    std::function<void (juce::Point<int>)> onDragMoved;
    std::function<void()> onDragEnded;

    // The model's jacks changed and every jack was rebuilt, unplaced: place them all again.
    std::function<void()> onJacksRebuilt;

    // The jacks were placed again (the window scrolled, or a panel moved): the cables follow. The
    // ropes of leads for which carried() is true moved with both their ends, by delta, and are
    // carried along unchanged instead of swinging.
    void jacksMoved (juce::Point<float> delta = {}, std::function<bool (int lead)> carried = {});

    // Where a cable's rope, and a jack's plugs, may be drawn (this panel's coordinates); the whole
    // panel when not set. The rack cuts off cables whose jacks have scrolled out of view.
    std::function<juce::Rectangle<int> (int lead)> ropeArea;
    std::function<juce::Rectangle<int> (bool isOutput, int index)> plugArea;

    void paintOverChildren (juce::Graphics&) override;
    bool hitTest (int x, int y) override;

private:
    class JackView;
    friend class JackView;

    // One plug in a jack's stack: the cable it belongs to (its lead) and which end it is.
    struct Plug { int cable = -1; bool farEnd = false; };

    // What a drag is doing (see the gesture table in the design doc).
    enum class Drag { none, newFromOutput, newFromInput, newStacked, liftNear, liftFar };

    void buildJacks();
    void connectModel();
    void cancelDrag();

    // --- The cables, by lead (CableModel) ---
    int choiceOf (int lead) const { return model.choice (lead); }
    void cableChanged (int lead);
    bool isPatched (int lead) const;              // a cable from one of the outputs
    int sourceOutput (int lead) const;            // the output it reads, or -1
    int stackedOn (int lead) const;               // the lead its far end sits on, if that link holds; else -1
    int linkOf (int lead) const;                  // the saved link, valid or not; -1 for none
    bool wouldLoop (int lead, int onLead) const;  // stacking lead on onLead would close a loop
    void clearLinksOnto (int lead);               // cables stacked on it go back to their output
    int cableOrder (int lead) const { return model.order (lead); }
    void makeNewest (int lead);
    void unplug (int lead);
    void patchNew (int lead, int choice, int onLead);
    std::vector<int> patchedLeads() const;
    std::vector<int> leadsIn (int input) const;   // the cables in an input
    int freeLead (int input) const;               // a place for another, or -1
    // Why a cable reading this choice can't go in an input, or empty; moving: a lead that leaves its place.
    juce::String whyNotInto (int input, int choice, int moving) const;
    struct Plan { int lead = -1, choice = 0, onLead = -1; juce::String refusal; };
    Plan planDrop (const JackView* target, juce::Point<int> at) const;

    // --- Stacks and where plugs are drawn ---
    std::vector<Plug> stackOf (const JackView&) const;   // bottom first
    std::vector<Plug> stackOf (const JackView&, const std::vector<int>& patched) const;
    // Every jack's stack, worked out once for a frame of animation or a repaint: stackOf reads it while set.
    struct FrameStacks { std::vector<int> leads; std::vector<std::vector<Plug>> outputs, inputs; };
    FrameStacks allStacks() const;
    std::optional<FrameStacks> frame;
    juce::Point<float> plugPosition (juce::Point<float> jackCentre, int level) const;
    juce::Point<float> endPosition (const JackView&, Plug end) const;
    juce::Point<float> farEndPosition (int lead) const;
    juce::Point<float> nearEndPosition (int lead) const;
    juce::Point<float> nextPlugPosition (const JackView&) const; // where a new plug would go on this jack
    Plug plugUnder (const JackView&, juce::Point<float> inPanel) const;
    int leadUnder (const JackView&, juce::Point<float> inPanel) const;

    JackView* jackNear (juce::Point<int>, bool wantOutput) const;
    JackView* anyJackNear (juce::Point<int>) const;
    bool isNearest (const JackView&, juce::Point<int>) const; // of the jacks that take the mouse
    juce::String describeInput (int input) const;
    juce::String describeOutput (int output) const;
    juce::String describeDrop (juce::Point<int>) const;
    // Why the plug being dragged can't go in this jack (an output into an output, an input into an
    // unpatched input), or empty if it can, or if dropping there would do nothing anyway.
    juce::String refusalAt (const JackView* target) const;
    // A jack's name as seen from a jack in bay `seenFrom`: bare in its own bay, else with its bay's name.
    juce::String outputLabel (int output, int seenFrom) const;
    juce::String inputLabel (int input, int seenFrom) const;
    void showSourceMenu (int input);
    void showCableMenu (int input);
    void showOutputMenu (int output);
    void addColourMenu (juce::PopupMenu&, int lead, int firstId) const;
    void addCableMenus (juce::PopupMenu&, const std::vector<int>& leads, const std::function<juce::String (int lead)>& name) const;
    void cableMenuChosen (const std::vector<int>& leads, int result);

    void jackPressed (JackView&, const juce::MouseEvent&);
    void jackDragged (JackView&, const juce::MouseEvent&);
    void jackReleased (JackView&, const juce::MouseEvent&);
    void drop (juce::Point<int>);
    juce::Point<float> dragAnchor() const;
    void timerCallback() override;
    void wake();
    juce::Colour cableColour (int lead) const;
    void setCableColour (int lead, juce::Colour c) { model.setColour (lead, c); }
    void resetCableColour (int lead) { model.setColour (lead, std::nullopt); }

    std::unique_ptr<CableModel> ownedModel; // the instrument's own, when the panel made it
    CableModel& model;
    StatusBar& status;
    bool jacksOnly = false, cablesOnly = false, roundJacks = false, jacksInFace = false, hideNames = false;

    std::vector<std::unique_ptr<JackView>> outputViews, inputViews;
    std::vector<std::unique_ptr<Rope>> ropes; // one per lead; unused while it holds no cable

    // A drag in progress: the jack it started on, what it is doing, the cable it moves (or the lead a
    // new stacked cable starts from), where the loose plug is, and its rope.
    JackView* dragFrom = nullptr;
    Drag drag = Drag::none;
    bool pressedWithCommand = false;
    Plug pressedPlug;
    int dragCable = -1;
    juce::Point<float> plug;
    Rope dragRope;
};
} // namespace omega::ui
