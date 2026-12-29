#pragma once

#include <array>
#include <memory>

namespace omega::grind
{
// The oscillator's sounds, in the order its lamps have them: ten in bank A, ten in bank B, eight in bank C.
enum Model
{
    virtualAnalog, waveshaping, twoOperatorFm, grains, additive, chords, speech, karplus, superSaw, wavetable,
    rain, noiseFilter, dust, modalStrings, fmDrum, bassDrum, snareDrum, hiHat, cowbell, toms,
    resonantAnalog, phaseDistortion, sixOperatorsOne, sixOperatorsTwo, sixOperatorsThree, waveTerrain, stringMachine, chiptune,
    numModels
};
inline constexpr int modelsPerBank = 10, numBanks = 3;
constexpr int modelsIn (int bank) { return bank == 2 ? numModels - 2 * modelsPerBank : modelsPerBank; }
// Physical and percussion models, which sound when they are struck and die away by themselves.
constexpr bool isStruck (int m) { return m == karplus || (m >= modalStrings && m <= toms) || (m >= sixOperatorsOne && m <= sixOperatorsThree); }

// The digital oscillator with many sounds: Mutable Instruments' Plaits (Emilie Gillet, MIT licence, ThirdParty/plaits), with
// four more sounds the original has added. Like the module it is based on it runs at 47872 Hz and reads its controls every
// twelfth sample; what comes out is brought to the engine's rate. Changing the model crossfades between two of it.
class MacroOscillator
{
public:
    struct Controls
    {
        int model = virtualAnalog;
        float note = 60.0f;                                  // a MIDI note, with any fraction
        float harmonics = 0.5f, timbre = 0.5f, morph = 0.5f; // 0 to 1
        float fmAmount = 0.0f, timbreAmount = 0.0f, morphAmount = 0.0f;        // -1 to 1: how much of what follows is let in
        bool fmCabled = false, timbreCabled = false, morphCabled = false;      // with no cable the inner envelope is let in
        float fm = 0.0f, timbreCv = 0.0f, morphCv = 0.0f;                      // semitones, and shares of the knob's travel
        bool gate = false;                                                     // rising, it strikes and starts the inner envelope
        bool pinged = false;      // the inner low-pass gate opens at each strike (a cable in its trigger socket)
        bool levelCabled = false; // or it follows this level
        float level = 0.0f, accent = 0.8f;
        float gateDecay = 0.5f, gateColour = 0.5f; // the inner low-pass gate's ringing, and how far it is a plain amplifier
    };
    struct Pair { float one = 0.0f, two = 0.0f; };

    MacroOscillator();
    ~MacroOscillator();

    void prepare (double engineSampleRate);
    Pair next (const Controls&) noexcept; // one sample at the engine's rate

private:
    class Player;
    void renderBlock (const Controls&) noexcept;

    static constexpr int blockSize = 12, taps = 32, phases = 256, historySize = 64;
    static_assert (historySize >= taps + 2 * blockSize);
    std::array<std::unique_ptr<Player>, 2> players;
    int active = 0;
    float fade = 1.0f; // of the active one over the other
    bool gateWas = false, struck = false;

    // The last samples the players made, twice over so that any run of them is in one piece; and a low-pass for reading between them.
    std::array<std::array<float, 2 * historySize>, 2> history {};
    std::array<std::array<float, taps>, phases + 1> kernel {};
    int written = 0;           // the next place in history
    double ahead = 0.0, step = 0.5; // how many samples are made beyond the reading place; how far that moves
};
} // namespace omega::grind
