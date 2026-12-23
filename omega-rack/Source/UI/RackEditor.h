#pragma once

#include "Plugin/RackProcessor.h"

#include <UI/EditorBase.h>

#include <array>
#include <map>
#include <memory>

namespace omega::rack
{
// A plain, temporary window for stage R2, so the rack engine can be tried before the real rack
// window (stage R3: the instruments' panels stacked, cables drawn across them). One row per slot:
// the instrument (click to choose), its panel in a window of its own, its MIDI channel and its
// mixer channel; below, the cables between instruments, added and removed from menus.
class RackEditor : public omega::EditorBase, private juce::ChangeListener
{
public:
    explicit RackEditor (RackProcessor&);
    ~RackEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Row
    {
        juce::Label name;
        juce::TextButton type, panel, midi;
        juce::Slider level, pan;
        juce::ToggleButton mute { "M" }, solo { "S" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelAttachment, panAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteAttachment, soloAttachment;
    };
    class PanelWindow;

    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    void refresh();
    void chooseInstrument (int slot);
    void chooseMidi (int slot);
    void openPanel (int slot);
    void closePanelsNotInRack();
    void addCable();
    void removeCable();
    juce::String describe (const RackCable&) const;

    RackProcessor& rack;
    std::array<Row, numSlots> rows;
    juce::TextButton addCableButton { "Add cable..." }, removeCableButton { "Remove cable..." };
    juce::TextEditor cableList;
    juce::Slider master;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttachment;
    std::map<omega::SynthProcessor*, std::unique_ptr<PanelWindow>> panels;
};
} // namespace omega::rack
