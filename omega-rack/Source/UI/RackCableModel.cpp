#include "UI/RackCableModel.h"
#include "Plugin/RackProcessor.h"

namespace omega::rack
{
using omega::ui::CableModel;

RackCableModel::RackCableModel (RackProcessor& r)
    : rack (r)
{
    rebuild();
}

RackCableModel::~RackCableModel()
{
    cancelPendingUpdate();
}

// ---------------------------------------------------------------- The jacks

// Every callback from a slot's ParameterCableModel (choice and appearance) can run inside that
// instrument's APVTS valueTreeChanging lock: a preset load (replaceState, then each parameter set)
// or its timer flush. So none of them may take the rack's contentsLock, directly or through
// choice() and findCable: writeExtraState holds contentsLock and then takes valueTreeChanging (in
// stateAsXml), and the two orders together would be a deadlock. A choice callback only marks its
// input; handleAsyncUpdate does the reading later, with no instrument lock held.
void RackCableModel::rebuild()
{
    cancelPendingUpdate();
    inputs.clear();
    outputs.clear();
    for (auto& m : slotModels)
        m.reset();

    for (int s = 0; s < numSlots; ++s)
    {
        inputBase[(size_t) s] = (int) inputs.size();
        outputBase[(size_t) s] = (int) outputs.size();
        auto* p = rack.instrument (s);
        builtFor[(size_t) s] = p;
        if (p != nullptr)
        {
            const auto& bay = p->patchBay();
            for (int i = 0; i < bay.numInputs(); ++i)
                inputs.push_back ({ s, i, bay.input (i) });
            for (int o = 0; o < bay.numOutputs(); ++o)
                outputs.push_back ({ s, o, bay.output (o) });

            auto model = std::make_unique<omega::ui::ParameterCableModel> (p->getState(), bay, "cable.");
            const int base = inputBase[(size_t) s];
            model->onChoiceChanged = [this, base] (int local)
            {
                const auto i = (size_t) (base + local);
                if (i < choicePending.size())
                {
                    choicePending[i] = 1;
                    triggerAsyncUpdate();
                }
            };
            model->onAppearanceChanged = [this] { appearanceChanged(); };
            slotModels[(size_t) s] = std::move (model);
        }
        inputCount[(size_t) s] = (int) inputs.size() - inputBase[(size_t) s];
        outputCount[(size_t) s] = (int) outputs.size() - outputBase[(size_t) s];
    }

    // The rack's own jacks: OUT 1 to 8 are inputs; its outputs (each slot's main output) have no jack.
    const auto& own = rack.rackJackLayout();
    inputBase[(size_t) rackJacks] = (int) inputs.size();
    outputBase[(size_t) rackJacks] = (int) outputs.size();
    for (int i = 0; i < own.numInputs(); ++i)
        inputs.push_back ({ rackJacks, i, own.input (i) });
    inputCount[(size_t) rackJacks] = own.numInputs();
    outputCount[(size_t) rackJacks] = 0;

    lastChoice.assign (inputs.size(), normalled);
    choicePending.assign (inputs.size(), 0);
    for (int i = 0; i < numInputs(); ++i)
        lastChoice[(size_t) i] = choice (i);
}

void RackCableModel::notifyIfChanged (int input)
{
    // Only inputs whose cable really changed are announced, so the other ropes keep hanging still.
    if (! juce::isPositiveAndBelow (input, (int) lastChoice.size()))
        return;
    const int now = choice (input);
    if (now != lastChoice[(size_t) input])
    {
        lastChoice[(size_t) input] = now;
        choiceChanged (input);
    }
}

void RackCableModel::handleAsyncUpdate()
{
    for (size_t i = 0; i < choicePending.size(); ++i)
        if (std::exchange (choicePending[i], (char) 0) != 0)
            notifyIfChanged ((int) i);
}

void RackCableModel::refresh()
{
    // A slot's instrument changed (or a whole rack was loaded): every jack number is new. Otherwise
    // only cables changed, and the panel re-reads every input.
    bool sameInstruments = true;
    for (int s = 0; s < numSlots; ++s)
        sameInstruments = sameInstruments && builtFor[(size_t) s] == rack.instrument (s);

    if (! sameInstruments)
    {
        rebuild();
        jacksChanged();
        return;
    }
    for (int i = 0; i < numInputs(); ++i)
        notifyIfChanged (i);
    appearanceChanged();
}

juce::String RackCableModel::describeUnpatched (int input) const
{
    // OUT n is mixer channel n, which plays slot n's instrument until a cable is patched in.
    if (! juce::isPositiveAndBelow (input, numInputs()) || inputs[(size_t) input].slot != rackJacks)
        return {};
    const int n = inputs[(size_t) input].local;
    const juce::String head = juce::String (inputs[(size_t) input].def.label) + " (input to mixer channel " + juce::String (n + 1) + "): ";
    if (auto* p = rack.instrument (n))
        return head + "plays slot " + juce::String (n + 1) + "'s "
               + juce::String (p->getProductInfo().name).fromFirstOccurrenceOf ("Omega ", false, false).toUpperCase()
               + " until a cable is patched. Drag to an output to patch";
    return head + "plays nothing. Drag to an output to patch";
}

juce::String RackCableModel::bayName (int bay) const
{
    if (bay == rackJacks)
        return "RACK";
    juce::String name = "SLOT";
    if (auto* p = rack.instrument (bay))
        name = juce::String (p->getProductInfo().name).fromFirstOccurrenceOf ("Omega ", false, false).toUpperCase();
    return juce::String (bay + 1) + " " + name;
}

int RackCableModel::flatInput (int slot, int local) const
{
    if (! juce::isPositiveAndBelow (slot, numSlots + 1) || ! juce::isPositiveAndBelow (local, inputCount[(size_t) slot]))
        return -1;
    return inputBase[(size_t) slot] + local;
}

int RackCableModel::flatOutput (int slot, int local) const
{
    if (! juce::isPositiveAndBelow (slot, numSlots + 1) || ! juce::isPositiveAndBelow (local, outputCount[(size_t) slot]))
        return -1;
    return outputBase[(size_t) slot] + local;
}

int RackCableModel::findInput (int slot, const juce::String& id) const
{
    if (! juce::isPositiveAndBelow (slot, numSlots + 1))
        return -1;
    const auto wanted = id.toStdString();
    for (int k = 0; k < inputCount[(size_t) slot]; ++k)
        if (inputs[(size_t) (inputBase[(size_t) slot] + k)].def.id == wanted)
            return inputBase[(size_t) slot] + k;
    return -1;
}

int RackCableModel::findOutput (int slot, const juce::String& id) const
{
    if (! juce::isPositiveAndBelow (slot, numSlots + 1))
        return -1;
    const auto wanted = id.toStdString();
    for (int k = 0; k < outputCount[(size_t) slot]; ++k)
        if (outputs[(size_t) (outputBase[(size_t) slot] + k)].def.id == wanted)
            return outputBase[(size_t) slot] + k;
    return -1;
}

std::optional<RackCable> RackCableModel::rackCable (int input) const
{
    const auto& j = inputs[(size_t) input];
    return rack.findCable (j.slot, juce::String (j.def.id));
}

bool RackCableModel::isCrossSlot (int input) const { return rackCable (input).has_value(); }

omega::ui::ParameterCableModel* RackCableModel::slotModel (int input) const
{
    const int slot = inputs[(size_t) input].slot;
    return slot == rackJacks ? nullptr : slotModels[(size_t) slot].get();
}

// ---------------------------------------------------------------- Sources

int RackCableModel::choice (int input) const
{
    if (const auto c = rackCable (input))
    {
        const int o = findOutput (c->fromSlot, c->fromJack);
        return o >= 0 ? firstOutput + o : normalled;
    }
    auto* own = slotModel (input);
    if (own == nullptr)
        return normalled;

    const auto& j = inputs[(size_t) input];
    const int c = own->choice (j.local);
    if (c < firstOutput)
        return c;
    const int o = flatOutput (j.slot, c - firstOutput);
    return o >= 0 ? firstOutput + o : normalled;
}

void RackCableModel::setChoice (int input, int choice)
{
    const auto& j = inputs[(size_t) input];
    const juce::String id (j.def.id);
    auto* own = slotModel (input);
    const bool wasCross = isCrossSlot (input);
    const auto oldColour = colour (input);
    const int oldOrder = order (input);

    if (choice >= firstOutput && juce::isPositiveAndBelow (choice - firstOutput, numOutputs()))
    {
        const auto& from = outputs[(size_t) (choice - firstOutput)];
        if (from.slot == j.slot && own != nullptr)
        {
            // Both ends in one slot: the instrument's own cable. The colour comes along from the rack.
            if (wasCross)
                rack.removeCable (j.slot, id);
            own->setChoice (j.local, firstOutput + from.local);
            if (wasCross)
            {
                own->setColour (j.local, oldColour);
                own->setOrder (j.local, oldOrder);
            }
            return;
        }

        // Between slots, or into an OUT jack: the rack's. The instrument's own cable there comes out.
        RackCable cable { from.slot, juce::String (from.def.id), j.slot, id, oldColour.value_or (juce::Colours::transparentBlack) };
        cable.order = oldOrder;
        if (! wasCross)
        {
            // Its stack link, kept by the instrument or (onto another slot) by the rack, goes with it.
            rack.setStackLink (j.slot, id, 0, {});
            if (own != nullptr)
                own->setLink (j.local, -1);
        }
        rack.addCable (cable);
        return;
    }

    // Normalled or a rail: no cable, so no stack link either.
    if (wasCross)
        rack.removeCable (j.slot, id);
    else
        rack.setStackLink (j.slot, id, 0, {});
    if (own != nullptr)
        own->setChoice (j.local, choice);
}

// ---------------------------------------------------------------- Look

int RackCableModel::link (int input) const
{
    const auto& j = inputs[(size_t) input];
    if (const auto c = rackCable (input))
        return c->stackJack.isEmpty() ? -1 : findInput (c->stackSlot, c->stackJack);
    if (const auto l = rack.findStackLink (j.slot, juce::String (j.def.id)))
        return findInput (l->onSlot, l->onJack);
    if (auto* own = slotModel (input))
    {
        const int on = own->link (j.local);
        return on >= 0 ? flatInput (j.slot, on) : -1;
    }
    return -1;
}

void RackCableModel::writeLook (int input, std::optional<juce::Colour> c, int linkTo, int newOrder)
{
    const auto& j = inputs[(size_t) input];
    const int onSlot = linkTo >= 0 ? inputs[(size_t) linkTo].slot : -1;
    const juce::String onJack = linkTo >= 0 ? juce::String (inputs[(size_t) linkTo].def.id) : juce::String();
    rack.setCableLook (j.slot, juce::String (j.def.id), c.value_or (juce::Colours::transparentBlack), onSlot, onJack, newOrder);
    appearanceChanged();
}

void RackCableModel::setLink (int input, int onInput)
{
    if (isCrossSlot (input))
    {
        writeLook (input, colour (input), onInput, order (input));
        return;
    }

    const auto& j = inputs[(size_t) input];
    const juce::String id (j.def.id);
    auto* own = slotModel (input);
    if (onInput >= 0 && inputs[(size_t) onInput].slot != j.slot)
    {
        // Stacked on another slot's input: the rack keeps the link, the instrument names none.
        rack.setStackLink (j.slot, id, inputs[(size_t) onInput].slot, juce::String (inputs[(size_t) onInput].def.id));
        if (own != nullptr)
            own->setLink (j.local, -1);
    }
    else
    {
        rack.setStackLink (j.slot, id, 0, {});
        if (own != nullptr)
            own->setLink (j.local, onInput >= 0 ? inputs[(size_t) onInput].local : -1);
    }
    appearanceChanged();
}

int RackCableModel::order (int input) const
{
    if (const auto c = rackCable (input))
        return c->order;
    if (auto* own = slotModel (input))
        return own->order (inputs[(size_t) input].local);
    return 0;
}

void RackCableModel::setOrder (int input, int newOrder)
{
    if (isCrossSlot (input))
        writeLook (input, colour (input), link (input), newOrder);
    else if (auto* own = slotModel (input))
        own->setOrder (inputs[(size_t) input].local, newOrder);
}

std::optional<juce::Colour> RackCableModel::colour (int input) const
{
    if (const auto c = rackCable (input))
        return c->colour.getAlpha() == 0 ? std::nullopt : std::optional<juce::Colour> (c->colour);
    if (auto* own = slotModel (input))
        return own->colour (inputs[(size_t) input].local);
    return std::nullopt;
}

void RackCableModel::setColour (int input, std::optional<juce::Colour> c)
{
    if (isCrossSlot (input))
        writeLook (input, c, link (input), order (input));
    else if (auto* own = slotModel (input))
        own->setColour (inputs[(size_t) input].local, c);
}
} // namespace omega::rack
