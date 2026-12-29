// Plaits needs the constants of the maths header by their old names, and that header may only be asked once.
#ifndef _USE_MATH_DEFINES
 #define _USE_MATH_DEFINES
#endif
#include "Audio/MacroOscillator.h"

// Plaits builds for a computer, and not for its own chip, with this name defined; nothing outside this file sees it.
#define TEST
#include "Audio/AddedModels.h"
#include "plaits/dsp/engine/additive_engine.h"
#include "plaits/dsp/engine/bass_drum_engine.h"
#include "plaits/dsp/engine/chord_engine.h"
#include "plaits/dsp/engine/fm_engine.h"
#include "plaits/dsp/engine/grain_engine.h"
#include "plaits/dsp/engine/hi_hat_engine.h"
#include "plaits/dsp/engine/modal_engine.h"
#include "plaits/dsp/engine/noise_engine.h"
#include "plaits/dsp/engine/particle_engine.h"
#include "plaits/dsp/engine/snare_drum_engine.h"
#include "plaits/dsp/engine/speech_engine.h"
#include "plaits/dsp/engine/string_engine.h"
#include "plaits/dsp/engine/swarm_engine.h"
#include "plaits/dsp/engine/virtual_analog_engine.h"
#include "plaits/dsp/engine/waveshaping_engine.h"
#include "plaits/dsp/engine/wavetable_engine.h"
#include "plaits/dsp/engine2/chiptune_engine.h"
#include "plaits/dsp/engine2/phase_distortion_engine.h"
#include "plaits/dsp/engine2/six_op_engine.h"
#include "plaits/dsp/engine2/string_machine_engine.h"
#include "plaits/dsp/engine2/virtual_analog_vcf_engine.h"
#include "plaits/dsp/engine2/wave_terrain_engine.h"
#include "plaits/dsp/envelope.h"
#include "plaits/dsp/fx/low_pass_gate.h"
#include "plaits/resources.h"
#include "stmlib/dsp/limiter.h"
#include "stmlib/utils/random.h"
#undef TEST

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace omega::grind
{
// One Plaits: every model, the inner envelope and the inner low-pass gate. Follows plaits/dsp/voice.cc, without the delay
// its trigger has there and with levels in place of its converter's whole numbers.
class MacroOscillator::Player
{
public:
    Player()
    {
        const auto add = [this] (Model m, plaits::Engine& engine, bool enveloped, float outGain, float auxGain)
        {
            engines[(size_t) m] = &engine;
            engine.post_processing_settings = { outGain, auxGain, enveloped };
        };
        add (virtualAnalog, analog, false, 0.8f, 0.8f);
        add (waveshaping, shaper, false, 0.7f, 0.6f);
        add (twoOperatorFm, fm, false, 0.6f, 0.6f);
        add (grains, grain, false, 0.7f, 0.6f);
        add (additive, harmonic, false, 0.8f, 0.8f);
        add (chords, chord, false, 0.8f, 0.8f);
        add (speech, voice, false, -0.7f, 0.8f);
        add (karplus, string, true, -1.0f, 0.8f);
        add (superSaw, saws, false, 0.7f, 0.7f);
        add (wavetable, tables, false, 0.6f, 0.6f);
        add (rain, swarm, false, -3.0f, 1.0f);
        add (noiseFilter, noise, false, -1.0f, -1.0f);
        add (dust, particles, false, -2.0f, 1.0f);
        add (modalStrings, modal, true, -1.0f, 0.8f);
        add (fmDrum, fmKick, true, 0.8f, 0.8f);
        add (bassDrum, kick, true, 0.8f, 0.8f);
        add (snareDrum, snare, true, 0.8f, 0.8f);
        add (hiHat, hats, true, 0.8f, 0.8f);
        add (cowbell, bell, true, 0.8f, 0.8f);
        add (toms, tom, true, 0.8f, 0.8f);
        add (resonantAnalog, analogVcf, false, 1.0f, 1.0f);
        add (phaseDistortion, distortion, false, 0.7f, 0.7f);
        for (auto m : { sixOperatorsOne, sixOperatorsTwo, sixOperatorsThree })
            add (m, sixOp, true, 1.0f, 1.0f);
        add (waveTerrain, terrain, false, 0.7f, 0.7f);
        add (stringMachine, ensemble, false, 0.8f, 0.8f);
        add (chiptune, chip, false, 0.5f, 0.5f);
        reset();
    }

    void reset()
    {
        stmlib::BufferAllocator allocator (memory.data(), memory.size());
        for (auto* e : engines)
        {
            allocator.Free(); // only one plays at a time, so they share it
            e->Init (&allocator);
        }
        for (auto* channel : { &first, &second })
        {
            channel->limiter.Init();
            channel->gate.Init();
        }
        decay.Init();
        lowPass.Init();
        note = 0.0f;
        model = -1;
        randomState = 0x21;
    }

    int playing() const noexcept { return model; }
    void choose (int m) noexcept
    {
        model = m;
        auto* e = engines[(size_t) m];
        e->LoadUserData (m >= sixOperatorsOne && m <= sixOperatorsThree ? plaits::fm_patches_table[m - sixOperatorsOne] : nullptr);
        e->Reset();
        first.limiter.Init();
        note = 0.0f;
    }

    void render (const Controls& c, bool struck, float* one, float* two) noexcept
    {
        stmlib::Random::Seed (randomState); // its random numbers are shared by all: each player keeps its own row of them
        if (struck)
        {
            decay.Trigger();
            if (! c.levelCabled)
                lowPass.Trigger();
        }
        const float shortFall = 200.0f * (float) blockSize / plaits::kSampleRate * stmlib::SemitonesToRatio (-96.0f * c.gateDecay);
        decay.Process (shortFall * 2.0f);

        plaits::EngineParameters p {};
        const bool takesStrikes = isStruck (model) || model == speech || c.pinged;
        p.trigger = takesStrikes ? (struck ? plaits::TRIGGER_RISING_EDGE : plaits::TRIGGER_LOW) | (c.gate ? plaits::TRIGGER_HIGH : plaits::TRIGGER_LOW)
                                 : plaits::TRIGGER_UNPATCHED;
        const float level = std::clamp (1.3f * c.level / (0.3f + std::fabs (c.level)), 0.0f, 1.0f);
        p.accent = c.levelCabled ? level : c.accent;
        p.harmonics = std::clamp (c.harmonics, 0.0f, 1.0f);

        float inner = 1.0f, innerForTimbre = 1.0f;
        if (model == speech)
        {
            inner = innerForTimbre = std::clamp (2.0f - p.harmonics * 6.0f, 0.0f, 1.0f);
            voice.set_prosody_amount (c.fmCabled ? 0.0f : c.fmAmount);
            voice.set_speed (c.morphCabled ? 0.0f : c.morphAmount);
        }
        else if (model == chiptune)
        {
            const bool own = c.pinged && ! c.timbreCabled;
            chip.set_envelope_shape (own ? c.timbreAmount : plaits::ChiptuneEngine::NO_ENVELOPE);
            innerForTimbre = own ? 0.0f : 1.0f;
        }
        const float env = decay.value(), wanted = std::clamp (c.note, -119.0f, 120.0f);
        note = note == 0.0f ? wanted : wanted; // the engines glide between blocks themselves
        p.note = moved (note, c.fmAmount, c.fmCabled ? c.fm : inner * env * env * 48.0f, -119.0f, 120.0f);
        p.timbre = moved (c.timbre, c.timbreAmount, c.timbreCabled ? c.timbreCv : innerForTimbre * env, 0.0f, 1.0f);
        p.morph = moved (c.morph, c.morphAmount, c.morphCabled ? c.morphCv : inner * env, 0.0f, 1.0f);

        auto* e = engines[(size_t) model];
        const auto& gains = e->post_processing_settings;
        bool enveloped = gains.already_enveloped;
        e->Render (p, one, two, (size_t) blockSize, &enveloped);

        const bool open = enveloped || ! (c.levelCabled || c.pinged);
        if (open)
            lowPass.Init();
        else
        {
            const float tail = 20.0f * (float) blockSize / plaits::kSampleRate * stmlib::SemitonesToRatio (-72.0f * c.gateDecay + 12.0f * c.gateColour) - shortFall;
            if (c.levelCabled)
                lowPass.ProcessLP (level, shortFall, tail, c.gateColour);
            else
                lowPass.ProcessPing (plaits::NoteToFrequency (p.note) * (float) blockSize * 2.0f, shortFall, tail, c.gateColour);
        }
        finish (first, gains.out_gain, open, one);
        finish (second, gains.aux_gain, open, two);
        randomState = stmlib::Random::state();
    }

private:
    struct Channel
    {
        stmlib::Limiter limiter;
        plaits::LowPassGate gate;
    };

    // A knob with its amount of modulation; the middle of the amount's travel is a little dead, as on the module.
    static float moved (float value, float amount, float by, float lowest, float highest) noexcept
    {
        amount *= 1.05f * std::max (std::fabs (amount) - 0.05f, 0.05f);
        return std::clamp (value + amount * by, lowest, highest);
    }
    void finish (Channel& channel, float gain, bool open, float* samples) noexcept
    {
        if (gain < 0.0f)
            channel.limiter.Process (-gain, samples, (size_t) blockSize);
        const float after = gain < 0.0f ? 1.0f : gain;
        if (! open)
            channel.gate.Process (after * lowPass.gain(), lowPass.frequency(), lowPass.hf_bleed(), samples, (size_t) blockSize);
        for (int i = 0; i < blockSize; ++i)
        {
            const float v = open ? samples[i] * after : samples[i];
            samples[i] = v > -1.0f && v < 1.0f ? v : v >= 1.0f ? 1.0f : v <= -1.0f ? -1.0f : 0.0f; // the converter's limits; no number is silence
        }
    }

    plaits::VirtualAnalogEngine analog;
    plaits::WaveshapingEngine shaper;
    plaits::FMEngine fm;
    plaits::GrainEngine grain;
    plaits::AdditiveEngine harmonic;
    plaits::ChordEngine chord;
    plaits::SpeechEngine voice;
    plaits::StringEngine string;
    SuperSaw saws;
    plaits::WavetableEngine tables;
    plaits::SwarmEngine swarm;
    plaits::NoiseEngine noise;
    plaits::ParticleEngine particles;
    plaits::ModalEngine modal;
    FmDrum fmKick;
    plaits::BassDrumEngine kick;
    plaits::SnareDrumEngine snare;
    plaits::HiHatEngine hats;
    Cowbell bell;
    Toms tom;
    plaits::VirtualAnalogVCFEngine analogVcf;
    plaits::PhaseDistortionEngine distortion;
    plaits::SixOpEngine sixOp;
    plaits::WaveTerrainEngine terrain;
    plaits::StringMachineEngine ensemble;
    plaits::ChiptuneEngine chip;
    std::array<plaits::Engine*, numModels> engines {};

    plaits::DecayEnvelope decay;
    plaits::LPGEnvelope lowPass;
    Channel first, second;
    alignas (16) std::array<std::byte, 65536> memory {}; // four times the module's: pointers are longer here
    float note = 0.0f;
    int model = -1;
    std::uint32_t randomState = 0x21;
};

MacroOscillator::MacroOscillator()
{
    for (auto& p : players)
        p = std::make_unique<Player>();
    prepare (96000.0);
}
MacroOscillator::~MacroOscillator() = default;

void MacroOscillator::prepare (double engineSampleRate)
{
    for (auto& p : players)
        p->reset();
    active = 0;
    fade = 1.0f;
    gateWas = struck = false;
    for (auto& h : history)
        h.fill (0.0f);
    written = 0;
    ahead = 0.0;
    step = (double) plaits::kCorrectedSampleRate / engineSampleRate;

    // A windowed sinc (Kaiser), flat over what we hear and 80 dB down where its mirror image begins.
    constexpr double pi = 3.141592653589793, beta = 8.0;
    const auto bessel = [] (double x) { double sum = 1.0, term = 1.0; for (int k = 1; k < 30; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; } return sum; };
    for (int phase = 0; phase <= phases; ++phase)
    {
        double sum = 0.0;
        auto& row = kernel[(size_t) phase];
        for (int t = 0; t < taps; ++t)
        {
            const double x = (double) t - (taps / 2 - 1) - (double) phase / phases, across = x / (taps / 2);
            const double window = std::fabs (across) >= 1.0 ? 0.0 : bessel (beta * std::sqrt (1.0 - across * across)) / bessel (beta);
            const double sinc = std::fabs (x) < 1.0e-9 ? 1.0 : std::sin (pi * x) / (pi * x);
            row[(size_t) t] = (float) (sinc * window);
            sum += sinc * window;
        }
        for (auto& v : row)
            v = (float) (v / sum);
    }
}

void MacroOscillator::renderBlock (const Controls& c) noexcept
{
    const int wanted = std::clamp (c.model, 0, (int) numModels - 1);
    if (players[(size_t) active]->playing() < 0)
        players[(size_t) active]->choose (wanted);
    else if (players[(size_t) active]->playing() != wanted && fade >= 1.0f)
    {
        active = 1 - active;
        players[(size_t) active]->choose (wanted);
        fade = 0.0f;
    }

    std::array<std::array<float, 2 * blockSize>, 4> made {}; // some models write past the block's end
    players[(size_t) active]->render (c, struck, made[0].data(), made[1].data());
    if (fade < 1.0f)
        players[(size_t) (1 - active)]->render (c, false, made[2].data(), made[3].data());
    struck = false;
    for (int i = 0; i < blockSize; ++i)
    {
        fade = std::min (1.0f, fade + 1.0f / 240.0f); // 5 ms
        for (size_t channel = 0; channel < 2; ++channel)
        {
            const float v = fade * made[channel][(size_t) i] + (1.0f - fade) * made[channel + 2][(size_t) i];
            history[channel][(size_t) written] = history[channel][(size_t) (written + historySize)] = v;
        }
        written = (written + 1) % historySize;
    }
}

MacroOscillator::Pair MacroOscillator::next (const Controls& c) noexcept
{
    struck = struck || (c.gate && ! gateWas);
    gateWas = c.gate;
    if (ahead < 1.0)
    {
        renderBlock (c);
        ahead += blockSize;
    }
    ahead -= step;

    // The reading place is `ahead` samples behind the newest one, and the kernel reaches half its length either side.
    const double place = (double) (written + 2 * historySize - taps) - ahead;
    const auto whole = (int) std::floor (place);
    const double part = (place - whole) * phases;
    const auto row = (size_t) part;
    const float between = (float) (part - (double) row);
    const auto start = (size_t) (whole % historySize);
    const auto &a = kernel[row], &b = kernel[row + 1];
    Pair out;
    for (size_t t = 0; t < taps; ++t)
    {
        const float weight = a[t] + between * (b[t] - a[t]);
        out.one += weight * history[0][start + t];
        out.two += weight * history[1][start + t];
    }
    return out;
}
} // namespace omega::grind
