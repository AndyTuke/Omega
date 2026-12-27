#pragma once

#include "Audio/Rd9Metal.h"
#include "Audio/Rd9Params.h"
#include "Audio/Rd9Voices.h"
#include "Sequencer/Rd9Patterns.h"

#include <Audio/DesignerEngine.h>
#include <Audio/Noise.h>

#include <array>

namespace omega::rd9
{
using Settings = DesignerSettings<numKnobs>;

// A drum machine half circuits and half recordings: the drums are their circuits' arithmetic, the cymbals our own recordings
// played as the original plays its chips (docs/rd9/design.md). The family's shared DesignerEngine plays and mixes them. No JUCE
// here: the processor feeds it settings and MIDI and calls tick() once per sample at twice the host rate.
class Rd9Engine : public DesignerEngine<numKnobs, numVoices>
{
public:
    Rd9Engine();

    void prepare (double engineSampleRate);
    void setSettings (const Settings& s) noexcept { setShared (s); }
    void noteOn (int midiNote, float velocity01) noexcept;
    float tick() noexcept;

    static int voiceOfNote (int midiNote) noexcept; // -1 for a note that is none of ours

private:
    void strike (int voice, float strength, float hardness) noexcept override;

    const Recordings& chips;
    BassDrum bass;
    SnareDrum snareDrum;
    std::array<Tom, 3> toms;
    Rim rim;
    Hands hands;
    std::array<Recorded, 4> metal; // closed, open, crash, ride
    WhiteNoise noise;
    OnePole noiseTop;
    float noiseVolts = 0.1f;
};
} // namespace omega::rd9
