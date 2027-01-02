// What an instrument owes its DAW: omega-outputs-tests <type> [say]
//
// Separate outputs: with the switch on MIX the instrument sounds the same whether the DAW has its extra outputs on or off, and
// they are silent. On SEPARATE every sound leaves the mix for an output of its own, no louder or softer than it was; one whose
// output is off stays in the mix. The switch is kept in the project, and a preset leaves it alone.
// Tempo: an instrument set to go by the DAW shows the DAW's tempo, one on its own does not.

#include "Plugin/InstrumentRegistry.h"

#include <Tests/NoDialogs.h>

#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{
constexpr double rate = 48000.0;
constexpr int block = 512;
bool passed = true, say = false;

void check (bool right, const juce::String& what)
{
    if (! right || say)
        std::printf ("%s %s\n", right ? "  ok   " : "  WRONG:", what.toRawUTF8());
    passed = passed && right;
}

double decibels (double power) { return 10.0 * std::log10 (power + 1.0e-12); }

struct Song : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 133.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setPpqPosition (ppq);
        p.setBpm (bpm);
        p.setIsPlaying (true);
        return p;
    }
};

struct Played
{
    enum Outputs { allOn, firstOff, allOff };
    Played (const omega::rack::InstrumentType& type, Outputs on, bool separate) : instrument (type.create())
    {
        auto layout = instrument->getBusesLayout();
        for (int b = 1; b < layout.outputBuses.size(); ++b)
            layout.outputBuses.getReference (b) = on == allOff || (on == firstOff && b == 1) ? juce::AudioChannelSet::disabled() : juce::AudioChannelSet::stereo();
        check (instrument->setBusesLayout (layout), "the DAW may switch the outputs on and off");
        instrument->setSeparateOutputs (separate);
        instrument->setCanSyncToHost (true);
        instrument->setPlayHead (&song);
        instrument->setRateAndBufferSizeDetails (rate, block);
        instrument->prepareToPlay (rate, block);
        outputs.resize ((size_t) instrument->numSeparateOutputs() + 1);
    }
    ~Played() { instrument->setPlayHead (nullptr); }

    void play (juce::MidiBuffer midi = {})
    {
        buffer.setSize (std::max (2, instrument->getTotalNumOutputChannels()), block, false, false, true);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch) // what a DAW leaves in it must not be heard
            juce::FloatVectorOperations::fill (buffer.getWritePointer (ch), instrument->getTotalNumInputChannels() > 0 ? 0.0f : 0.7f, block);
        instrument->processBlock (buffer, midi);
        for (size_t b = 0; b < outputs.size(); ++b)
        {
            outputs[b] = 0.0;
            if (instrument->getChannelCountOfBus (false, (int) b) == 0)
                continue;
            const auto own = instrument->getBusBuffer (buffer, false, (int) b);
            for (int ch = 0; ch < own.getNumChannels(); ++ch)
                for (int n = 0; n < block; ++n)
                    outputs[b] += (double) own.getSample (ch, n) * own.getSample (ch, n);
        }
        song.ppq += block / rate * song.bpm / 60.0;
    }

    Song song;
    std::unique_ptr<omega::SynthProcessor> instrument;
    juce::AudioBuffer<float> buffer;
    std::vector<double> outputs; // the power of each in the last block
};

// Presets, a few bars of each with notes over them: everything an instrument of several sounds can play is heard.
void checkOutputs (const omega::rack::InstrumentType& type)
{
    Played mixed (type, Played::allOn, false), plain (type, Played::allOff, false), separate (type, Played::allOn, true), firstOff (type, Played::firstOff, true);
    Played* const all[] = { &mixed, &plain, &separate, &firstOff };
    const size_t count = separate.outputs.size();
    std::vector<double> heard (count), inMixed (count), withFirstOff (count), blocksAlone (count), levelAlone (count), levelMixed (count);
    double plainPower = 0.0, difference = 0.0;
    float loudest = 0.0f;

    const int presets = std::min (8, mixed.instrument->getFactoryPresetNames().size());
    for (int preset = 0; preset < presets; ++preset)
    {
        for (auto* p : all)
        {
            p->instrument->getPresets().loadFactory (preset);
            p->instrument->startSequencer();
            p->song.ppq = 0.0;
        }
        for (int b = 0; b < 500; ++b)
        {
            juce::MidiBuffer midi;
            const int note = 24 + (b - 200) / 5;
            if (b >= 200 && b % 5 == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, note, 1.0f), 0);
            if (b >= 200 && b % 5 == 4)
                midi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
            if (b == 200) // what the mix goes through is not in a sound's own output, so levels are compared without it
                for (auto* p : all)
                    for (auto* parameter : p->instrument->getParameters())
                        if (auto* own = dynamic_cast<juce::RangedAudioParameter*> (parameter); own != nullptr && (own->paramID == "distortionOn" || own->paramID.endsWith ("Send")))
                            own->setValueNotifyingHost (0.0f);
            for (auto* p : all)
                p->play (midi);
            if (b < 20) // the preset before fades out
                continue;
            for (int ch = 0; ch < 2; ++ch)
                for (int n = 0; n < block; ++n)
                {
                    const float x = plain.buffer.getSample (ch, n), d = x - mixed.buffer.getSample (ch, n);
                    plainPower += (double) x * x;
                    difference += (double) d * d;
                }
            loudest = std::max (loudest, separate.buffer.getMagnitude (0, block));
            double sum = 0.0;
            for (size_t o = 0; o < count; ++o)
            {
                heard[o] += separate.outputs[o];
                inMixed[o] += mixed.outputs[o];
                withFirstOff[o] += firstOff.outputs[o];
                sum += o > 0 ? separate.outputs[o] : 0.0;
            }
            // Where one sound plays alone it is as loud by itself as it was in the mix.
            for (size_t o = 1; o < count; ++o)
                if (b > 210 && separate.outputs[o] > 0.05 && separate.outputs[o] > 0.999 * sum && separate.outputs[0] < 0.001 * sum)
                {
                    blocksAlone[o] += 1.0;
                    levelAlone[o] += separate.outputs[o];
                    levelMixed[o] += mixed.outputs[0];
                }
        }
    }

    const auto name = [&] (size_t o) { return separate.instrument->getBus (false, (int) o)->getName(); };
    check (difference < 1.0e-6 * plainPower, "one mix is the same with the DAW's extra outputs on or off: " + juce::String (decibels (difference / (plainPower + 1.0e-12)), 1) + " dB");
    check (loudest < 1.01f, "no output goes over full scale: " + juce::String (loudest, 3));
    double apart = 0.0;
    for (size_t o = 1; o < count; ++o)
    {
        apart += heard[o];
        check (inMixed[o] == 0.0, name (o) + " is silent while the outputs are one mix");
        check (heard[o] > 0.01, name (o) + " comes out of its own output");
        if (blocksAlone[o] > 0.0)
        {
            const double change = decibels (levelAlone[o]) - decibels (levelMixed[o]);
            check (std::fabs (change) < 3.0, name (o) + " by itself is as loud as in the mix: " + juce::String (change, 1) + " dB");
        }
        else if (say)
            std::printf ("  -      %s never plays alone\n", name (o).toRawUTF8());
    }
    if (say)
        std::printf ("  -      left in the mix: %.1f dB under the sounds\n", decibels (heard[0] / apart));
    check (heard[0] < 0.1 * apart, "the sounds leave the mix: " + juce::String (decibels (heard[0] / apart), 1) + " dB");
    check (withFirstOff[1] == 0.0 && withFirstOff[0] > heard[0] + 0.3 * heard[1], name (1) + " stays in the mix while its output is off");
    for (size_t o = 2; o < count; ++o)
        check (std::fabs (decibels (withFirstOff[o]) - decibels (heard[o])) < 0.5, name (o) + " is not changed by another output being off");

    // ---- The switch goes with the project, not with a preset
    juce::MemoryBlock project;
    separate.instrument->getStateInformation (project);
    Played again (type, Played::allOn, false);
    again.instrument->setStateInformation (project.getData(), (int) project.getSize());
    check (again.instrument->usesSeparateOutputs(), "a project keeps SEPARATE");
    again.instrument->getPresets().loadFactory (1);
    check (again.instrument->usesSeparateOutputs(), "a preset leaves SEPARATE alone");
    mixed.instrument->getStateInformation (project);
    again.instrument->setStateInformation (project.getData(), (int) project.getSize());
    check (! again.instrument->usesSeparateOutputs(), "a project keeps MIX");
}

void checkTempo (const omega::rack::InstrumentType& type)
{
    Played played (type, Played::allOff, false);
    juce::RangedAudioParameter* sync = nullptr;
    float follows = 1.0f;
    for (const auto* id : { "hostSync", "sync", "clockSource", "syncSource", "tempoSource" }) // the DAW is the second choice of each
        if (auto* p = played.instrument->getState().getParameter (id); p != nullptr && sync == nullptr)
            sync = p, follows = p->convertTo0to1 (1.0f);
    if (sync == nullptr)
    {
        std::printf ("  -      it has no switch for whose tempo it goes by\n");
        return;
    }
    sync->setValueNotifyingHost (follows);
    played.play();
    check (played.instrument->followedTempo() == 133.0, "it shows the DAW's tempo: " + juce::String (played.instrument->followedTempo(), 1));
    played.song.bpm = 97.5;
    played.play();
    check (played.instrument->followedTempo() == 97.5, "and a change of it");
    sync->setValueNotifyingHost (0.0f);
    played.play();
    check (played.instrument->followedTempo() == 0.0, "on its own it shows its own");
}
} // namespace

int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI juceRuntime;
    say = argc > 2;
    const auto* type = argc > 1 ? omega::rack::findInstrument (argv[1]) : nullptr;
    if (type == nullptr)
    {
        std::printf ("No such instrument\n");
        return 1;
    }
    checkTempo (*type);
    if (type->create()->numSeparateOutputs() > 0)
        checkOutputs (*type);
    std::printf ("%s: %s\n", argv[1], passed ? "passed" : "FAILED");
    return passed ? 0 : 1;
}
