// Unit tests for the SDS-3 engine: JUCE-free, so a plain executable run by CTest. Each test plays the
// engine and measures what comes out.

#include "Audio/Sds3Engine.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
using namespace omega::sds3;
int failures = 0;
constexpr double sr = 96000.0;

// One plain tone per channel: no click, bend, noise or effects.
Settings plain()
{
    Settings s;
    for (size_t i = 0; i < s.knobs.size(); ++i)
        s.knobs[i] = knobSpecs[i].defaultValue;
    for (int d = 0; d < numDrums; ++d)
    {
        s.knobs[(size_t) drumKnob (d, click)] = 0.0f;
        s.knobs[(size_t) drumKnob (d, bend)] = 0.0f;
        s.knobs[(size_t) drumKnob (d, balance)] = 1.0f;
        s.knobs[(size_t) drumKnob (d, decay)] = 2.0f;
        s.knobs[(size_t) drumKnob (d, pitch)] = 200.0f;
    }
    return s;
}

struct Rig
{
    Sds3Engine engine;
    Settings settings = plain();
    explicit Rig() { engine.prepare (sr); apply(); }
    float& knob (int drum, DrumKnob which) { return settings.knobs[(size_t) drumKnob (drum, which)]; }
    void apply() { engine.setSettings (settings); }
    std::vector<float> play (double seconds)
    {
        std::vector<float> out ((size_t) (seconds * sr));
        for (auto& v : out)
            v = engine.tick();
        return out;
    }
    double peak (double seconds)
    {
        double p = 0.0;
        for (const float v : play (seconds))
            p = std::max (p, (double) std::fabs (v));
        return p;
    }
    // The tone's pitch over the next while, from its upward zero crossings.
    double hertz (double seconds)
    {
        const auto out = play (seconds);
        double first = -1.0, last = -1.0;
        int cycles = -1;
        for (size_t i = 1; i < out.size(); ++i)
            if (out[i - 1] < 0.0f && out[i] >= 0.0f)
            {
                last = (double) i - out[i] / (out[i] - out[i - 1]);
                if (first < 0.0)
                    first = last;
                ++cycles;
            }
        return cycles > 0 ? cycles * sr / (last - first) : 0.0;
    }
};

bool near (double value, double wanted, double part) { return std::fabs (value - wanted) <= std::fabs (wanted) * part; }

void silentUntilHit()
{
    Rig rig;
    CHECK (rig.peak (0.2) == 0.0);
    rig.engine.hit (0, 1.0f);
    CHECK (rig.peak (0.2) > 0.1);
}

void notesReachTheirChannels()
{
    for (int note = 36; note < 44; ++note)
    {
        Rig rig;
        rig.engine.noteOn (note, 1.0f);
        rig.play (0.02);
        for (int d = 0; d < numDrums; ++d)
            CHECK ((rig.engine.drumLevel (d) > 0.1f) == (d == (note - 36) % 4));
    }
}

void velocitySetsLoudness()
{
    Rig loud, soft;
    loud.engine.hit (0, 1.0f);
    soft.engine.hit (0, 0.25f);
    CHECK (near (soft.peak (0.1) / loud.peak (0.1), 0.25, 0.1));
}

void pitchAndPedal()
{
    Rig rig;
    rig.engine.hit (0, 1.0f);
    rig.play (0.05);
    CHECK (near (rig.hertz (0.5), 200.0, 0.01));
    rig.settings.knobs[overallPitch] = 1.0f;
    rig.apply();
    rig.play (0.1);
    CHECK (near (rig.hertz (0.3), 400.0, 0.01));
    rig.engine.patchBay().setExternal (inPitchPedal, true);
    rig.engine.patchBay().resolveIfChanged();
    rig.engine.patchBay().writeExternal (inPitchPedal, 1.0f);
    CHECK (near (rig.hertz (0.3), 800.0, 0.01));
}

void decayTime()
{
    // DECAY TIME is how long the level takes to fall 40 dB.
    for (const float seconds : { 0.05f, 0.5f, 7.0f })
    {
        Rig rig;
        rig.knob (0, decay) = seconds;
        rig.apply();
        rig.engine.hit (0, 1.0f);
        rig.play ((double) seconds * 0.5 + 0.002);
        CHECK (near (rig.engine.drumLevel (0), 0.1, 0.15));
    }
}

void bendFallsOrRisesIntoThePitch()
{
    for (const bool down : { true, false })
    {
        Rig rig;
        rig.knob (0, bend) = 0.5f;
        rig.settings.drums[0].bendDown = down;
        rig.engine.prepare (sr);
        rig.apply();
        rig.engine.hit (0, 1.0f);
        const double start = rig.hertz (0.1);
        rig.play (1.6);
        CHECK (down ? start > 260.0 : start < 160.0);
        CHECK (near (rig.hertz (0.2), 200.0, 0.03));
    }
}

void balanceBlendsNoise()
{
    // Noise changes direction far more often than a 200 Hz tone.
    const auto turns = [] (float balanceAt)
    {
        Rig rig;
        rig.knob (0, balance) = balanceAt;
        rig.engine.prepare (sr);
        rig.apply();
        rig.engine.hit (0, 1.0f);
        const auto out = rig.play (0.3);
        int n = 0;
        for (size_t i = 2; i < out.size(); ++i)
            n += (out[i] - out[i - 1]) * (out[i - 1] - out[i - 2]) < 0.0f;
        return n;
    };
    CHECK (turns (1.0f) < 200);
    CHECK (turns (0.0f) > 1000);
}

void clickIsShortAndOnTop()
{
    const auto energy = [] (float amount, double from, double to)
    {
        Rig rig;
        rig.knob (0, click) = amount;
        rig.knob (0, pitch) = 50.0f;
        rig.engine.prepare (sr);
        rig.apply();
        rig.engine.hit (0, 1.0f);
        rig.play (from);
        omega::tests::ClickFilter high (sr);
        double e = 0.0;
        for (const float v : rig.play (to - from))
            e += std::pow (high.process (v), 2.0);
        return e;
    };
    CHECK (energy (1.0f, 0.0, 0.01) > 50.0 * energy (0.0f, 0.0, 0.01));
    CHECK (near (energy (1.0f, 0.1, 0.2), energy (0.0f, 0.1, 0.2), 0.05));
}

void lfoMovesThePitch()
{
    Rig rig;
    rig.knob (0, effect) = 0.5f;            // a quarter of four octaves: one either side
    rig.settings.drums[0].lfo = true;
    rig.settings.lfoSine = false;
    rig.settings.knobs[lfoRate] = 0.3f;     // about half a hertz, so each half of the square is long enough to measure
    rig.engine.prepare (sr);
    rig.apply();
    rig.engine.hit (0, 1.0f);
    rig.play (0.05);
    CHECK (near (rig.hertz (0.3), 400.0, 0.02));
    rig.settings.lfoOn = false;
    rig.apply();
    rig.play (0.05);
    CHECK (near (rig.hertz (0.3), 200.0, 0.02));
}

void runTakesANewPitchEachHit()
{
    Rig rig;
    rig.knob (0, effect) = 0.7f;
    rig.settings.drums[0].run = true;
    rig.engine.prepare (sr);
    rig.apply();
    std::vector<double> heard;
    for (int i = 0; i < 6; ++i)
    {
        rig.engine.hit (0, 1.0f);
        rig.play (0.05);
        const double first = rig.hertz (0.15), later = rig.hertz (0.15);
        CHECK (near (first, later, 0.02)); // held until the next hit
        for (const double other : heard)
            CHECK (! near (first, other, 0.001));
        heard.push_back (first);
    }

    // With RUN TIME on the pitch slides there instead.
    rig.settings.runGlide = true;
    rig.settings.knobs[runTime] = 0.5f;
    rig.apply();
    double furthest = 0.0;
    for (int i = 0; i < 4; ++i)
    {
        rig.engine.hit (0, 1.0f);
        rig.engine.tick();
        const double before = rig.engine.runValue (0);
        rig.play (0.05);
        const double soon = rig.engine.runValue (0);
        rig.play (1.0);
        const double after = rig.engine.runValue (0);
        CHECK (near (soon - before, (after - before) * (1.0 - std::exp (-0.3)), 0.05));
        furthest = std::max (furthest, std::fabs (after - before));
    }
    CHECK (furthest > 0.2);
}

void micJackPlaysItsChannel()
{
    // A 5 V trigger from another instrument: one hit, however long it stays high.
    Rig rig;
    auto& bay = rig.engine.patchBay();
    bay.setExternal (inMic2, true);
    bay.resolveIfChanged();
    int hits = 0;
    const auto run = [&] (float volts, double seconds)
    {
        for (int i = 0; i < (int) (seconds * sr); ++i)
        {
            bay.writeExternal (inMic2, volts);
            const float before = rig.engine.drumLevel (1);
            rig.engine.tick();
            hits += before == 0.0f && rig.engine.drumLevel (1) > 0.0f;
        }
    };
    rig.knob (1, decay) = 0.05f;
    rig.apply();
    run (0.0f, 0.1);
    CHECK (hits == 0);
    for (int i = 0; i < 3; ++i)
    {
        run (5.0f, 0.2);
        run (0.0f, 0.2);
    }
    CHECK (hits == 3);
    CHECK (rig.engine.drumLevel (0) == 0.0f);

    rig.settings.drums[1].mic = false;
    rig.apply();
    run (5.0f, 0.1);
    CHECK (hits == 3);

    // Louder in, louder out; a quiet microphone is brought up by its sensitivity knob.
    const auto velocityOf = [] (float volts, float knobAt)
    {
        MicTrigger mic;
        mic.prepare (sr);
        float heard = 0.0f;
        for (int i = 0; i < 960; ++i)
            heard = std::max (heard, mic.process (volts * MicTrigger::gain (knobAt) * (float) std::sin (i * 0.05)));
        return heard;
    };
    CHECK (velocityOf (4.0f, 0.5f) > velocityOf (1.5f, 0.5f));
    CHECK (velocityOf (0.2f, 0.5f) == 0.0f);
    CHECK (velocityOf (0.2f, 0.9f) > 0.3f);
}

void decayKillAndChoke()
{
    Rig rig;
    rig.engine.hit (0, 1.0f);
    rig.play (0.1);
    rig.engine.setDecayKill (true);
    rig.play (0.1);
    CHECK (rig.engine.drumLevel (0) < 0.001f);
    rig.engine.setDecayKill (false);
    rig.engine.hit (0, 1.0f);
    rig.play (0.1);
    CHECK (rig.engine.drumLevel (0) > 0.5f);
    rig.engine.choke();
    rig.play (0.1);
    CHECK (rig.engine.drumLevel (0) < 0.001f);
    rig.engine.hit (0, 1.0f);
    rig.play (0.1);
    CHECK (rig.engine.drumLevel (0) > 0.5f);
}

void noClicks()
{
    // A hit over a sounding drum, at changing strengths.
    Rig rig;
    rig.knob (0, pitch) = 60.0f;
    rig.engine.prepare (sr);
    rig.apply();
    int n = 0;
    const double again = omega::tests::retriggerClickDb (sr, [&] { return (double) rig.engine.tick(); },
                                                         [&] { rig.engine.hit (0, (n++ % 2) != 0 ? 0.5f : 1.0f); });
    std::printf ("  hit over a sounding drum: %.1f dB\n", again);
    CHECK (again < -45.0);

    // Every knob and switch thrown from end to end on a low, sounding drum.
    const auto thrown = [] (const char* name, auto&& change)
    {
        Rig r;
        r.knob (0, pitch) = 60.0f;
        r.knob (0, effect) = 0.3f;
        r.settings.knobs[lfoRate] = 0.2f;
        r.settings.drums[0].lfo = true;
        r.engine.prepare (sr);
        r.apply();
        r.engine.hit (0, 1.0f);
        omega::tests::ClickFilter high (sr);
        double loudest = 0.0, clicked = 0.0;
        for (const float v : r.play (0.3))
        {
            high.process (v);
            loudest = std::max (loudest, (double) std::fabs (v));
        }
        for (int flip = 0; flip < 8; ++flip)
        {
            change (r.settings, flip % 2 == 0);
            r.apply();
            for (const float v : r.play (0.03 + 0.0037 * flip))
                clicked = std::max (clicked, std::fabs (high.process (v)));
        }
        const double db = 20.0 * std::log10 (clicked / loudest + 1.0e-12);
        std::printf ("  %-22s %.1f dB\n", name, db);
        CHECK (db < -40.0);
    };
    thrown ("nothing", [] (Settings&, bool) {});
    thrown ("decay", [] (Settings& s, bool on) { s.knobs[(size_t) drumKnob (0, decay)] = on ? 0.05f : 7.0f; });
    thrown ("level", [] (Settings& s, bool on) { s.knobs[(size_t) drumKnob (0, level)] = on ? 0.1f : 0.8f; });
    thrown ("effect range", [] (Settings& s, bool on) { s.knobs[(size_t) drumKnob (0, effect)] = on ? 0.0f : 0.5f; });
    thrown ("bend", [] (Settings& s, bool on) { s.knobs[(size_t) drumKnob (0, bend)] = on ? 0.5f : 0.0f; });
    thrown ("bend direction", [] (Settings& s, bool on) { s.knobs[(size_t) drumKnob (0, bend)] = 0.4f; s.drums[0].bendDown = on; });
    thrown ("overall pitch", [] (Settings& s, bool on) { s.knobs[overallPitch] = on ? -1.0f : 1.0f; });
    thrown ("output", [] (Settings& s, bool on) { s.knobs[output] = on ? 0.1f : 0.7f; });
    thrown ("lfo switch", [] (Settings& s, bool on) { s.drums[0].lfo = on; });
    thrown ("lfo shape", [] (Settings& s, bool on) { s.lfoSine = on; });
    thrown ("run switch", [] (Settings& s, bool on) { s.drums[0].run = on; });
}

void everythingUpStaysBounded()
{
    Rig rig;
    for (int d = 0; d < numDrums; ++d)
    {
        for (const auto which : { click, bend, effect, level })
            rig.knob (d, which) = 1.0f;
        rig.knob (d, pitch) = 30000.0f;
        rig.knob (d, balance) = 0.5f;
        rig.settings.drums[(size_t) d] = { true, true, true, true };
    }
    rig.settings.lfoFast = true;
    rig.settings.knobs[lfoRate] = 1.0f;
    rig.settings.knobs[output] = 1.0f;
    rig.apply();
    bool fine = true;
    for (int hit = 0; hit < 20; ++hit)
    {
        rig.engine.noteOn (hit, 1.0f);
        for (const float v : rig.play (0.05))
            fine = fine && std::isfinite (v) && std::fabs (v) <= 1.0f;
    }
    CHECK (fine);
}
} // namespace

int main()
{
    silentUntilHit();
    notesReachTheirChannels();
    velocitySetsLoudness();
    pitchAndPedal();
    decayTime();
    bendFallsOrRisesIntoThePitch();
    balanceBlendsNoise();
    clickIsShortAndOnTop();
    lfoMovesThePitch();
    runTakesANewPitchEachHit();
    micJackPlaysItsChannel();
    decayKillAndChoke();
    noClicks();
    everythingUpStaysBounded();
    std::printf (failures == 0 ? "All SDS-3 engine tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
