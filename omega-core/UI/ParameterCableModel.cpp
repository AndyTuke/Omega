#include "UI/ParameterCableModel.h"

#include "Plugin/ProcessorBase.h"

#include <cmath>

namespace omega::ui
{
namespace
{
juce::String colourProperty (const std::string& inputId) { return "cableColour." + juce::String (inputId); }
juce::String linkProperty (const std::string& inputId) { return "cableFrom." + juce::String (inputId); }
juce::String orderProperty (const std::string& inputId) { return "cableOrder." + juce::String (inputId); }

const juce::CriticalSection* treeLockOf (juce::AudioProcessorValueTreeState& s)
{
    auto* base = dynamic_cast<omega::ProcessorBase*> (&s.processor);
    return base != nullptr ? &base->stateTreeLock() : nullptr;
}
} // namespace

ParameterCableModel::ParameterCableModel (juce::AudioProcessorValueTreeState& s, const PatchBay& jackLayout,
                                          const juce::String& prefix)
    : state (s), treeLock (treeLockOf (s) != nullptr ? *treeLockOf (s) : noProcessorBase), layout (jackLayout)
{
    for (int i = 0; i < layout.numInputs(); ++i)
    {
        auto* parameter = state.getParameter (prefix + juce::String (layout.input (i).id));
        jassert (parameter != nullptr);
        parameters.push_back (parameter);
        choices.push_back (normalled);
    }

    {
        const juce::ScopedLock lock (treeLock);
        state.state.addListener (this);
    }

    // Attach after every vector is sized: the first update arrives straight away.
    for (int i = 0; i < layout.numInputs(); ++i)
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

void ParameterCableModel::setChoice (int input, int choice)
{
    auto& p = *parameters[(size_t) input];
    p.beginChangeGesture();
    p.setValueNotifyingHost (p.convertTo0to1 ((float) choice));
    p.endChangeGesture();
}

int ParameterCableModel::link (int input) const
{
    const juce::ScopedLock lock (treeLock);
    const auto id = state.state.getProperty (linkProperty (layout.input (input).id)).toString();
    return id.isEmpty() ? -1 : layout.findInput (id.toStdString());
}

void ParameterCableModel::setLink (int input, int onInput)
{
    const auto key = linkProperty (layout.input (input).id);
    const juce::ScopedLock lock (treeLock);
    if (onInput < 0)
        state.state.removeProperty (key, nullptr);
    else
        state.state.setProperty (key, juce::String (layout.input (onInput).id), nullptr);
}

int ParameterCableModel::order (int input) const
{
    const juce::ScopedLock lock (treeLock);
    const auto v = state.state.getProperty (orderProperty (layout.input (input).id));
    return v.isVoid() ? input : (int) v;
}

void ParameterCableModel::setOrder (int input, int order)
{
    const juce::ScopedLock lock (treeLock);
    state.state.setProperty (orderProperty (layout.input (input).id), order, nullptr);
}

std::optional<juce::Colour> ParameterCableModel::colour (int input) const
{
    const juce::ScopedLock lock (treeLock);
    const auto text = state.state.getProperty (colourProperty (layout.input (input).id)).toString();
    if (text.isEmpty())
        return std::nullopt;
    return juce::Colour::fromString (text);
}

void ParameterCableModel::setColour (int input, std::optional<juce::Colour> c)
{
    // Stored in the plugin's state tree (not a parameter): the host saves it with the project.
    const auto key = colourProperty (layout.input (input).id);
    const juce::ScopedLock lock (treeLock);
    if (c.has_value())
        state.state.setProperty (key, c->toString(), nullptr);
    else
        state.state.removeProperty (key, nullptr);
}
} // namespace omega::ui
