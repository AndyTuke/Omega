#pragma once

// The four sounds the original has and Plaits has not. They take Plaits' own interface, so this is only for
// MacroOscillator.cpp to include. The original's are secret: these are made from what its manual says of each knob.

#include "plaits/dsp/engine/engine.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace omega::grind
{
inline float hertzShare (float midiNote) noexcept { return std::min (0.25f, plaits::NoteToFrequency (midiNote)); } // cycles per sample
inline float share (float seconds) noexcept { return 1.0f - std::exp (-1.0f / (seconds * plaits::kCorrectedSampleRate)); }
inline bool isStrike (const plaits::EngineParameters& p) noexcept { return (p.trigger & plaits::TRIGGER_RISING_EDGE) != 0; }

struct AddedModel : plaits::Engine
{
    void LoadUserData (const uint8_t*) override {}
    static float noise (std::uint32_t& state) noexcept
    {
        state = state * 1664525u + 1013904223u;
        return (float) (std::int32_t) state / 2147483648.0f;
    }
};

// Seven saws and a sub-oscillator. TIMBRE brings the saws in two by two, HARMONICS spreads them apart, MORPH is the sub's
// level. OUT 2 has the outer saws alone.
class SuperSaw : public AddedModel
{
public:
    void Init (stmlib::BufferAllocator*) override { Reset(); }
    void Reset() override
    {
        for (size_t i = 0; i < phase.size(); ++i)
            phase[i] = std::fmod (0.377f * (float) (i * i + 1), 1.0f);
        sub = 0.0f;
    }
    void Render (const plaits::EngineParameters& p, float* out, float* aux, size_t size, bool*) override
    {
        static constexpr std::array<float, 7> places { 0.0f, -0.11002313f, 0.10745242f, -0.06288439f, 0.06216538f, -0.01952356f, 0.01991221f }; // Szabo, How to Emulate the Super Saw, 2010
        const float f0 = hertzShare (p.note), wide = p.harmonics * p.harmonics * 1.0f + 0.02f * p.harmonics;
        std::array<float, 7> level {}, moves {};
        for (size_t i = 0; i < phase.size(); ++i)
        {
            const float pair = (float) ((7 - (int) i) / 2); // the inner ones come in first
            level[i] = i == 0 ? 0.36f : 0.22f * std::clamp (p.timbre * 3.2f - (pair - 1.0f), 0.0f, 1.0f);
            moves[i] = std::min (0.45f, f0 * (1.0f + places[i] * wide));
        }
        for (size_t n = 0; n < size; ++n)
        {
            float inner = 0.0f, outer = 0.0f;
            for (size_t i = 0; i < phase.size(); ++i)
            {
                phase[i] += moves[i];
                if (phase[i] >= 1.0f)
                    phase[i] -= 1.0f;
                (i == 0 ? inner : outer) += level[i] * (2.0f * phase[i] - 1.0f - corner (phase[i], moves[i]));
            }
            sub += 0.5f * f0;
            if (sub >= 1.0f)
                sub -= 1.0f;
            const float square = (sub < 0.5f ? 1.0f : -1.0f) + corner (sub, 0.5f * f0) - corner (sub < 0.5f ? sub + 0.5f : sub - 0.5f, 0.5f * f0);
            const float low = 0.5f * p.morph * square;
            out[n] = inner + outer + low;
            aux[n] = 1.3f * outer + low;
        }
    }

private:
    static float corner (float t, float dt) noexcept // PolyBLEP: rounds the jump at 0
    {
        if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }
    std::array<float, 7> phase {};
    float sub = 0.0f;
};

// A swept sine that can bend itself, after the drum of Peaks (Mutable Instruments, MIT licence). TIMBRE is how far the pitch
// falls, HARMONICS goes from a clean sine through self-modulation and overdrive to noise, MORPH is the decay. OUT 2 is a
// two-operator drum struck the same way.
class FmDrum : public AddedModel
{
public:
    void Init (stmlib::BufferAllocator*) override { Reset(); }
    void Reset() override { phase = carrier = amp = sweep = click = last = low = 0.0f; }
    void Render (const plaits::EngineParameters& p, float* out, float* aux, size_t size, bool*) override
    {
        if (isStrike (p))
        {
            wanted = 0.4f + 0.6f * p.accent;
            rising = true;
            sweep = click = 1.0f;
            phase = 0.25f * p.timbre * (amp < 0.01f ? 1.0f : 0.0f) + (amp < 0.01f ? 0.0f : phase);
        }
        const float f0 = hertzShare (p.note);
        const float fall = share (0.02f * std::exp2 (6.5f * p.morph)), sweepFall = share (0.008f * std::exp2 (3.5f * p.morph)), clickFall = share (0.004f), rise = share (0.0004f);
        const float itself = 0.35f * std::clamp (2.5f * p.harmonics, 0.0f, 1.0f), drive = std::clamp (2.5f * p.harmonics - 0.7f, 0.0f, 1.0f), hiss = std::clamp (2.5f * p.harmonics - 1.5f, 0.0f, 1.0f);
        for (size_t n = 0; n < size; ++n)
        {
            if (rising)
            {
                amp += rise * (wanted * 1.05f - amp);
                rising = amp < wanted;
            }
            else
                amp -= fall * amp;
            sweep -= sweepFall * sweep;
            click -= clickFall * click;
            const float move = std::min (0.4f, f0 * std::exp2 (4.0f * p.timbre * sweep + 1.0f * p.timbre * click));
            phase = wrap (phase + move);
            carrier = wrap (carrier + move * 1.41f);
            const float sine = turn (phase + itself * last);
            last = 0.5f * (last + sine);
            const float grain = noise (random);
            low += 0.35f * (grain - low);
            const float body = amp * ((1.0f - 0.6f * hiss) * sine + hiss * low * 1.2f);
            out[n] = body + drive * (std::tanh (3.0f * body) * 0.9f - body);
            aux[n] = amp * turn (phase + (0.1f + 0.6f * p.harmonics) * sweep * turn (carrier)) + 0.3f * hiss * click * grain;
        }
    }

private:
    static float wrap (float x) noexcept { return x >= 1.0f ? x - 1.0f : x; }
    static float turn (float cycles) noexcept { return std::sin (6.2831853f * cycles); }
    float phase = 0.0f, carrier = 0.0f, amp = 0.0f, wanted = 1.0f, sweep = 0.0f, click = 0.0f, last = 0.0f, low = 0.0f;
    bool rising = false;
    std::uint32_t random = 0x51f3u;
};

// Two square waves a little more than a fifth apart through a band-pass, after the well-known one of 1980. TIMBRE is the
// band's place, HARMONICS bends the second wave away and adds the first to it as a ring, MORPH is the decay. OUT 2 leaves
// the band-pass out and rings the two.
class Cowbell : public AddedModel
{
public:
    void Init (stmlib::BufferAllocator*) override { Reset(); }
    void Reset() override { one = two = hit = tail = lp = bp = 0.0f; }
    void Render (const plaits::EngineParameters& p, float* out, float* aux, size_t size, bool*) override
    {
        if (isStrike (p))
        {
            wanted = 0.4f + 0.6f * p.accent;
            rising = true;
        }
        const float f0 = hertzShare (p.note), f1 = std::min (0.4f, f0 * (1.4815f + 0.9f * (p.harmonics - 0.3f) * (p.harmonics > 0.3f ? 1.0f : 0.35f)));
        const float centre = std::clamp (f0 * std::exp2 (3.4f * p.timbre - 0.2f), 0.0005f, 0.2f), g = std::tan (3.14159265f * centre), k = 0.55f;
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float hitFall = share (0.012f), tailFall = share (0.03f * std::exp2 (5.5f * p.morph)), rise = share (0.0003f);
        const float ring = std::clamp (1.4f * p.harmonics - 0.4f, 0.0f, 1.0f);
        for (size_t n = 0; n < size; ++n)
        {
            if (rising)
            {
                hit += rise * (wanted * 1.05f - hit);
                tail = std::max (tail, hit * 0.6f);
                rising = hit < wanted;
            }
            else
            {
                hit -= hitFall * hit;
                tail -= tailFall * tail;
            }
            const float a = square (one, f0), b = square (two, f1), both = 0.5f * (a + b), product = a * b;
            const float in = both + ring * (product - both);
            const float v3 = in - lp, v1 = a1 * bp + a2 * v3, v2 = lp + a2 * bp + a3 * v3;
            bp = 2.0f * v1 - bp;
            lp = 2.0f * v2 - lp;
            const float level = 0.5f * hit + tail;
            out[n] = 1.3f * k * v1 * level + 0.25f * hit * v1;
            aux[n] = 0.6f * product * level;
        }
    }

private:
    static float square (float& phase, float move) noexcept
    {
        phase += move;
        if (phase >= 1.0f)
            phase -= 1.0f;
        const auto corner = [move] (float t)
        {
            if (t < move) { t /= move; return t + t - t * t - 1.0f; }
            if (t > 1.0f - move) { t = (t - 1.0f) / move; return t * t + t + t + 1.0f; }
            return 0.0f;
        };
        return (phase < 0.5f ? 1.0f : -1.0f) + corner (phase) - corner (phase < 0.5f ? phase + 0.5f : phase - 0.5f);
    }
    float one = 0.0f, two = 0.0f, hit = 0.0f, tail = 0.0f, lp = 0.0f, bp = 0.0f, wanted = 1.0f;
    bool rising = false;
};

// A struck drum head: a sine that falls a little as it dies, with the head's next note over it and the stick's noise. TIMBRE
// is how hard and bright the stick is, HARMONICS how much the head rings on its second note, MORPH the decay. OUT 2 is a
// tighter head, with more stick and a deeper fall.
class Toms : public AddedModel
{
public:
    void Init (stmlib::BufferAllocator*) override { Reset(); }
    void Reset() override { phase = upper = amp = stick = low = 0.0f; }
    void Render (const plaits::EngineParameters& p, float* out, float* aux, size_t size, bool*) override
    {
        if (isStrike (p))
        {
            wanted = 0.4f + 0.6f * p.accent;
            rising = true;
            stick = wanted;
        }
        const float f0 = hertzShare (p.note);
        const float fall = share (0.03f * std::exp2 (5.0f * p.morph)), stickFall = share (0.006f + 0.02f * p.timbre), rise = share (0.0005f);
        const float dull = std::clamp (0.05f + 0.75f * p.timbre * p.timbre, 0.0f, 1.0f), rings = 0.7f * p.harmonics;
        for (size_t n = 0; n < size; ++n)
        {
            if (rising)
            {
                amp += rise * (wanted * 1.05f - amp);
                rising = amp < wanted;
            }
            else
                amp -= fall * amp;
            stick -= stickFall * stick;
            const float bend = 1.0f + 0.35f * amp * amp + 0.25f * stick;
            phase += std::min (0.4f, f0 * bend);
            if (phase >= 1.0f)
                phase -= 1.0f;
            upper += std::min (0.4f, 1.593f * f0 * bend); // a drum head's second note
            if (upper >= 1.0f)
                upper -= 1.0f;
            low += dull * (noise (random) - low);
            const float head = std::sin (6.2831853f * phase), second = std::sin (6.2831853f * upper) * amp * rings;
            const float tick = low * stick * (0.25f + 0.9f * p.timbre);
            out[n] = 0.85f * amp * (head + second) / (1.0f + 0.5f * rings) + tick;
            aux[n] = std::tanh (1.6f * amp * amp * (head + 0.5f * second) + 1.6f * tick);
        }
    }

private:
    float phase = 0.0f, upper = 0.0f, amp = 0.0f, wanted = 1.0f, stick = 0.0f, low = 0.0f;
    bool rising = false;
    std::uint32_t random = 0x7a31u;
};
} // namespace omega::grind
