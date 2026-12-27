#pragma once

#include "Audio/Rd8Params.h"
#include "Audio/Rd8Voices.h"
#include "Sequencer/Rd8Patterns.h"

#include <Audio/DesignerEngine.h>
#include <Audio/Noise.h>

#include <array>

namespace omega::rd8
{
struct Settings : DesignerSettings<numKnobs>
{
    std::array<bool, numSwitches> switches {}; // a conga for a tom, claves for the rim shot, maracas for the clap
};

// An analogue drum machine: every voice is its circuit's arithmetic (docs/rd8/design.md), played and mixed by the family's
// shared DesignerEngine. No JUCE here: the processor feeds it settings and MIDI and calls tick() once per sample at twice the
// host rate.
class Rd8Engine : public DesignerEngine<numKnobs, numVoices>
{
public:
    using Settings = rd8::Settings;

    Rd8Engine();

    void prepare (double engineSampleRate);
    void setSettings (const Settings& s) noexcept
    {
        panel = s;
        setShared (s);
    }
    void noteOn (int midiNote, float velocity01) noexcept;
    float tick() noexcept;

    static int voiceOfNote (int midiNote) noexcept; // -1 for a note that is none of ours

private:
    void strike (int voice, float strength, float hardness) noexcept override;

    Settings panel;
    BassDrum bass;
    SnareDrum snareDrum;
    std::array<Tom, 3> toms;
    Rim rim;
    Hands hands;
    Cowbell bell;
    Cymbal crash;
    Hats hats;
    Metal metal;
    WhiteNoise noise;
    OnePole noiseTop;
    Filter darkNoise;
    float noiseVolts = 0.1f;
    std::array<Smoother, numSwitches> quiet; // of a strip while it changes instruments
};
} // namespace omega::rd8
