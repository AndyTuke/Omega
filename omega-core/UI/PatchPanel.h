#pragma once

#include "UI/PanelControls.h"

#include <Modulation/PatchBay.h>

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <memory>
#include <vector>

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
    const std::array<juce::Point<float>, numPoints>& points() const noexcept { return pos; }

private:
    std::array<juce::Point<float>, numPoints> pos, previous;
    float movement = 1.0f;
};

// The patch area of a panel: a jack for every input and output of a PatchBay, and the cables between.
// Drag from an output to an input (or back) and a cable hangs between them; drag a cabled input's plug
// to move or drop it; Ctrl-drag a cabled input to stack a new cable on its plug, taking the same signal
// on to another input; Ctrl-drag an output's plug to move that cable's far end. Several plugs on one
// jack fan out as a stack, so each can be grabbed. Click an input for a list of sources; right-click a
// jack for its cables. Rules: docs/design-ui-family.md, "Patch cables".
//
// Every cable is the input's cable parameter, so patching saves, restores and automates, and the audio
// thread reads it exactly as it reads any other parameter. A cable's colour, the input it is stacked on
// and its place in a stack are non-parameter properties of the state tree, saved with the project; a
// stack link is only drawing (the stacked cable still reads its own parameter's source).
class PatchPanel : public juce::Component, private juce::Timer, private juce::ValueTree::Listener
{
public:
    PatchPanel (juce::AudioProcessorValueTreeState&, const PatchBay& jackLayout, const juce::String& cableIdPrefix,
                StatusBar&);
    ~PatchPanel() override;

    // Where a jack's centre sits, in this component's coordinates. Call for every jack, then resized().
    void placeOutput (int output, juce::Point<int> centre);
    void placeInput (int input, juce::Point<int> centre);

    void paintOverChildren (juce::Graphics&) override;
    bool hitTest (int x, int y) override;

private:
    class JackView;
    friend class JackView;

    // One plug in a jack's stack: the cable it belongs to (its input's index) and which end it is.
    struct Plug { int cable = -1; bool farEnd = false; };

    // What a drag is doing (see the gesture table in the design doc).
    enum class Drag { none, newFromOutput, newFromInput, newStacked, liftNear, liftFar };

    // --- The cables ---
    void setCableChoice (int input, int choice);
    void cableChanged (int input);
    bool isPatched (int input) const;              // a cable from one of the outputs
    int sourceOutput (int input) const;            // the output it reads, or -1
    int stackedOn (int input) const;               // the input its far end sits on, if that link holds; else -1
    int linkOf (int input) const;                  // the saved link, valid or not; -1 for none
    void setLink (int input, int onInput);         // -1 clears
    bool wouldLoop (int input, int onInput) const; // stacking input on onInput would close a loop
    void clearLinksOnto (int input);               // cables stacked on it go back to their output
    int cableOrder (int input) const;
    void makeNewest (int input);
    void unplug (int input);
    void patchNew (int input, int choice, int onInput);

    // --- Stacks and where plugs are drawn ---
    std::vector<Plug> stackOf (const JackView&) const;   // bottom first
    juce::Point<float> plugPosition (juce::Point<float> jackCentre, int level) const;
    juce::Point<float> farEndPosition (int input) const;
    juce::Point<float> nextPlugPosition (const JackView&) const; // where a new plug would go on this jack
    Plug plugUnder (const JackView&, juce::Point<float> inPanel) const;

    juce::Point<float> centreOfOutput (int output) const;
    juce::Point<float> centreOfInput (int input) const;
    JackView* jackNear (juce::Point<int>, bool wantOutput) const;
    JackView* anyJackNear (juce::Point<int>) const;
    juce::String describeInput (int input) const;
    juce::String describeOutput (int output) const;
    juce::String describeDrop (juce::Point<int>) const;
    juce::String outputLabel (int output) const;
    juce::String inputLabel (int input) const;
    void showSourceMenu (int input);
    void showCableMenu (int input);
    void showOutputMenu (int output);
    void addColourMenu (juce::PopupMenu&, int input, int firstId) const;

    void jackPressed (JackView&, const juce::MouseEvent&);
    void jackDragged (JackView&, const juce::MouseEvent&);
    void jackReleased (JackView&, const juce::MouseEvent&);
    void drop (juce::Point<int>);
    juce::Point<float> dragAnchor() const;
    void timerCallback() override;
    void wake();
    juce::Colour cableColour (int input) const;
    void setCableColour (int input, juce::Colour);
    void resetCableColour (int input);
    void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier&) override { repaint(); }
    void valueTreeRedirected (juce::ValueTree&) override { repaint(); } // a project or preset was loaded

    juce::AudioProcessorValueTreeState& state;
    const PatchBay layout;
    StatusBar& status;

    std::vector<std::unique_ptr<JackView>> outputViews, inputViews;
    std::vector<juce::RangedAudioParameter*> cableParameters;
    std::vector<std::unique_ptr<juce::ParameterAttachment>> attachments;
    std::vector<int> choices;
    std::vector<std::unique_ptr<Rope>> ropes; // one per input; unused while the input is not cabled to a jack

    // A drag in progress: the jack it started on, what it is doing, the cable it moves (or the input a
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
