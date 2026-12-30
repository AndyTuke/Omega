// Unit tests for the V-Sample driven as a host drives it. Run by CTest.

#include "Plugin/VSampleFactoryPresets.h"
#include "Plugin/VSampleProcessor.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::vsample;
constexpr double rate = 48000.0;
constexpr int block = 512;

void set (VSampleProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

float get (VSampleProcessor& p, const juce::String& id)
{
    auto* parameter = p.getState().getParameter (id);
    return parameter->convertFrom0to1 (parameter->getValue());
}

float run (VSampleProcessor& p, int blocks = 1)
{
    float loudest = 0.0f;
    for (int i = 0; i < blocks; ++i)
    {
        juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), block);
        juce::MidiBuffer midi;
        p.processBlock (b, midi);
        loudest = std::max (loudest, b.getMagnitude (0, block));
    }
    return loudest;
}

std::unique_ptr<VSampleProcessor> make()
{
    auto p = std::make_unique<VSampleProcessor>();
    p->setCanSyncToHost (false);
    set (*p, "run", 0.0f);
    p->prepareToPlay (rate, block);
    run (*p);
    return p;
}

// Choosing a sequence shows its knobs, and a knob turned belongs to the sequence shown.
void knobsFollowTheSequence()
{
    auto p = make();
    set (*p, "p3Level", 0.25f);
    run (*p);
    CHECK (std::abs (p->memory().knob (0, 2, level) - 0.25f) < 1.0e-3f);
    CHECK (p->memory().knob (1, 2, level) == 1.0f);

    set (*p, "sequence", 1.0f);
    run (*p, 2);
    p->showNow();
    CHECK (p->shownSequence() == 1);
    CHECK (get (*p, "p3Level") == 1.0f);
    run (*p, 2);
    CHECK (std::abs (p->memory().knob (0, 2, level) - 0.25f) < 1.0e-3f); // showing another did not touch it
    set (*p, "p3Speed", 12.0f);
    run (*p);
    CHECK (std::abs (p->memory().knob (1, 2, speed) - 12.0f) < 0.01f && p->memory().knob (0, 2, speed) == 0.0f);

    set (*p, "sequence", 0.0f);
    run (*p, 2);
    p->showNow();
    CHECK (std::abs (get (*p, "p3Level") - 0.25f) < 1.0e-3f && get (*p, "p3Speed") == 0.0f);
}

omega::SampleBank::Values tone()
{
    omega::SampleBank::Values v (20000);
    for (size_t i = 0; i < v.size(); ++i)
        v[i] = (std::int16_t) std::lround (12000.0 * std::sin (0.12 * (double) i));
    return v;
}

// Everything a player can change comes back from a project: steps, knobs of every sequence, songs, motion and own sounds.
void projectsKeepEverything()
{
    const auto file = juce::File::createTempFile (".wav");
    {
        const auto values = tone();
        juce::AudioBuffer<float> b (1, (int) values.size());
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.setSample (0, i, (float) values[(size_t) i] / 32768.0f);
        std::unique_ptr<juce::OutputStream> out = file.createOutputStream();
        juce::WavAudioFormat wav;
        auto writer = wav.createWriterFor (out, juce::AudioFormatWriterOptions().withSampleRate (44100.0).withNumChannels (1).withBitsPerSample (16));
        CHECK (writer != nullptr && writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()));
    }

    auto a = make();
    set (*a, "p2Sample", 41.0f);
    set (*a, "p2HiCut", 0.5f);
    a->sequencer().setHit (3, 1, 7, true);
    a->sequencer().setSkipped (3, 9, true);
    a->memory().setKnob (4, 9, pan, -0.5f);
    a->memory().setMove (3, 1, hiCut, 7, 90);
    a->memory().setSong (2, { 3, 4, 4 });
    CHECK (a->loadSample (41, file).wasOk());
    CHECK (a->hasOwnSample (41));
    run (*a, 2);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);

    auto b = make();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    run (*b, 2);
    b->showNow();
    CHECK (get (*b, "p2Sample") == 41.0f && std::abs (get (*b, "p2HiCut") - 0.5f) < 1.0e-3f);
    CHECK (b->sequencer().pattern (3) == a->sequencer().pattern (3));
    for (int s = 0; s < numSequences; ++s)
        for (int p = 0; p < numParts; ++p)
            CHECK (b->memory().sound (s, p) == a->memory().sound (s, p));
    CHECK (b->memory().song (2) == a->memory().song (2));
    CHECK (b->hasOwnSample (41) && b->sampleName (41) == a->sampleName (41));

    // The same sound, sample for sample, from both; and the machine's own again once it is cleared.
    const auto hear = [] (VSampleProcessor& p)
    {
        p.hitPad (1);
        std::vector<float> out;
        for (int i = 0; i < 20; ++i)
        {
            juce::AudioBuffer<float> buffer (p.getTotalNumOutputChannels(), block);
            juce::MidiBuffer midi;
            p.processBlock (buffer, midi);
            out.insert (out.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + block);
        }
        return out;
    };
    const auto fromA = hear (*a), fromB = hear (*b);
    float loudest = 0.0f, apart = 0.0f;
    for (size_t i = 0; i < fromA.size(); ++i)
    {
        loudest = std::max (loudest, std::abs (fromA[i]));
        apart = std::max (apart, std::abs (fromA[i] - fromB[i]));
    }
    CHECK (loudest > 0.02f && apart < 1.0e-3f);
    // What is changed after loading is what the next save has.
    b->memory().setKnob (6, 3, level, 0.125f);
    b->clearSample (41);
    run (*b, 2);
    juce::MemoryBlock again;
    b->getStateInformation (again);
    a->setStateInformation (again.getData(), (int) again.getSize());
    CHECK (a->memory().knob (6, 3, level) == 0.125f && ! a->hasOwnSample (41));
    a->setStateInformation (saved.getData(), (int) saved.getSize());
    b->showNow();
    CHECK (! b->hasOwnSample (41) && b->sampleName (41) != a->sampleName (41));

    CHECK (a->loadSample (5, juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("omega-no-such-file.wav")).failed());
    file.deleteFile();
}

// Resampling keeps the length and the level, and lets nothing fold back.
void soundsKeepTheirPitch()
{
    const auto sine = [] (double hz, double at)
    {
        std::vector<float> v ((size_t) at);
        for (size_t i = 0; i < v.size(); ++i)
            v[i] = 0.5f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * hz * (double) i / at);
        return v;
    };
    const auto level = [] (const std::vector<float>& v)
    {
        double sum = 0.0;
        for (const float x : v)
            sum += (double) (x * x);
        return std::sqrt (sum / (double) v.size());
    };
    const auto kept = omega::SampleBank::resampled (sine (1000.0, 96000.0), 96000.0, 31250.0);
    CHECK (std::abs ((int) kept.size() - 31250) <= 2);
    CHECK (std::abs (level (kept) - 0.3535) < 0.01);
    CHECK (level (omega::SampleBank::resampled (sine (22000.0, 96000.0), 96000.0, 31250.0)) < 0.005);
}

// A save loaded and saved again is the same, also when a host set the knobs and no sound has been made since.
void savingTwiceIsTheSame()
{
    auto p = make();
    juce::Random random (3);
    for (auto* parameter : p->getParameters())
        if (auto* knob = dynamic_cast<juce::RangedAudioParameter*> (parameter); knob != nullptr && ! knob->isDiscrete())
            knob->setValueNotifyingHost (random.nextFloat());
    const auto saved = [&p]
    {
        juce::MemoryBlock data;
        p->getStateInformation (data);
        return data;
    };
    const auto first = saved();
    p->setStateInformation (first.getData(), (int) first.getSize());
    const auto second = saved();
    CHECK (first == second);
    if (! (first == second))
        for (const auto* m : { &first, &second })
            juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (m == &first ? "vsample-first.xml" : "vsample-second.xml").replaceWithData (m->getData(), m->getSize());
}

void everyPresetPlays()
{
    for (int i = 0; i < (int) factoryPresets().size(); ++i)
    {
        auto p = make();
        p->getPresets().loadFactory (i);
        run (*p, 4);
        set (*p, "run", 1.0f);
        const float loudest = run (*p, 400);
        CHECK (loudest > 0.03f && loudest < 1.0f);
        if (loudest <= 0.03f || loudest >= 1.0f)
            std::printf ("  %s: %.3f\n", factoryPresets()[(size_t) i].name, (double) loudest);
    }
}

void nothingOverlaps()
{
    auto p = make();
    std::unique_ptr<juce::AudioProcessorEditor> window (p->createEditor());
    auto* editor = dynamic_cast<omega::ui::PanelEditor*> (window.get());
    CHECK (editor != nullptr && editor->overlaps().isEmpty());
    if (editor != nullptr)
        for (const auto& o : editor->overlaps())
            std::printf ("overlap: %s\n", o.toRawUTF8());
}
} // namespace

int main()
{
    const juce::ScopedJuceInitialiser_GUI juceIsUp;
    knobsFollowTheSequence();
    projectsKeepEverything();
    soundsKeepTheirPitch();
    savingTwiceIsTheSame();
    everyPresetPlays();
    nothingOverlaps();
    if (failures == 0)
        std::printf ("All V-Sample processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
