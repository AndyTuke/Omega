#pragma once

// The bass line machines driven as a host drives them: the same checks for both. Include from a program of its own.

#include "Plugin/BassLineProcessor.h"
#include "UI/PanelEditor.h"

#include "Tests/TestSupport.h"

#include <cmath>
#include <memory>

namespace
{
int failures = 0;
}

namespace omega::bassline::tests
{
constexpr double rate = 48000.0;
constexpr int block = 512;

inline void set (BassLineProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

inline float run (BassLineProcessor& p, int blocks = 1)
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

template <class Processor>
std::unique_ptr<Processor> make()
{
    auto p = std::make_unique<Processor>();
    p->prepareToPlay (rate, block);
    run (*p);
    return p;
}

inline void pressStart (BassLineProcessor& p)
{
    set (p, ids::start, 1.0f);
    run (p);
    set (p, ids::start, 0.0f);
    run (p);
}

inline void tap (BassLineProcessor& p, int key)
{
    p.press (key);
    p.release (key);
    run (p);
}

// A pattern written with the panel's keys is in the project, and the project loads standing still.
template <class Processor>
void aWrittenPatternIsSaved()
{
    auto a = make<Processor>();
    set (*a, "group", 6.0f);
    set (*a, "mode", (float) patternWrite);
    run (*a);
    tap (*a, keyPitch);
    CHECK (! a->keysChoosePatterns());
    tap (*a, 3);
    tap (*a, 7);
    tap (*a, keyAccent);
    tap (*a, keyPitch);
    tap (*a, keyFunction);
    tap (*a, keyTime);
    tap (*a, keyDown);
    tap (*a, keyUp);
    tap (*a, keyDown);
    run (*a, 2);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);

    auto b = std::make_unique<Processor>();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    b->prepareToPlay (rate, block);
    CHECK (run (*b, 60) < 1.0e-3f && b->playingStep() < 0);
    const auto p = b->savedMemory().patterns[3][0];
    CHECK (p.notes[0].key == 3 && p.notes[1].key == 7 && p.notes[1].accent == 1);
    CHECK (p.times[0] == Time::note && p.times[1] == Time::tie && p.times[2] == Time::note && p.times[3] == Time::rest);

    // A factory sound is only a sound: what was written stays. Init is a new machine.
    b->getPresets().loadFactory (1);
    run (*b, 2);
    CHECK (b->savedMemory().patterns[3][0].notes[1].key == 7);
    b->getPresets().loadInit();
    run (*b, 2);
    CHECK (b->savedMemory().patterns[3][0].notes[1].key != 7);

    // A project from before a track could have a sign: three empty bytes stand where the signs are now.
    juce::ValueTree state (a->getState().state.getType());
    a->writeExtraState (state);
    juce::MemoryBlock now;
    now.fromBase64Encoding (state.getProperty ("patterns").toString());
    const std::uint32_t first = 1;
    now.copyFrom (&first, 0, sizeof (first));
    now.setSize (now.getSize() - 4);
    state.setProperty ("patterns", now.toBase64Encoding(), nullptr);
    auto old = make<Processor>();
    old->readExtraState (state);
    run (*old, 2);
    CHECK (old->savedMemory().patterns[3][0].notes[1].key == 7 && old->savedMemory().signs[0] == 0 && old->savedMemory().version == 2);
}

// The lights the panel shows, and the keys that are the pattern parameter's.
template <class Processor>
void theLightsFollow()
{
    auto p = make<Processor>();
    set (*p, "clockSource", 0.0f);
    set (*p, "pattern", 9.0f);
    run (*p);
    CHECK (p->keysChoosePatterns());
    CHECK ((p->lights (true) >> whiteKeys[1] & 1u) == 1 && (p->lights (false) >> whiteKeys[1] & 1u) == 0 && (p->lights (true) >> lightSlide & 1u) == 1);
    pressStart (*p);
    run (*p, 20);
    CHECK ((p->lights (true) >> lightStart & 1u) == 1 && p->playingStep() >= 0);
}

template <class Processor>
void everyPresetPlays (const std::vector<omega::FactoryPreset>& presets)
{
    for (const auto& preset : presets)
    {
        auto p = make<Processor>();
        for (const auto& [id, value] : preset.values)
            set (*p, id, value);
        set (*p, "clockSource", 0.0f);
        const float before = run (*p, 40);
        pressStart (*p);
        const float during = run (*p, 400);
        CHECK (before < 2.0e-3f && during > 0.05f && during < 1.0f);
        if (before >= 2.0e-3f || during <= 0.05f || during >= 1.0f)
            std::printf ("  %s: %.4f standing still, %.3f playing\n", preset.name, (double) before, (double) during);
    }
}

template <class Processor>
void nothingOverlaps()
{
    auto p = make<Processor>();
    std::unique_ptr<juce::AudioProcessorEditor> window (p->createEditor());
    auto* editor = dynamic_cast<omega::ui::PanelEditor*> (window.get());
    CHECK (editor != nullptr && editor->overlaps().isEmpty());
    if (editor != nullptr)
        for (const auto& o : editor->overlaps())
            std::printf ("overlap: %s\n", o.toRawUTF8());
}

template <class Processor>
int runAll (const char* name, const std::vector<omega::FactoryPreset>& presets)
{
    const juce::ScopedJuceInitialiser_GUI juceIsUp;
    aWrittenPatternIsSaved<Processor>();
    theLightsFollow<Processor>();
    everyPresetPlays<Processor> (presets);
    nothingOverlaps<Processor>();
    if (failures == 0)
        std::printf ("All %s processor tests passed\n", name);
    return failures == 0 ? 0 : 1;
}
} // namespace omega::bassline::tests
