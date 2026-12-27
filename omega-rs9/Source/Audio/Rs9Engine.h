#pragma once

#include "Audio/Rs9Params.h"

#include <Audio/DesignerEngine.h>
#include <Audio/Smoother.h>
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/PulseSteps.h>

#include <array>

namespace omega::rs9
{
struct Settings : DesignerSettings<numKnobs>
{
    int syncRate = 0;                    // of syncRates: pulses to the quarter note at SYNC IN, 0 a pulse a step
    int triggerTime = usualTriggerTime;
    bool playsCv = true;                 // CV OUT follows what the pattern has recorded
};

// The sockets: TRIG 1 to 10, ACC 1 to 10, then these.
enum Output { firstTrigger = 0, firstAccent = numTracks, outSync = 2 * numTracks, outCv, numOutputs };
enum Input { inSync, inReset, numInputs };

// The RD-9's sequencer with sockets in place of its drums (docs/rs9/design.md): ten tracks of triggers and accents, a
// voltage that can be recorded into the pattern, and a note for each track. The family's shared DesignerEngine plays the
// patterns. No JUCE here: the processor feeds it settings and MIDI and calls tick() once per sample at twice the host rate.
class Rs9Engine : public DesignerEngine<numKnobs, numTracks>
{
public:
    Rs9Engine();
    using Settings = rs9::Settings; // more than the base's
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&) noexcept;
    void noteOn (int midiNote, float velocity01) noexcept; // plays the track with that note, on its sockets only
    void tick() noexcept;

    // What a track is sending as notes. strike changes at each new one.
    struct Sent { int note = -1; bool accented = false; unsigned strike = 0; };
    const Sent& sent (int track) const noexcept { return notes[(std::size_t) track]; }
    bool isHigh (int track) const noexcept { return pulses[(std::size_t) track].left > 0; }
    float cvLevel() const noexcept { return cvTarget; } // 0 to 1
    bool isFollowingTrigger() const noexcept { return external; }

private:
    void strike (int track, float strength, float hardness) noexcept override;

    struct Pulse { int left = 0, length = 0; bool accented = false; }; // high for the last `length` samples of what is left

    Settings more;
    std::array<Sent, numTracks> notes {};
    std::array<Pulse, numTracks> pulses {};
    Smoother cvMove;
    float cvTarget = 1.0f, knobWas = 1.0f;
    int cvStep = -1;
    bool knobIsKnown = false;
    std::uint32_t fromMidi = 0; // a bit for each track struck by a note that came in, which is not sent out again
    EdgeDetector syncEdge, resetEdge;
    PulseSteps syncSteps;
};
} // namespace omega::rs9
