#pragma once

#include "Audio/FmVoices.h"
#include "Audio/VolcaFmParams.h"

#include <Audio/Effects/Chorus.h>
#include <Audio/Effects/Reverb.h>
#include <Audio/RateConverter.h>
#include <Audio/Smoother.h>
#include <Audio/StereoSample.h>
#include <Audio/SwitchFade.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/Arpeggiator.h>
#include <Sequencer/NoteLines.h>

namespace omega::volcafm
{
// The panel, read from the host's parameters once per block.
struct Settings
{
    std::array<float, numKnobs> knobs {}; // in their own units
    int sequence = 0, program = 0;
    MotionSequencer::Settings steps;
    int voiceMode = poly;
    bool chorus = false, reverb = false, arp = false, transposeByNotes = false;
};

enum Input { inSync, numInputs };
enum Output { outSync, outMix, numOutputs };

// Six voices of six operators, their programs, an arpeggiator, a chorus and a reverb, with the family's sequencer of up to six
// notes a step. No JUCE here: the processor feeds it settings and MIDI and calls tick() once per sample at twice the host rate.
class VolcaFmEngine
{
public:
    VolcaFmEngine();
    static PatchBay makePatchBay();

    void prepare (double engineSampleRate);
    void setSettings (const Settings&) noexcept;

    PatchBay& patchBay() noexcept { return bay; }
    MotionSequencer& motionSequencer() noexcept { return sequence; }
    DrumSequencer& sequencer() noexcept { return sequence.patterns(); }
    StepNotes& notes() noexcept { return stepNotes; }
    ProgramBank& programs() noexcept { return bank; }

    void noteOn (int note, int velocityOfKey) noexcept { lines.press (*this, 0, note, velocityOfKey); }
    void noteOff (int note) noexcept { lines.release (*this, note); }
    void allNotesOff() noexcept;
    void setBend (float semitones) noexcept { bend = semitones; }

    StereoSample tick() noexcept;
    bool isSounding (int note) const noexcept { return voices.isGated (note); }

private:
    friend class NoteLines<1>;
    void begin (int line, const StepNotePlayer::Event&, bool byHand) noexcept;
    void end (int line, int note) noexcept;
    void strike (int note, int velocityOfNote) noexcept;
    void arpeggiate (bool onStep) noexcept;
    void renderBlock() noexcept;
    void emptyChorus() noexcept;
    void readProgram() noexcept;
    int now (int knob) const noexcept { return valueAt (knob, sequence.knob (0, knob, shareOf (knob, settings.knobs[(size_t) knob]))); }

    PatchBay bay;
    Settings settings;
    MotionSequencer sequence { numSequences, 1, numMotionKnobs, 1u << modAttack | 1u << modDecay | 1u << carAttack | 1u << carDecay | 1u << lfoRate | 1u << lfoDepth };
    StepNotes stepNotes { numSequences, 1, numVoices };
    NoteLines<1> lines { sequence, stepNotes };

    ProgramBank bank;
    FmVoices voices;
    std::uint32_t bankSeen = 0;
    int programSeen = -1;
    Program program {};

    HeldKeys held;             // the notes down, for a single line of them and for the arpeggiator
    std::array<std::uint8_t, 128> strength {}; // how hard each was struck
    Arpeggiator arp;
    Random random { 0x51F0u };
    double arpPlace = 0.0;     // through the note it is on; 1 is the next one
    int arpNote = -1;
    bool arpWaits = true;      // it has no keys, so the next one starts it at once
    std::int64_t stepsSince = -1;

    Chorus chorus;
    Reverb room;
    SwitchFade chorusSwitch, chorusEntry, reverbSwitch; // the entry lets the sound into an empty chorus
    Smoother chorusAmount, reverbAmount, loudness;
    RateConverter<2> converter;
    int roomBlocks = 0;        // that the reverb still has something to give
    float bend = 0.0f;
    double sampleRate = 96000.0;
};
} // namespace omega::volcafm
