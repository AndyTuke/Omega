#include "Plugin/SynthProcessor.h"
#include "Plugin/ToggleParameter.h"

#include "Audio/Saturation.h"

#include <algorithm>
#include <utility>

namespace omega
{
namespace
{
juce::String valueText (Display display, float v)
{
    switch (display)
    {
        case Display::percent:        return juce::String (juce::roundToInt (v * 100.0f)) + "%";
        case Display::bipolarPercent: return (juce::roundToInt (v * 100.0f) > 0 ? "+" : "") + juce::String (juce::roundToInt (v * 100.0f)) + "%";
        // The unit and the decimals follow the value as shown, so text read back shows the same again.
        case Display::hertz:          return v >= 999.5f ? juce::String (v / 1000.0f, 1) + " kHz" : juce::String (v, v < 99.95f ? 1 : 0) + " Hz";
        case Display::seconds:        return v < 0.9995f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, 1) + " s";
        case Display::perSecond:      return juce::String (v, 1) + " /s";
        case Display::bpm:            return juce::String (juce::roundToInt (v)) + " BPM";
        case Display::cents:          return (juce::roundToInt (v) > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + " ct";
        case Display::plain:          return juce::String (std::abs (v) < 0.05f ? 0.0f : v, 1); // never "-0.0"
        case Display::integer:        return juce::String (juce::roundToInt (v));
        case Display::divisionReversed: return "/" + juce::String (17 - juce::roundToInt (v));
    }
    return {};
}

// Typing a value back in: a number, with the unit the display shows (or none).
float valueFromText (Display display, const juce::String& text)
{
    const auto number = text.retainCharacters ("0123456789.-+").getFloatValue();
    const auto lower = text.toLowerCase();
    switch (display)
    {
        case Display::percent:
        case Display::bipolarPercent: return number / 100.0f;
        case Display::divisionReversed: return 17.0f - number;
        case Display::hertz:          return lower.contains ("khz") ? number * 1000.0f : number;
        case Display::seconds:        return lower.contains ("ms") ? number / 1000.0f : number;
        default:                      return number;
    }
}
} // namespace

juce::AudioProcessor::BusesProperties SynthProcessor::busesFor (const juce::String& inputName, const juce::StringArray& soundNames)
{
    auto buses = BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true);
    for (const auto& name : soundNames)
        buses = buses.withOutput (name, juce::AudioChannelSet::stereo(), false);
    return inputName.isEmpty() ? buses : buses.withInput (inputName, juce::AudioChannelSet::stereo(), juce::JUCEApplicationBase::isStandaloneApp());
}

SynthProcessor::SynthProcessor (const ProductInfo& product, const juce::Identifier& stateType,
                                juce::AudioProcessorValueTreeState::ParameterLayout layout)
    : SynthProcessor (product, stateType, std::move (layout), juce::String(), {})
{
}

SynthProcessor::SynthProcessor (const ProductInfo& product, const juce::Identifier& stateType,
                                juce::AudioProcessorValueTreeState::ParameterLayout layout, const juce::StringArray& soundNames)
    : SynthProcessor (product, stateType, std::move (layout), juce::String(), soundNames)
{
}

SynthProcessor::SynthProcessor (const ProductInfo& product, const juce::Identifier& stateType,
                                juce::AudioProcessorValueTreeState::ParameterLayout layout, const juce::String& inputName,
                                const juce::StringArray& soundNames)
    : ProcessorBase (product, busesFor (inputName, soundNames), stateType, std::move (layout)),
      outputCount (soundNames.size()),
      hostSyncSwitch (getState().getRawParameterValue ("hostSync")),
      runSwitch (getState().getRawParameterValue (runParameterId))
{
    jassert (outputCount <= SeparateOutputs::most);
}

void SynthProcessor::toggleRun()
{
    if (runIsOn())
        stopSequencer();
    else
        startSequencer();
}

void SynthProcessor::stopSequencer()
{
    if (auto* p = apvts.getParameter (runParameterId); p != nullptr && runIsOn())
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (0.0f);
        p->endChangeGesture();
    }
}

void SynthProcessor::startSequencer()
{
    startPressed = true;
    if (auto* p = apvts.getParameter (runParameterId); p != nullptr && p->getValue() < 0.5f)
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (1.0f);
        p->endChangeGesture();
    }
}

bool SynthProcessor::mayRun (bool runOn, bool midiClock) noexcept
{
    const bool loaded = std::exchange (loadsSeenByRun, loadsTaken) != loadsTaken;
    const bool pressed = startPressed.exchange (false);
    if (loaded && ! wasRunning)
        heldSinceLoad = true;
    if (hasHost || midiClock || pressed || ! runOn)
        heldSinceLoad = false;
    wasRunning = runOn && ! heldSinceLoad && transportPlays (midiClock);
    playsNow = wasRunning;
    return wasRunning;
}

bool SynthProcessor::runningAfterLoad (bool runningNow, bool midiClock) noexcept
{
    const int request = runRequest.exchange (none);
    if (startPressed.exchange (false))
        return true;
    if (request == none)
        return runningNow;
    return request == asSaved && (runningNow || hasHost || midiClock);
}

void SynthProcessor::readRunning (const juce::ValueTree& state)
{
    const bool running = (int) state.getProperty (runningProperty, 1) != 0;
    runningView = running;
    runRequest = running ? asSaved : stopped;
}

void SynthProcessor::addKnobParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, const KnobSpec* specs, int count)
{
    for (int i = 0; i < count; ++i)
    {
        const auto& spec = specs[i];
        juce::NormalisableRange<float> range (spec.min, spec.max, spec.step);
        if (spec.logarithmic)
            range.setSkewForCentre (std::sqrt (spec.min * spec.max));

        const auto display = spec.display;
        const auto attributes = juce::AudioParameterFloatAttributes()
                                    .withStringFromValueFunction ([display] (float v, int) { return valueText (display, v); })
                                    .withValueFromStringFunction ([display] (const juce::String& t) { return valueFromText (display, t); });
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { spec.id, 1 }, spec.name, range,
                                                                 spec.defaultValue, attributes));
    }
}

void SynthProcessor::addToggle (juce::AudioProcessorValueTreeState::ParameterLayout& layout, const char* id, const char* name, bool defaultOn)
{
    layout.add (std::make_unique<omega::ToggleParameter> (juce::ParameterID { id, 1 }, name, defaultOn));
}

void SynthProcessor::addChoice (juce::AudioProcessorValueTreeState::ParameterLayout& layout, const char* id, const char* name,
                                const juce::StringArray& choices, int defaultChoice)
{
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, choices, defaultChoice));
}

void SynthProcessor::addCableParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, const PatchBay& bay)
{
    juce::StringArray choices;
    for (const auto& name : bay.cableChoiceNames())
        choices.add (name);

    // An input's first cable can be automated; the ones stacked on it are saved but kept off the host's list.
    for (int lead = 0; lead < bay.numLeads(); ++lead)
    {
        const int place = lead / bay.numInputs();
        auto name = juce::String (bay.input (lead % bay.numInputs()).label) + " cable";
        if (place > 0)
            name << " " << place + 1;
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "cable." + juce::String (bay.leadId (lead)), 1 }, name, choices, 0,
                                                                  juce::AudioParameterChoiceAttributes().withAutomatable (place == 0)));
    }
}

void SynthProcessor::cacheCableParameters (const PatchBay& bay)
{
    cables.clear();
    for (int lead = 0; lead < bay.numLeads(); ++lead)
        cables.push_back (parameterPointer ("cable." + juce::String (bay.leadId (lead))));
}

void SynthProcessor::applyCables (PatchBay& bay) const
{
    for (size_t lead = 0; lead < cables.size(); ++lead)
        bay.setCable ((int) lead, (int) cables[lead]->load());
    bay.resolveIfChanged();
}

std::atomic<float>* SynthProcessor::cacheButton (const char* id)
{
    buttons.push_back (parameterPointer (id));
    buttonWasOn.push_back (false);
    return buttons.back();
}

void SynthProcessor::syncButtons() noexcept
{
    for (size_t i = 0; i < buttons.size(); ++i)
        buttonWasOn[i] = buttons[i]->load() > 0.5f;
}

bool SynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet(), in = layouts.getMainInputChannelSet();
    if (! in.isDisabled() && (getBusCount (true) == 0 || (in != juce::AudioChannelSet::stereo() && in != juce::AudioChannelSet::mono())))
        return false;
    for (int b = 1; b < layouts.outputBuses.size(); ++b)
        if (const auto& own = layouts.outputBuses.getReference (b); ! own.isDisabled() && own != juce::AudioChannelSet::stereo() && own != juce::AudioChannelSet::mono())
            return false;
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

// A host may hand over fewer channels than the outputs it left on.
bool SynthProcessor::isGiven (const juce::AudioBuffer<float>& buffer, int bus) const
{
    const int channels = getChannelCountOfBus (false, bus);
    return channels > 0 && getChannelIndexInProcessBlockBuffer (false, bus, channels - 1) < buffer.getNumChannels();
}

std::uint32_t SynthProcessor::soundsWithOutputs (const juce::AudioBuffer<float>& buffer) const
{
    std::uint32_t sounds = 0;
    for (size_t s = 0; s < soundDecimators.size(); ++s)
        if (soundDecimators[s] != nullptr && isGiven (buffer, (int) s + 1))
            sounds |= 1u << s;
    return sounds;
}

bool SynthProcessor::getHostTransport (double& ppq, double& bpm, bool& playing) const
{
    if (auto* hostPlayHead = getPlayHead())
        if (const auto position = hostPlayHead->getPosition())
        {
            ppq = position->getPpqPosition().orFallback (0.0);
            bpm = position->getBpm().orFallback (120.0);
            playing = position->getIsPlaying();
            return true;
        }
    return false;
}

void SynthProcessor::prepareLockstep (double hostSampleRate, int maxBlockSize)
{
    setRateAndBufferSizeDetails (hostSampleRate, maxBlockSize);
    prepareEngine (hostSampleRate * kEngineOversampling);
    syncButtons();
    outputFade.prepare (hostSampleRate * kEngineOversampling);
    justPrepared = endOldNotes = true;
    waitingForSilence = leaving = false;
    outgoing.ensureSize ((size_t) outgoingRoom);
}

// False while a loaded preset has to wait: its load is not finished, or the old sound is still fading.
bool SynthProcessor::panelMayChange() noexcept
{
    // In this order: a load that ends between the two reads is then waited for, not missed.
    const bool loading = loadsUnderWay.load() > 0;
    const auto finished = loadsFinished.load();

    if (! justPrepared && (loading || (finished != loadsTaken && ! outputFade.isOff())))
        return false;
    justPrepared = false; // nothing has sounded yet, so there was nothing to fade
    loadsTaken = finished;
    return true;
}

void SynthProcessor::beginBlock (int)
{
    outgoing.clear();
    sampleNow = 0;
    if (std::exchange (endOldNotes, false)) // the engine has forgotten what it was playing when it was prepared again
        endSentNotes (outgoing);
    double ppq = 0.0, bpm = 120.0;
    bool playing = false;
    const bool hasTransport = getHostTransport (ppq, bpm, playing);
    hasHost = hasTransport && canSyncToHost();
    hostIsPlaying = hasHost && playing;
    tempoView.store (hasHost && wantsHostTempo() ? bpm : 0.0, std::memory_order_relaxed);

    waitingForSilence = ! panelMayChange();
    if (! waitingForSilence)
    {
        readPanel();
        if (std::exchange (loadsPlaced, loadsTaken) != loadsTaken)
            rejoinHost();
    }
    if (hasTransport)
        setHostTransport (ppq, bpm, playing);
}

void SynthProcessor::prepareToPlay (double sampleRate, int maxBlockSize)
{
    maxBlockSize = std::max (1, maxBlockSize); // a block of pieces 0 long would never end
    prepareLockstep (sampleRate, maxBlockSize);
    prepareBypass (sampleRate);

    // A 2x half-band oversampler: the factor 2^1 must match kEngineOversampling.
    static_assert (kEngineOversampling == 2);
    const int channels = isStereo() ? 2 : 1;
    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        (size_t) channels, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    oversampling->initProcessing ((size_t) maxBlockSize);

    soundDecimators.clear();
    for (int s = 0; s < outputCount; ++s)
    {
        soundDecimators.push_back (getChannelCountOfBus (false, s + 1) == 0 ? nullptr
            : std::make_unique<juce::dsp::Oversampling<float>> ((size_t) channels, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false));
        if (soundDecimators.back() != nullptr)
            soundDecimators.back()->initProcessing ((size_t) maxBlockSize);
    }

    heard.setSize (channels, maxBlockSize);
    heard.clear();
    decimated.setSize (channels, maxBlockSize);
}

void SynthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();

    if (oversampling == nullptr)
    {
        buffer.clear();
        midi.clear();
        return;
    }

    // Once per host block, so the engine reads the host's transport for this block's start. A host
    // may send more samples than it promised at prepare (offline renders, some hosts): play them in
    // pieces no longer than the buffers, as Omega Rack does, rather than dropping the block and its MIDI.
    beginBlock (numSamples);
    outputsNow = 0;
    if (auto* sounds = separateSounds())
    {
        const auto given = soundsWithOutputs (buffer);
        sounds->setTaken (usesSeparateOutputs() ? given : 0u);
        outputsNow = sounds->isActive() ? given : 0u;
    }
    if (numSamples == 0) // a host flushing MIDI: a note-off here must still arrive
        for (const auto metadata : midi)
            if (metadata.numBytes <= 3)
                handleMidi (metadata.getMessage());
    const int piece = heard.getNumSamples();
    for (int start = 0; start < numSamples; start += piece)
        processChunk (buffer, start, std::min (piece, numSamples - start), midi);
    midi.clear();
    if (producesMidi())
        midi.addEvents (outgoing, 0, -1, 0);
    endBlock();
    fadeAfterBypass (buffer);
}

void SynthProcessor::processChunk (juce::AudioBuffer<float>& buffer, int start, int numSamples, const juce::MidiBuffer& midi) noexcept
{
    // What comes in is taken first: a host may use the same memory for what goes out.
    const int listensTo = getBusCount (true) > 0 ? getChannelCountOfBus (true, 0) : 0;
    if (listensTo > 0)
    {
        const auto outside = getBusBuffer (buffer, true, 0);
        heard.clear (0, 0, numSamples);
        for (int c = 0; c < listensTo; ++c)
            heard.addFrom (0, 0, outside, c, start, numSamples, 1.0f / (float) listensTo);
    }
    juce::dsp::AudioBlock<float> input (heard);
    auto high = oversampling->processSamplesUp (input.getSubBlock (0, (size_t) numSamples));
    auto* left = high.getChannelPointer (0);
    auto* right = isStereo() ? high.getChannelPointer (1) : nullptr;

    for (size_t s = 0; s < soundDecimators.size(); ++s)
        if ((outputsNow >> s & 1u) != 0)
        {
            auto own = soundDecimators[s]->processSamplesUp (input.getSubBlock (0, (size_t) numSamples)); // for its buffer, all of it written over
            soundsHigh[s] = { own.getChannelPointer (0), isStereo() ? own.getChannelPointer (1) : nullptr };
        }

    int position = 0;
    const auto generateUpTo = [&] (int end)
    {
        end = std::max (end, position); // an event out of order never runs time backwards
        for (int i = position * kEngineOversampling; i < end * kEngineOversampling; ++i)
        {
            sampleNow = start + i / kEngineOversampling;
            if (listensTo > 0)
                takeInput (left[i]);
            const auto s = nextSample();
            left[i] = s.left;
            if (right != nullptr)
                right[i] = s.right;
            if (outputsNow != 0)
                for (size_t n = 0; n < soundDecimators.size(); ++n)
                    if ((outputsNow >> n & 1u) != 0)
                    {
                        const auto own = separateSounds()->sound ((int) n) * fadeNow;
                        soundsHigh[n][0][i] = own.left;
                        if (soundsHigh[n][1] != nullptr)
                            soundsHigh[n][1][i] = own.right;
                    }
        }
        position = end;
    };

    const bool lastChunk = start + numSamples >= buffer.getNumSamples();
    for (auto it = midi.findNextSamplePosition (start); it != midi.cend(); ++it)
    {
        const auto metadata = *it;
        if (metadata.samplePosition >= start + numSamples && ! lastChunk)
            break; // the next piece plays it; an event at or past the block's end plays at the end
        generateUpTo (std::min (metadata.samplePosition - start, numSamples));
        // A MidiMessage of more than a few bytes (SysEx) would allocate here.
        if (metadata.numBytes <= 3)
            handleMidi (metadata.getMessage());
        else
            handleLongMidi (metadata.data, metadata.numBytes);
    }
    generateUpTo (numSamples);

    for (int channel = getTotalNumOutputChannels(); channel < buffer.getNumChannels(); ++channel)
        buffer.clear (channel, start, numSamples);
    bringDown (*oversampling, buffer, 0, start, numSamples);
    for (int s = 0; s < outputCount; ++s)
        if ((outputsNow >> s & 1u) != 0)
            bringDown (*soundDecimators[(size_t) s], buffer, s + 1, start, numSamples);
        else if (isGiven (buffer, s + 1))
            getBusBuffer (buffer, false, s + 1).clear (start, numSamples);
}

// What was made at the engine's rate, into one of the plugin's outputs.
void SynthProcessor::bringDown (juce::dsp::Oversampling<float>& from, juce::AudioBuffer<float>& buffer, int bus, int start, int numSamples) noexcept
{
    juce::dsp::AudioBlock<float> output (decimated);
    auto outBlock = output.getSubBlock (0, (size_t) numSamples);
    from.processSamplesDown (outBlock);

    // Rendered with fewer channels than the layout has, as the tests do: all there are.
    auto to = bus > 0 || isGiven (buffer, 0) ? getBusBuffer (buffer, false, bus) : juce::AudioBuffer<float> (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), buffer.getNumSamples());
    for (int channel = 0; channel < to.getNumChannels(); ++channel)
        to.copyFrom (channel, start, decimated, std::min (channel, decimated.getNumChannels() - 1), 0, numSamples);
    if (to.getNumChannels() == 1 && isStereo()) // a mono output hears both sides, as StereoSample::mono()
    {
        to.addFrom (0, start, decimated, 1, 0, numSamples);
        to.applyGain (0, start, numSamples, 0.5f);
    }
    // The engines stay within full scale; coming down to the host's rate can still carry a sharp peak over it.
    for (int channel = 0; channel < to.getNumChannels(); ++channel)
        for (auto *sample = to.getWritePointer (channel, start), *end = sample + numSamples; sample != end; ++sample)
            *sample = softClip (*sample, 0.9f);
}

void SynthProcessor::sendNote (int channel, int note, bool on, int velocity) noexcept
{
    if (! juce::isPositiveAndBelow (note, 128) || channel < 1 || channel > 16)
        return;
    if (! on && ! sentNotes[(size_t) channel - 1][(size_t) note])
        return; // a bypass has ended it already
    // Nothing is allocated here: with the room nearly used up no note begins, but those that sound can still end.
    const int used = outgoing.data.size();
    if (used > (on ? outgoingRoom * 3 / 4 : outgoingRoom - 16))
        return;
    sentNotes[(size_t) channel - 1][(size_t) note] = on;
    outgoing.addEvent (on ? juce::MidiMessage::noteOn (channel, note, (juce::uint8) velocity) : juce::MidiMessage::noteOff (channel, note), sampleNow);
}

void SynthProcessor::sendControl (const juce::MidiMessage& message) noexcept
{
    jassert (! message.isNoteOnOrOff());
    if (outgoing.data.size() < outgoingRoom / 2)
        outgoing.addEvent (message, sampleNow);
}

void SynthProcessor::endSentNotes (juce::MidiBuffer& midi) noexcept
{
    for (size_t channel = 0; channel < sentNotes.size(); ++channel)
        for (size_t note = 0; note < 128; ++note)
            if (sentNotes[channel][note])
                midi.addEvent (juce::MidiMessage::noteOff ((int) channel + 1, (int) note), 0);
    for (auto& c : sentNotes)
        c.reset();
}

juce::StringArray SynthProcessor::getFactoryPresetNames() const
{
    juce::StringArray names;
    for (const auto& preset : presetTable())
        names.add (preset.name);
    return names;
}

void SynthProcessor::applyFactoryPreset (int index)
{
    const auto& all = presetTable();
    if (! juce::isPositiveAndBelow (index, (int) all.size()))
        return;
    const auto& preset = all[(size_t) index];

    for (const auto& value : preset.values)
        if (auto* p = apvts.getParameter (value.id))
            p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, p->convertTo0to1 (value.value)));
        else
            jassertfalse; // a preset names a parameter that does not exist

    for (const auto& cable : preset.cables)
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("cable." + juce::String (cable.input))))
        {
            const int choice = p->choices.indexOf (cable.source);
            jassert (choice > 0); // every source a preset names must be in the cable list
            if (choice > 0)
                p->setValueNotifyingHost (p->convertTo0to1 ((float) choice));
        }
        else
            jassertfalse;

    applyPresetExtras (preset);
}
} // namespace omega
