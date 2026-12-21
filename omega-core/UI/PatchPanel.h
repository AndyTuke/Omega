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
// Drag from any jack to a jack of the other kind and a cable hangs between them; drag a cabled
// input's plug away to move or drop it; click an input for a list of sources; right-click to unplug.
// Each cable has its own colour (red to start with), chosen from the menu on right-click and saved
// with the project. Every cable is the input's cable parameter, so patching saves, restores and automates, and the
// audio thread reads it exactly as it reads any other parameter.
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

    int cableChoice (int input) const;
    void setCableChoice (int input, int choice);
    void cableChanged (int input);
    void sourceChanged();
    juce::Point<float> centreOfOutput (int output) const;
    juce::Point<float> centreOfInput (int input) const;
    JackView* jackNear (juce::Point<int>, bool wantOutput) const;
    juce::String describeInput (int input) const;
    void showSourceMenu (int input);

    void jackPressed (JackView&, const juce::MouseEvent&);
    void jackDragged (JackView&, const juce::MouseEvent&);
    void jackReleased (JackView&, const juce::MouseEvent&);
    void timerCallback() override;
    void wake();
    juce::Colour cableColour (int input) const;
    void setCableColour (int input, juce::Colour);
    void showCableMenu (int input);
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

    // A drag in progress: the jack it started on, where the loose plug is, and its rope.
    JackView* dragFrom = nullptr;
    bool dragging = false;
    bool liftedCable = false;     // the drag picked up an existing cable
    int liftedInput = -1;
    int liftedOutput = -1;
    juce::Point<float> plug;
    Rope dragRope;
};
} // namespace omega::ui
