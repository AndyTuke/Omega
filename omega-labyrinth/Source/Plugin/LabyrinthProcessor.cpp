#include "Plugin/LabyrinthProcessor.h"
#include "UI/LabyrinthEditor.h"

#include <algorithm>

namespace omega::labyrinth
{
namespace
{
const juce::Identifier stateType { "OmegaLabyrinth" };

juce::String cableId (const JackDef& jack) { return "cable." + juce::String (jack.id); }
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout LabyrinthProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (const auto& spec : knobSpecs)
    {
        juce::NormalisableRange<float> range (spec.min, spec.max);
        if (spec.taper == Taper::logarithmic)
            range.setSkewForCentre (std::sqrt (spec.min * spec.max));

        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { spec.id, 1 }, spec.name,
                                                                 range, spec.defaultValue));
    }

    juce::StringArray orders;
    for (auto* name : orderNames)
        orders.add (name);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "order", 1 }, "Order", orders, 0));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "autoTrigger", 1 },
                                                            "Auto Trigger (temporary)", true));

    // One cable per patchable input: "Normalled" or any output jack.
    LabyrinthEngine probe;
    juce::StringArray cableChoices;
    for (const auto& name : probe.patchBay().cableChoiceNames())
        cableChoices.add (name);

    for (int i = 0; i < probe.patchBay().numInputs(); ++i)
    {
        const auto& jack = probe.patchBay().input (i);
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { cableId (jack), 1 },
                                                                  juce::String (jack.label) + " cable", cableChoices, 0));
    }
    return layout;
}

LabyrinthProcessor::LabyrinthProcessor()
    : ProcessorBase (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true),
                     stateType, createLayout())
{
    for (const auto& spec : knobSpecs)
        knobParameters.push_back (parameterPointer (spec.id));

    orderParameter = parameterPointer ("order");
    autoTriggerParameter = parameterPointer ("autoTrigger");

    for (int i = 0; i < engine.patchBay().numInputs(); ++i)
        cableParameters.push_back (parameterPointer (cableId (engine.patchBay().input (i))));
}

bool LabyrinthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

juce::AudioProcessorEditor* LabyrinthProcessor::createEditor()
{
    return new LabyrinthEditor (*this);
}

void LabyrinthProcessor::prepareToPlay (double sampleRate, int maxBlockSize)
{
    engine.prepare (sampleRate * 2.0);

    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        1, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    oversampling->initProcessing ((size_t) maxBlockSize);

    silence.setSize (1, maxBlockSize);
    silence.clear();
    mono.setSize (1, maxBlockSize);
}

Settings LabyrinthProcessor::readSettings() const
{
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();

    s.order = (Order) juce::jlimit (0, 2, (int) orderParameter->load());
    s.autoTrigger = autoTriggerParameter->load() > 0.5f;
    return s;
}

void LabyrinthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();

    engine.setSettings (readSettings());
    for (size_t i = 0; i < cableParameters.size(); ++i)
        engine.setCable ((int) i, (int) cableParameters[i]->load());
    engine.endCableChanges();

    // Generate the engine's samples at double rate into the oversampler's high-rate buffer.
    juce::dsp::AudioBlock<float> input (silence);
    auto high = oversampling->processSamplesUp (input.getSubBlock (0, (size_t) numSamples));
    auto* highData = high.getChannelPointer (0);

    int position = 0;
    const auto generateUpTo = [&] (int end)
    {
        for (int i = position * 2; i < end * 2; ++i)
            highData[i] = engine.tick();
        position = end;
    };

    // Split the block at each note-on so a note triggers at its exact sample.
    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();
        if (message.isNoteOn())
        {
            generateUpTo (std::min (metadata.samplePosition, numSamples));
            engine.noteOn (message.getNoteNumber());
        }
    }
    generateUpTo (numSamples);
    midi.clear();

    juce::dsp::AudioBlock<float> output (mono);
    auto outBlock = output.getSubBlock (0, (size_t) numSamples);
    oversampling->processSamplesDown (outBlock);

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        buffer.copyFrom (channel, 0, mono, 0, 0, numSamples);
}
} // namespace omega::labyrinth

// The host's entry point for the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new omega::labyrinth::LabyrinthProcessor();
}
