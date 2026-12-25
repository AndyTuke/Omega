#pragma once

#include <Modulation/PatchBay.h>

#include <juce_graphics/juce_graphics.h>

#include <functional>
#include <optional>

namespace omega::ui
{
// Where a PatchPanel's cables are kept, and the jacks they run between: the editor's side of the
// cables, message thread only (docs/design-plugin-family.md, "Cable layer").
//
// The jacks of one or more patch bays are numbered as one flat list, inputs 0 to numInputs() - 1 and
// outputs 0 to numOutputs() - 1, each in a bay. The numbers are rebuilt whenever a bay comes or goes
// and are never saved: what is saved is each store's own form (string jack ids).
//
// A lead's choice has one encoding everywhere: normalled, the 0 V rail, the +5 V rail, or
// firstOutput + a flat output number.
class CableModel
{
public:
    static constexpr int normalled = 0, zeroVolts = 1, fiveVolts = 2, firstOutput = 3;

    virtual ~CableModel() = default;

    // --- The jacks ---
    virtual int numInputs() const = 0;
    virtual int numOutputs() const = 0;
    virtual const JackDef& input (int) const = 0;
    virtual const JackDef& output (int) const = 0;
    virtual int bayOfInput (int) const = 0;
    virtual int bayOfOutput (int) const = 0;
    // How a jack in this bay is named from another bay ("3 MOTHER-32"); empty when there is one bay.
    virtual juce::String bayName (int) const { return {}; }
    // The whole status text for an input with nothing plugged in, where the store knows what its
    // normalled signal is (the rack's OUT jacks); empty for the panel's own wording.
    virtual juce::String describeUnpatched (int) const { return {}; }

    // --- The cables ---
    // Each place for a cable in an input is a lead, numbered as PatchBay numbers them: leads 0 to
    // numInputs() - 1 are the inputs' first places, the next numInputs() their second, and so on.
    int numLeads() const { return numInputs() * PatchBay::leadsPerInput; }
    int inputOf (int lead) const { return lead % numInputs(); }

    virtual int choice (int lead) const = 0;
    // Changes what the lead reads, as one undoable user gesture where the store is a parameter.
    virtual void setChoice (int lead, int choice) = 0;

    // The lead whose plug this cable's far end is stacked on, as saved (valid or not); -1 for none.
    virtual int link (int lead) const = 0;
    virtual void setLink (int lead, int onLead) = 0;

    // A cable's place among the plugs of a stack: higher is newer, drawn on top.
    virtual int order (int lead) const = 0;
    virtual void setOrder (int lead, int order) = 0;

    // The colour the user gave the cable, if any.
    virtual std::optional<juce::Colour> colour (int lead) const = 0;
    virtual void setColour (int lead, std::optional<juce::Colour>) = 0;

    // --- Telling the panel ---
    // A lead's choice changed, from the panel, a preset, automation or the host.
    std::function<void (int lead)> onChoiceChanged;
    // A colour, link or order changed, or a whole state was loaded: redraw.
    // A handler must not read this model (colour, link, order) before it returns: it may be called
    // inside a callback of an instrument's state tree, where reading would take ProcessorBase's
    // stateTreeLock the wrong way round. Repaint or start a timer, and read when that comes.
    std::function<void()> onAppearanceChanged;
    // The jacks themselves changed (a bay came or went): every flat number is new.
    std::function<void()> onJacksChanged;

protected:
    void choiceChanged (int lead) const { if (onChoiceChanged) onChoiceChanged (lead); }
    void appearanceChanged() const { if (onAppearanceChanged) onAppearanceChanged(); }
    void jacksChanged() const { if (onJacksChanged) onJacksChanged(); }
};
} // namespace omega::ui
