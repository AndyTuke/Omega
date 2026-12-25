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
    choicePending.clear();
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

            auto model = std::make_unique<omega::ui::ParameterCableModel> (*p, bay, "cable.");
            model->onChoiceChanged = [this, s] (int local)
            {
                // Not while the jacks are still being counted: rebuild() reads every lead at its end.
                if (choicePending.empty())
                    return;
                if (const int lead = flatLead (s, local); lead >= 0)
                {
                    choicePending[(size_t) lead] = 1;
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

    lastChoice.assign ((size_t) numLeads(), normalled);
    choicePending.assign ((size_t) numLeads(), 0);
    for (int i = 0; i < numLeads(); ++i)
        lastChoice[(size_t) i] = choice (i);
}

void RackCableModel::notifyIfChanged (int lead)
{
    // Only leads whose cable really changed are announced, so the other ropes keep hanging still.
    if (! juce::isPositiveAndBelow (lead, (int) lastChoice.size()))
        return;
    const int now = choice (lead);
    if (now != lastChoice[(size_t) lead])
    {
        lastChoice[(size_t) lead] = now;
        choiceChanged (lead);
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
    for (int i = 0; i < numLeads(); ++i)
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

int RackCableModel::flatLead (int slot, int local) const
{
    if (! juce::isPositiveAndBelow (slot, numSlots + 1) || inputCount[(size_t) slot] == 0)
        return -1;
    const int count = inputCount[(size_t) slot], place = local / count;
    return juce::isPositiveAndBelow (local, count * omega::PatchBay::leadsPerInput) ? inputBase[(size_t) slot] + local % count + place * numInputs() : -1;
}

juce::String RackCableModel::leadId (int lead) const
{
    if (slotOf (lead) == rackJacks)
        return juce::String (rack.rackJackLayout().leadId (localLead (lead)));
    return juce::String (slotModel (lead)->jackLayout().leadId (localLead (lead)));
}

int RackCableModel::findLead (int slot, const juce::String& id) const
{
    if (! juce::isPositiveAndBelow (slot, numSlots + 1) || inputCount[(size_t) slot] == 0)
        return -1;
    const auto& bay = slot == rackJacks ? rack.rackJackLayout() : slotModels[(size_t) slot]->jackLayout();
    return flatLead (slot, bay.findLead (id.toStdString()));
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

std::optional<RackCable> RackCableModel::rackCable (int lead) const
{
    const auto& j = inputs[(size_t) inputOf (lead)];
    return rack.findCable (j.slot, leadId (lead));
}

bool RackCableModel::isCrossSlot (int lead) const { return rackCable (lead).has_value(); }

omega::ui::ParameterCableModel* RackCableModel::slotModel (int lead) const
{
    const int slot = inputs[(size_t) inputOf (lead)].slot;
    return slot == rackJacks ? nullptr : slotModels[(size_t) slot].get();
}

// ---------------------------------------------------------------- Sources

int RackCableModel::choice (int lead) const
{
    if (const auto c = rackCable (lead))
    {
        const int o = findOutput (c->fromSlot, c->fromJack);
        return o >= 0 ? firstOutput + o : normalled;
    }
    auto* own = slotModel (lead);
    if (own == nullptr)
        return normalled;

    const auto& j = inputs[(size_t) inputOf (lead)];
    const int c = own->choice (localLead (lead));
    if (c < firstOutput)
        return c;
    const int o = flatOutput (j.slot, c - firstOutput);
    return o >= 0 ? firstOutput + o : normalled;
}

void RackCableModel::setChoice (int lead, int choice)
{
    const auto& j = inputs[(size_t) inputOf (lead)];
    const auto id = leadId (lead);
    auto* own = slotModel (lead);
    const bool wasCross = isCrossSlot (lead);
    const auto oldColour = colour (lead);
    const int oldOrder = order (lead);

    if (choice >= firstOutput && juce::isPositiveAndBelow (choice - firstOutput, numOutputs()))
    {
        const auto& from = outputs[(size_t) (choice - firstOutput)];
        if (from.slot == j.slot && own != nullptr)
        {
            // Both ends in one slot: the instrument's own cable. The colour comes along from the rack.
            if (wasCross)
                rack.removeCable (j.slot, id);
            own->setChoice (localLead (lead), firstOutput + from.local);
            if (wasCross)
            {
                own->setColour (localLead (lead), oldColour);
                own->setOrder (localLead (lead), oldOrder);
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
                own->setLink (localLead (lead), -1);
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
        own->setChoice (localLead (lead), choice);
}

// ---------------------------------------------------------------- Look

int RackCableModel::link (int lead) const
{
    const auto& j = inputs[(size_t) inputOf (lead)];
    if (const auto c = rackCable (lead))
        return c->stackJack.isEmpty() ? -1 : findLead (c->stackSlot, c->stackJack);
    if (const auto l = rack.findStackLink (j.slot, leadId (lead)))
        return findLead (l->onSlot, l->onJack);
    if (auto* own = slotModel (lead))
    {
        const int on = own->link (localLead (lead));
        return on >= 0 ? flatLead (j.slot, on) : -1;
    }
    return -1;
}

void RackCableModel::writeLook (int lead, std::optional<juce::Colour> c, int linkTo, int newOrder)
{
    const auto& j = inputs[(size_t) inputOf (lead)];
    const int onSlot = linkTo >= 0 ? inputs[(size_t) inputOf (linkTo)].slot : -1;
    const juce::String onJack = linkTo >= 0 ? leadId (linkTo) : juce::String();
    rack.setCableLook (j.slot, leadId (lead), c.value_or (juce::Colours::transparentBlack), onSlot, onJack, newOrder);
    appearanceChanged();
}

void RackCableModel::setLink (int lead, int onLead)
{
    if (isCrossSlot (lead))
    {
        writeLook (lead, colour (lead), onLead, order (lead));
        return;
    }

    const auto& j = inputs[(size_t) inputOf (lead)];
    const auto id = leadId (lead);
    auto* own = slotModel (lead);
    if (onLead >= 0 && inputs[(size_t) inputOf (onLead)].slot != j.slot)
    {
        // Stacked on another slot's lead: the rack keeps the link, the instrument names none.
        rack.setStackLink (j.slot, id, inputs[(size_t) inputOf (onLead)].slot, leadId (onLead));
        if (own != nullptr)
            own->setLink (localLead (lead), -1);
    }
    else
    {
        rack.setStackLink (j.slot, id, 0, {});
        if (own != nullptr)
            own->setLink (localLead (lead), onLead >= 0 ? localLead (onLead) : -1);
    }
    appearanceChanged();
}

int RackCableModel::order (int lead) const
{
    if (const auto c = rackCable (lead))
        return c->order;
    if (auto* own = slotModel (lead))
        return own->order (localLead (lead));
    return 0;
}

void RackCableModel::setOrder (int lead, int newOrder)
{
    if (isCrossSlot (lead))
        writeLook (lead, colour (lead), link (lead), newOrder);
    else if (auto* own = slotModel (lead))
        own->setOrder (localLead (lead), newOrder);
}

std::optional<juce::Colour> RackCableModel::colour (int lead) const
{
    if (const auto c = rackCable (lead))
        return c->colour.getAlpha() == 0 ? std::nullopt : std::optional<juce::Colour> (c->colour);
    if (auto* own = slotModel (lead))
        return own->colour (localLead (lead));
    return std::nullopt;
}

void RackCableModel::setColour (int lead, std::optional<juce::Colour> c)
{
    if (isCrossSlot (lead))
        writeLook (lead, c, link (lead), order (lead));
    else if (auto* own = slotModel (lead))
        own->setColour (localLead (lead), c);
}
} // namespace omega::rack
