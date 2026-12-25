#include "UI/ParameterCableModel.h"

#include "Plugin/ProcessorBase.h"

#include <cmath>

namespace omega::ui
{
namespace
{
juce::String colourProperty (const std::string& leadId) { return "cableColour." + juce::String (leadId); }
juce::String linkProperty (const std::string& leadId) { return "cableFrom." + juce::String (leadId); }
juce::String orderProperty (const std::string& leadId) { return "cableOrder." + juce::String (leadId); }

} // namespace

ParameterCableModel::ParameterCableModel (omega::ProcessorBase& processor, const PatchBay& jackLayout,
                                          const juce::String& prefix)
    : state (processor.getState()), treeLock (processor.stateTreeLock()), layout (jackLayout)
{
    for (int i = 0; i < layout.numLeads(); ++i)
    {
        auto* parameter = state.getParameter (prefix + juce::String (layout.leadId (i)));
        jassert (parameter != nullptr);
        parameters.push_back (parameter);
        choices.push_back (normalled);
    }

    {
        const juce::ScopedLock lock (treeLock);
        state.state.addListener (this);
    }

    // Attach after every vector is sized: the first update arrives straight away.
    for (int i = 0; i < layout.numLeads(); ++i)
    {
        attachments.push_back (std::make_unique<juce::ParameterAttachment> (
            *parameters[(size_t) i], [this, i] (float value) { choices[(size_t) i] = (int) std::lround (value); choiceChanged (i); }));
        attachments.back()->sendInitialUpdate();
    }
}

ParameterCableModel::~ParameterCableModel()
{
    {
        const juce::ScopedLock lock (treeLock);
        state.state.removeListener (this);
    }
    cancelPendingUpdate();
}

void ParameterCableModel::treeChanged()
{
    // On the message thread (a user edit, a preset or project loaded there) the window hears at once;
    // from any other thread (a host saving, which flushes parameter values into the tree) it hears
    // on the message thread, a moment later.
    if (juce::MessageManager::existsAndIsCurrentThread())
        appearanceChanged();
    else
        triggerAsyncUpdate();
}

void ParameterCableModel::setChoice (int lead, int choice)
{
    auto& p = *parameters[(size_t) lead];
    p.beginChangeGesture();
    p.setValueNotifyingHost (p.convertTo0to1 ((float) choice));
    p.endChangeGesture();
}

int ParameterCableModel::link (int lead) const
{
    const juce::ScopedLock lock (treeLock);
    const auto id = state.state.getProperty (linkProperty (layout.leadId (lead))).toString();
    return id.isEmpty() ? -1 : layout.findLead (id.toStdString());
}

void ParameterCableModel::setLink (int lead, int onLead)
{
    const auto key = linkProperty (layout.leadId (lead));
    const juce::ScopedLock lock (treeLock);
    if (onLead < 0)
        state.state.removeProperty (key, nullptr);
    else
        state.state.setProperty (key, juce::String (layout.leadId (onLead)), nullptr);
}

int ParameterCableModel::order (int lead) const
{
    const juce::ScopedLock lock (treeLock);
    const auto v = state.state.getProperty (orderProperty (layout.leadId (lead)));
    return v.isVoid() ? lead : (int) v;
}

void ParameterCableModel::setOrder (int lead, int order)
{
    const juce::ScopedLock lock (treeLock);
    state.state.setProperty (orderProperty (layout.leadId (lead)), order, nullptr);
}

std::optional<juce::Colour> ParameterCableModel::colour (int lead) const
{
    const juce::ScopedLock lock (treeLock);
    const auto text = state.state.getProperty (colourProperty (layout.leadId (lead))).toString();
    if (text.isEmpty())
        return std::nullopt;
    return juce::Colour::fromString (text);
}

void ParameterCableModel::setColour (int lead, std::optional<juce::Colour> c)
{
    // Stored in the plugin's state tree (not a parameter): the host saves it with the project.
    const auto key = colourProperty (layout.leadId (lead));
    const juce::ScopedLock lock (treeLock);
    if (c.has_value())
        state.state.setProperty (key, c->toString(), nullptr);
    else
        state.state.removeProperty (key, nullptr);
}
} // namespace omega::ui
