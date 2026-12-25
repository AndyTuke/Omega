#pragma once

#include "Modulation/RackCables.h"

#include <UI/CableModel.h>
#include <UI/ParameterCableModel.h>

#include <array>
#include <memory>
#include <vector>

namespace omega::rack
{
class RackProcessor;

// Every jack in the rack as one CableModel, for the rack window's one cable layer
// (docs/design-plugin-family.md, "Cable layer"). Bay n is slot n's instrument; bay rackJacks is the
// rack's own OUT 1 to 8.
//
// A cable with both ends in one slot is that instrument's own cable parameter, kept by a
// ParameterCableModel for the slot exactly as the instrument's own window keeps it. A cable between
// slots, or into an OUT jack, is in the rack's cable list. A same-slot cable stacked on another
// slot's input keeps its link in the rack (an instrument's state never names another slot's jack).
// A cable's colour follows it when it moves from one store to the other. Message thread only.
class RackCableModel : public omega::ui::CableModel,
                       private juce::AsyncUpdater
{
public:
    explicit RackCableModel (RackProcessor&);
    ~RackCableModel() override;

    // After the rack's contents changed: if a slot's instrument changed, every jack is renumbered
    // (onJacksChanged); otherwise each input whose cable changed is announced. The window calls this
    // first when the rack changes, so the jacks are new before it places them.
    void refresh();

    int numInputs() const override { return (int) inputs.size(); }
    int numOutputs() const override { return (int) outputs.size(); }
    const omega::JackDef& input (int i) const override { return inputs[(size_t) i].def; }
    const omega::JackDef& output (int o) const override { return outputs[(size_t) o].def; }
    int bayOfInput (int i) const override { return inputs[(size_t) i].slot; }
    int bayOfOutput (int o) const override { return outputs[(size_t) o].slot; }
    juce::String bayName (int bay) const override;
    juce::String describeUnpatched (int input) const override;

    int choice (int lead) const override;
    void setChoice (int lead, int choice) override;
    int link (int lead) const override;
    void setLink (int lead, int onLead) override;
    int order (int lead) const override;
    void setOrder (int lead, int order) override;
    std::optional<juce::Colour> colour (int lead) const override;
    void setColour (int lead, std::optional<juce::Colour>) override;

    // A jack's flat number from its slot and its number in that slot's own patch bay; -1 if none.
    int flatInput (int slot, int local) const;
    int flatOutput (int slot, int local) const;

private:
    struct Jack { int slot; int local; omega::JackDef def; };

    void rebuild();
    void notifyIfChanged (int lead);
    void handleAsyncUpdate() override;
    int findOutput (int slot, const juce::String& id) const;
    // A lead's place in its own slot: the slot's own model numbers its leads the same way, in fewer inputs.
    int localLead (int lead) const { return inputs[(size_t) inputOf (lead)].local + lead / numInputs() * inputCount[(size_t) inputs[(size_t) inputOf (lead)].slot]; }
    int flatLead (int slot, int local) const;
    int slotOf (int lead) const { return inputs[(size_t) inputOf (lead)].slot; }
    juce::String leadId (int lead) const;
    int findLead (int slot, const juce::String& leadId) const;
    bool isCrossSlot (int lead) const; // its cable is in the rack's list
    omega::ui::ParameterCableModel* slotModel (int lead) const;
    std::optional<RackCable> rackCable (int lead) const; // a copy: the rack's list may change under us
    void writeLook (int lead, std::optional<juce::Colour>, int linkTo, int order);

    RackProcessor& rack;
    std::vector<Jack> inputs, outputs;
    std::array<int, numSlots + 1> inputBase {}, outputBase {}, inputCount {}, outputCount {};
    std::array<std::unique_ptr<omega::ui::ParameterCableModel>, numSlots> slotModels;
    std::array<const void*, numSlots> builtFor {}; // the instrument each slot's jacks were built for
    std::vector<int> lastChoice;                   // each lead's choice as last announced
    std::vector<char> choicePending;               // leads a slot model reported, to check in handleAsyncUpdate
};
} // namespace omega::rack
