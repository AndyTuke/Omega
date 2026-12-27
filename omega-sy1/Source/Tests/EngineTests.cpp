// Unit tests for the SY-1 engine: JUCE-free, so a plain executable run by CTest. The figures it is held to are from
// recordings of the original (docs/sy1/design.md).

#include "Audio/Sy1Engine.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace
{
using namespace omega::sy1;
int failures = 0;
constexpr double sr = 96000.0;

// Channel 1 a plain steady tone: no sweep, the filter open.
Settings plain()
{
    Settings s;
    for (size_t i = 0; i < s.knobs.size(); ++i)
        s.knobs[i] = knobSpecs[i].defaultValue;
    for (int c = 0; c < numChannels; ++c)
    {
        s.knobs[(size_t) channelKnob (c, tune)] = 200.0f;
        s.knobs[(size_t) channelKnob (c, decay)] = 2.5f;
        s.knobs[(size_t) channelKnob (c, width)] = 18000.0f;
        s.knobs[(size_t) channelKnob (c, sweepRange)] = 0.0f;
        s.channels[(size_t) c].sweep = sweepOff;
    }
    return s;
}

struct Rig
{
    std::unique_ptr<Sy1Engine> engine = std::make_unique<Sy1Engine>();
    Settings settings = plain();
    double rate;
    explicit Rig (double r = sr) : rate (r) { engine->prepare (rate); apply(); }
    float& knob (ChannelKnob which, int channel = 0) { return settings.knobs[(size_t) channelKnob (channel, which)]; }
    void send() { engine->setSettings (settings); }
    void apply() { send(); play (0.05); } // and let the knobs arrive
    std::vector<float> play (double seconds)
    {
        std::vector<float> out ((size_t) (seconds * rate));
        for (auto& v : out)
            v = engine->tick();
        return out;
    }
    std::vector<float> strike (double seconds, float velocity = 1.0f, int channel = 0)
    {
        engine->hit (channel, velocity);
        return play (seconds);
    }
    void volts (int input, float v)
    {
        auto& bay = engine->patchBay();
        bay.setExternal (input, true);
        bay.resolveIfChanged();
        bay.writeExternal (input, v);
    }
};

double peak (const std::vector<float>& s)
{
    double p = 0.0;
    for (const float v : s)
        p = std::max (p, (double) std::fabs (v));
    return p;
}

double hertz (const std::vector<float>& s, double from, double to, double rate = sr)
{
    double first = -1.0, last = -1.0;
    int cycles = -1;
    for (size_t i = (size_t) (from * rate) + 1; i < std::min (s.size(), (size_t) (to * rate)); ++i)
        if (s[i - 1] < 0.0f && s[i] >= 0.0f)
        {
            last = (double) i - s[i] / (s[i] - s[i - 1]);
            first = first < 0.0 ? last : first;
            ++cycles;
        }
    return cycles > 0 ? cycles * rate / (last - first) : 0.0;
}

// How strong one frequency is over a stretch, against the others asked for in the same way.
double at (const std::vector<float>& s, double hz, double from, double to)
{
    double re = 0.0, im = 0.0;
    const auto a = (size_t) (from * sr), b = std::min (s.size(), (size_t) (to * sr));
    for (size_t i = a; i < b; ++i)
    {
        const double x = s[i] * (0.5 - 0.5 * std::cos (6.283185307 * (double) (i - a) / (double) (b - a)));
        re += x * std::cos (6.283185307 * hz * (double) i / sr);
        im += x * std::sin (6.283185307 * hz * (double) i / sr);
    }
    return std::sqrt (re * re + im * im) / (double) (b - a);
}
double dB (double ratio) { return 20.0 * std::log10 (ratio + 1.0e-12); }
bool near (double value, double wanted, double part) { return std::fabs (value - wanted) <= std::fabs (wanted) * part; }

void silentUntilHitAndAfter()
{
    Rig rig;
    CHECK (peak (rig.play (0.2)) == 0.0);
    rig.knob (decay) = 0.2f;
    rig.apply();
    CHECK (peak (rig.strike (1.5)) > 0.1);
    CHECK (peak (rig.play (0.1)) == 0.0);
}

void plainToneIsATriangle()
{
    Rig rig;
    const auto s = rig.strike (0.6);
    CHECK (near (hertz (s, 0.05, 0.55), 200.0, 0.002));
    const double one = at (s, 200.0, 0.1, 0.5), third = dB (at (s, 600.0, 0.1, 0.5) / one), second = dB (at (s, 400.0, 0.1, 0.5) / one);
    std::printf ("  harmonics: second %.0f dB, third %.0f dB (the original's -35, -21)\n", second, third);
    CHECK (third > -22.0 && third < -17.0 && second < -35.0);
}

void decayTimes()
{
    for (const float seconds : { 0.05f, 0.4f, 2.5f })
    {
        Rig rig;
        rig.knob (decay) = seconds;
        rig.apply();
        rig.engine->hit (0, 1.0f);
        rig.play (0.002);
        int samples = 0;
        while (rig.engine->loudness (0) > 0.05f && samples < 500000)
        {
            rig.engine->tick();
            ++samples;
        }
        CHECK (near (samples / sr, seconds, 0.08)); // 26 dB down
    }
}

// The bass drums recorded begin 2.7 octaves up, fall like a draining capacitor, and stop dead on the drum's own note.
void sweepFallsAsRecorded()
{
    Rig rig;
    rig.settings.channels[0].sweep = sweepDown;
    rig.knob (tune) = 47.0f;
    rig.knob (sweepRange) = 0.9f;
    rig.knob (sweepSpeed) = (float) (std::log (1.5 / 0.073) / std::log (1.5 / 0.008)); // 73 ms
    rig.apply();
    const auto s = rig.strike (0.6);
    struct Moment { double from, to, hz; };
    for (const auto& m : { Moment { 0.003, 0.020, 230.0 }, Moment { 0.020, 0.048, 137.0 }, Moment { 0.055, 0.110, 72.0 }, Moment { 0.2, 0.5, 47.0 } })
    {
        const double hz = hertz (s, m.from, m.to);
        std::printf ("  sweep at %3.0f ms: %.0f Hz (%.0f)\n", 500.0 * (m.from + m.to), hz, m.hz);
        CHECK (near (hz, m.hz, 0.2));
    }
    CHECK (near (hertz (s, 0.3, 0.5), 47.0, 0.003));

    rig.settings.channels[0].sweep = sweepUp;
    rig.knob (tune) = 800.0f;
    rig.apply();
    rig.play (3.0);
    const auto up = rig.strike (0.6);
    CHECK (hertz (up, 0.0, 0.03) < 300.0);
    CHECK (near (hertz (up, 0.3, 0.5), 800.0, 0.01));
}

// One oscillator bends the other by about its own pitch: a recording has a 1797 Hz tone with neighbours at 334 and 3933 Hz, 9 dB down.
void frequencyModulation()
{
    Rig rig;
    rig.settings.channels[0].mode = modeFm;
    rig.knob (tune) = 1797.0f;
    rig.apply();
    const auto s = rig.strike (0.5);
    const double carrier = at (s, 1797.0, 0.05, 0.45), below = dB (at (s, 1797.0 * 0.187, 0.05, 0.45) / carrier), above = dB (at (s, 1797.0 * 2.187, 0.05, 0.45) / carrier);
    std::printf ("  FM: %.1f dB below the note, %.1f above (-9.5, -9)\n", below, above);
    CHECK (std::fabs (below + 9.5) < 4.0 && std::fabs (above + 9.0) < 4.0);
}

void modesAreWiredAsLettered()
{
    const auto strike = [] (int mode, float velocity = 1.0f)
    {
        Rig rig;
        rig.settings.channels[0].mode = mode;
        rig.knob (tune) = 400.0f;
        rig.apply();
        return rig.strike (0.5, velocity);
    };
    const auto mix = strike (modeMix);
    const double second = at (mix, 400.0, 0.05, 0.45), first = at (mix, 474.8, 0.05, 0.45);
    CHECK (first < 0.8 * second && first > 0.3 * second);

    const auto noise = strike (modeNoise), noisy = strike (modeFmNoise);
    CHECK (at (noise, 400.0, 0.05, 0.45) < 0.1 * second);
    CHECK (peak (noise) > 0.1);
    CHECK (at (noisy, 400.0, 0.05, 0.45) > 0.1 * second);

    // Struck harder, the first oscillator starts higher: more of it is far above the note early on.
    double high[2] = {};
    for (const int hard : { 0, 1 })
    {
        const auto s = strike (modeHitSweep, hard != 0 ? 1.0f : 0.25f);
        for (const double hz : { 900.0, 1100.0, 1300.0 })
            high[hard] += at (s, hz, 0.0, 0.05) / peak (s);
    }
    CHECK (high[1] > 1.3 * high[0]);
}

void velocityAndNotes()
{
    Rig loud, soft;
    CHECK (near (peak (soft.strike (0.1, 0.25f)) / peak (loud.strike (0.1)), 0.25, 0.1));

    for (const auto& [note, channel] : { std::pair { 36, 0 }, { 38, 1 }, { 60, 0 }, { 63, 1 } })
    {
        Rig rig;
        rig.engine->noteOn (1, note, 1.0f);
        const auto s = rig.play (0.2);
        CHECK (rig.engine->loudness (channel) > 0.1f && rig.engine->loudness (1 - channel) == 0.0f);
        CHECK (near (hertz (s, 0.02, 0.2), 200.0, 0.01));
    }
    Rig keys;
    keys.settings.notesSetPitch = true;
    keys.apply();
    keys.engine->noteOn (1, 69, 1.0f);
    CHECK (near (hertz (keys.play (0.2), 0.02, 0.2), 440.0, 0.01));
    CHECK (keys.engine->loudness (1) == 0.0f);
    keys.engine->choke();
    keys.play (0.5);
    keys.engine->noteOn (2, 100, 1.0f); // out of range: the highest it has
    CHECK (near (hertz (keys.play (0.2), 0.02, 0.2), 1046.5, 0.01));
    CHECK (keys.engine->loudness (1) > 0.1f);
}

void sockets()
{
    Rig rig;
    rig.volts (inTrig2, 5.0f);
    rig.play (0.01);
    CHECK (rig.engine->loudness (1) > 0.8f && rig.engine->loudness (0) == 0.0f);
    rig.volts (inTrig2, 0.0f);
    rig.volts (inTune1, 1.0f);
    rig.engine->choke();
    rig.play (0.5);
    CHECK (near (hertz (rig.strike (0.2), 0.02, 0.2), 400.0, 0.01));
    rig.volts (inMute, 5.0f);
    rig.play (0.2);
    CHECK (rig.engine->loudness (0) < 0.01f);
}

void lfoAndSampleHold()
{
    // Vibrato: the pitch over tenths of a second goes both sides of the note.
    for (const int wave : { (int) lfoSquare, (int) lfoTriangle })
    {
        Rig rig;
        rig.settings.channels[0].lfo = wave;
        rig.knob (lfoSpeed) = 2.0f;
        rig.knob (lfoDepth) = 0.5f; // half an octave each way
        rig.apply();
        const auto s = rig.strike (1.2);
        double low = 1.0e9, high = 0.0;
        for (double t = 0.0; t < 1.0; t += 0.05)
        {
            const double hz = hertz (s, t, t + 0.05);
            low = std::min (low, hz);
            high = std::max (high, hz);
        }
        std::printf ("  LFO: %.0f to %.0f Hz (141, 283)\n", low, high);
        CHECK (near (low, 141.0, 0.08) && near (high, 283.0, 0.08));
    }
    Rig rig;
    rig.settings.channels[0].sampleHold = true; // works with the LFO off
    rig.knob (lfoSpeed) = 10.0f;
    rig.knob (lfoDepth) = 1.0f;
    rig.apply();
    const auto s = rig.strike (1.5);
    std::vector<double> pitches;
    for (int i = 0; i < 14; ++i)
        pitches.push_back (hertz (s, 0.1 * i + 0.03, 0.1 * i + 0.09));
    std::sort (pitches.begin(), pitches.end());
    CHECK (pitches.back() > 1.6 * pitches.front());
}

void hitsOverASoundingDrumDoNotClick()
{
    for (const int mode : { (int) modeSingle, (int) modeMix })
    {
        Rig rig;
        rig.settings.channels[0].mode = mode;
        rig.knob (tune) = 60.0f;
        rig.knob (width) = 200.0f;
        rig.knob (decay) = 0.6f;
        rig.apply();
        const double db = omega::tests::retriggerClickDb (sr, [&] { return (double) rig.engine->tick(); }, [&] { rig.engine->hit (0, 1.0f); });
        std::printf ("  hit over a hit, mode %c: %.1f dB\n", 'A' + mode, db);
        CHECK (db < -50.0);
    }
}

// Every knob and switch of a sounding low drum, thrown from end to end.
void nothingClicksWhenMoved()
{
    const auto measure = [] (const char* name, auto&& move)
    {
        Rig rig;
        rig.knob (tune) = 60.0f;
        rig.knob (width) = 200.0f;
        rig.apply();
        rig.engine->hit (0, 1.0f);
        omega::tests::ClickFilter filter (sr);
        double click = 0.0, loud = 1.0e-9;
        for (int i = 0; i < 90000; ++i)
        {
            if (i % 9137 == 9136)
            {
                move (rig, i / 9137 % 2 == 0);
                rig.send();
            }
            const double x = rig.engine->tick(), high = filter.process (x);
            loud = std::max (loud, std::fabs (x));
            click = std::max (click, i > 2000 ? std::fabs (high) : 0.0);
        }
        const double db = dB (click / loud);
        if (db > -45.0)
            std::printf ("  %s: %.1f dB\n", name, db);
        return db;
    };
    for (int k = 0; k < knobsPerChannel; ++k)
        if (k != tune && k != width) // these two let the drum's own top through
            CHECK (measure (knobSpecs[k].name, [k] (Rig& r, bool up) { r.settings.knobs[(size_t) k] = up ? knobSpecs[k].max : knobSpecs[k].min; }) < -45.0);
    CHECK (measure ("mode", [] (Rig& r, bool up) { r.settings.channels[0].mode = up ? modeMix : modeSingle; }) < -45.0);
    CHECK (measure ("LFO", [] (Rig& r, bool up) { r.knob (lfoDepth) = 0.5f; r.settings.channels[0].lfo = up ? lfoTriangle : lfoOff; }) < -45.0);
    CHECK (measure ("S/H", [] (Rig& r, bool up) { r.knob (lfoDepth) = 0.5f; r.settings.channels[0].sampleHold = up; }) < -45.0);
}

void soundsTheSameAtEveryRate()
{
    for (int mode = 0; mode < numModes; ++mode)
    {
        double power[2] = {};
        for (const int fast : { 0, 1 })
        {
            Rig rig (fast != 0 ? 192000.0 : 88200.0);
            rig.settings.channels[0].mode = mode;
            rig.knob (tune) = 3000.0f;
            rig.apply();
            for (const float x : rig.strike (0.5))
                power[fast] += (double) x * x / rig.rate;
        }
        const double db = 10.0 * std::log10 (power[1] / power[0]);
        std::printf ("  mode %c: %.2f dB between 88.2 and 192 kHz\n", 'A' + mode, db);
        CHECK (std::fabs (db) < 1.5);
    }
}

void anySettingsStayFinite()
{
    std::mt19937 random (7);
    std::uniform_real_distribution<float> any (0.0f, 1.0f);
    for (int go = 0; go < 60; ++go)
    {
        Rig rig;
        for (int i = 0; i < 4; ++i)
        {
            for (size_t k = 0; k < rig.settings.knobs.size(); ++k)
                rig.settings.knobs[k] = knobSpecs[k].min + any (random) * (knobSpecs[k].max - knobSpecs[k].min);
            for (auto& c : rig.settings.channels)
                c = { (int) (random() % numModes), (int) (random() % 3), (int) (random() % 3), random() % 2 != 0 };
            rig.volts (inTune1, 10.0f * any (random) - 5.0f);
            rig.apply();
            rig.engine->hit ((int) (random() % 2), any (random));
            for (const float x : rig.play (0.1))
                CHECK (std::isfinite (x) && std::fabs (x) <= 1.0f);
        }
    }
}

// Renders like the recorded sounds, for comparing with them outside.
void writeSounds (const std::string& folder)
{
    const auto write = [&] (const char* name, int mode, float hz, float seconds, float wide, int sweep, float range, float speedSeconds)
    {
        Rig rig;
        rig.settings.channels[0].mode = mode;
        rig.settings.channels[0].sweep = sweep;
        rig.knob (tune) = hz;
        rig.knob (decay) = seconds;
        rig.knob (width) = wide;
        rig.knob (sweepRange) = range;
        rig.knob (sweepSpeed) = (float) (std::log (1.5 / speedSeconds) / std::log (1.5 / 0.008));
        rig.apply();
        const auto s = rig.strike (2.0);
        std::ofstream (folder + "/" + name + ".f32", std::ios::binary).write ((const char*) s.data(), (std::streamsize) (s.size() * sizeof (float)));
    };
    write ("Kick03", modeSingle, 47.0f, 0.8f, 3000.0f, sweepDown, 0.9f, 0.073f);
    write ("Tom03", modeSingle, 59.0f, 0.24f, 6000.0f, sweepDown, 0.17f, 0.12f);
    write ("Perc01", modeFm, 1797.0f, 0.10f, 9000.0f, sweepOff, 0.0f, 0.1f);
    write ("OpHat", modeFmNoise, 6800.0f, 2.0f, 18000.0f, sweepOff, 0.0f, 0.1f);
    write ("Snr01", modeFmNoise, 95.0f, 0.22f, 9000.0f, sweepOff, 0.0f, 0.1f);
}
} // namespace

int main (int argc, char** argv)
{
    for (auto* test : { silentUntilHitAndAfter, plainToneIsATriangle, decayTimes, sweepFallsAsRecorded, frequencyModulation, modesAreWiredAsLettered, velocityAndNotes, sockets,
                        lfoAndSampleHold, hitsOverASoundingDrumDoNotClick, nothingClicksWhenMoved, soundsTheSameAtEveryRate, anySettingsStayFinite })
        test();
    if (argc > 1)
        writeSounds (argv[1]);
    if (failures != 0)
    {
        std::printf ("%d check(s) failed\n", failures);
        return 1;
    }
    std::printf ("All SY-1 engine tests passed\n");
    return 0;
}
