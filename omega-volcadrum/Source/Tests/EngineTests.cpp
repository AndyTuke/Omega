// Unit tests for the Volca Drum's layers, its resonator, and steps that are played by chance, cut in slices, stressed or left out by one part.
// Plain executable, run by CTest.

#include "Audio/VolcaDrumEngine.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <memory>
#include <vector>

namespace
{
int failures = 0;
using namespace omega;
using namespace omega::volcadrum;
constexpr double rate = 96000.0;
constexpr float still = 0.5f; // AMOUNT in the middle: the pitch does not move

float pitchFor (double hertz) { return (float) (12.0 * std::log2 (hertz / lowestHertz) / semitonesOfPitch); }

struct Rig
{
    explicit Rig (double engineRate = rate) : sampleRate (engineRate), engine (std::make_unique<VolcaDrumEngine>())
    {
        settings.steps.run = settings.steps.hostSync = false;
        for (int l = 0; l < numLayers; ++l)
        {
            settings.sounds[(size_t) l] = soundOf (sine, riseFall, exponential);
            settings.layers[(size_t) l] = { pitchFor (110.0), still, 0.5f, 0.0f, 0.75f };
        }
        for (auto& p : settings.parts)
            p = { 0.8f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.7071f };
        settings.wave = { 0.4f, 0.8f, 0.5f };
        settings.volume = 0.5f;
        update();
    }
    void update() // before anything is heard the knobs are at once where they are put
    {
        engine->setSettings (settings);
        if (! isHeard)
        {
            engine->prepare (sampleRate);
            engine->setSettings (settings);
        }
    }
    std::vector<StereoSample> playStereo (int samples)
    {
        isHeard = true;
        std::vector<StereoSample> out ((size_t) samples);
        for (auto& s : out)
            s = engine->tick();
        return out;
    }
    std::vector<float> play (int samples)
    {
        std::vector<float> out;
        for (const auto& s : playStereo (samples))
            out.push_back (s.mono());
        return out;
    }
    double sampleRate;
    bool isHeard = false;
    std::unique_ptr<VolcaDrumEngine> engine;
    Settings settings;
};

double rms (const std::vector<float>& s, size_t from, size_t count)
{
    double sum = 0.0;
    for (size_t i = from; i < from + count; ++i)
        sum += (double) s[i] * s[i];
    return std::sqrt (sum / (double) count);
}
double db (double ratio) { return 20.0 * std::log10 (ratio + 1.0e-12); }
double crossings (const std::vector<float>& s, size_t from, size_t count, double sampleRate = rate) // how often it goes up through zero, as a pitch
{
    int n = 0;
    for (size_t i = from + 1; i < from + count; ++i)
        n += s[i - 1] < 0.0f && s[i] >= 0.0f ? 1 : 0;
    return n * sampleRate / (double) count;
}
double amountOf (const std::vector<float>& s, size_t from, size_t count, double hz, double sampleRate = rate)
{
    double a = 0.0, b = 0.0;
    for (size_t i = 0; i < count; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (6.283185307179586 * (double) i / (double) count), t = 6.283185307179586 * hz * (double) i / sampleRate;
        a += w * s[from + i] * std::cos (t);
        b += w * s[from + i] * std::sin (t);
    }
    return 4.0 * std::sqrt (a * a + b * b) / (double) count;
}

// ---- Sound

void theSourcesSoundAsTheyShould()
{
    const auto heard = [] (int source, double hertz)
    {
        Rig r;
        r.settings.sounds[0] = soundOf (source, riseFall, exponential);
        r.settings.layers[0][pitch] = pitchFor (hertz);
        r.update();
        r.engine->play (0);
        return r.play (48000);
    };
    CHECK (std::fabs (crossings (heard (sine, 440.0), 4800, 38400) - 440.0) < 4.0);
    const auto s = heard (saw, 440.0);
    CHECK (std::fabs (crossings (s, 4800, 38400) - 440.0) < 4.0 && amountOf (s, 4800, 9600, 880.0) > 0.35 * amountOf (s, 4800, 9600, 440.0));
    // Noise above, below and round a pitch: how often it crosses zero tells which.
    const double high = crossings (heard (highNoise, 2000.0), 4800, 38400), low = crossings (heard (lowNoise, 2000.0), 4800, 38400), band = crossings (heard (bandNoise, 2000.0), 4800, 38400);
    CHECK (low < 2200.0 && band > 1500.0 && band < 3600.0 && high > 9000.0);
    const auto loud = [&] (int source, double hertz) { return db (rms (heard (source, hertz), 1000, 9000)); };
    for (const int source : { highNoise, lowNoise, bandNoise })
        for (const double hertz : { 300.0, 1500.0, 5000.0 })
            CHECK (std::fabs (loud (source, hertz) - loud (sine, 440.0)) < 14.0);
}

void whatMovesThePitch()
{
    const auto heard = [] (int modulator, float amountKnob, float rateKnob)
    {
        Rig r;
        r.settings.sounds[0] = soundOf (sine, modulator, linear);
        r.settings.layers[0] = { pitchFor (220.0), amountKnob, rateKnob, 0.0f, 0.95f };
        r.update();
        r.engine->play (0);
        return r.play (96000);
    };
    const auto falls = heard (riseFall, 0.8f, 0.2f), rises = heard (riseFall, 0.25f, 0.2f);
    CHECK (crossings (falls, 0, 4800) > 500.0 && std::fabs (crossings (falls, 80000, 15000) - 220.0) < 15.0);
    CHECK (crossings (rises, 480, 9600) < 180.0 && std::fabs (crossings (rises, 80000, 15000) - 220.0) < 15.0);
    const auto pitches = [] (const std::vector<float>& s)
    {
        double least = 1.0e9, most = 0.0;
        for (size_t i = 0; i + 4800 < s.size(); i += 4800)
        {
            const double p = crossings (s, i, 4800);
            least = std::min (least, p);
            most = std::max (most, p);
        }
        return most / least;
    };
    CHECK (pitches (heard (oscillate, 0.7f, 0.25f)) > 1.8 && pitches (heard (randomly, 0.75f, 0.4f)) > 1.5);
    CHECK (pitches (heard (oscillate, still, 0.25f)) < 1.2);
}

void theShapesOfALayer()
{
    const auto heard = [] (int shape, float attackKnob, float releaseKnob)
    {
        Rig r;
        r.settings.sounds[0] = soundOf (sine, riseFall, shape);
        r.settings.layers[0] = { pitchFor (880.0), still, 0.5f, attackKnob, releaseKnob };
        r.update();
        r.engine->play (0);
        return r.play (96000);
    };
    for (const int shape : { linear, exponential })
    {
        const auto slow = heard (shape, 0.7f, 0.5f), quick = heard (shape, 0.0f, 0.5f);
        CHECK (rms (slow, 0, 960) < 0.15 * rms (quick, 200, 960));
        CHECK (rms (quick, 48000, 9600) < 1.0e-4 * rms (quick, 200, 960)); // over in a quarter of a second
    }
    // Four peaks and a tail
    const auto s = heard (peaks, 0.6f, 0.5f);
    int tops = 0;
    double extreme = 0.0;
    bool goesUp = true;
    for (size_t i = 0; i + 240 < 24000; i += 240)
    {
        const double now = rms (s, i, 240);
        extreme = goesUp ? std::max (extreme, now) : std::min (extreme, now);
        if (goesUp ? now < 0.5 * extreme : now > 2.0 * extreme)
        {
            tops += goesUp ? 1 : 0;
            goesUp = ! goesUp;
            extreme = now;
        }
    }
    CHECK (tops == 4);
    if (tops != 4)
        std::printf ("  %d peaks\n", tops);
}

void theThreeWaysToSpoilIt()
{
    const auto heard = [] (int which, float knobAt)
    {
        Rig r;
        r.settings.layers[0] = { pitchFor (110.0), still, 0.5f, 0.0f, 0.9f };
        if (which >= 0)
            r.settings.parts[0][(size_t) which] = knobAt;
        r.update();
        r.engine->play (0);
        return r.play (24000);
    };
    const auto clean = heard (-1, 0.0f);
    const auto edge = [] (const std::vector<float>& s) { return amountOf (s, 2400, 9600, 330.0) + amountOf (s, 2400, 9600, 550.0) + amountOf (s, 2400, 9600, 770.0); };
    for (const int which : { bit, fold, drive })
    {
        const auto spoiled = heard (which, which == bit ? 0.85f : 0.6f);
        CHECK (edge (spoiled) > 20.0 * edge (clean) && db (rms (spoiled, 2400, 9600) / rms (clean, 2400, 9600)) > -9.0 && db (rms (spoiled, 2400, 9600) / rms (clean, 2400, 9600)) < 9.0);
    }
    Rig r;
    r.settings.parts[0][pan] = 0.0f;
    r.update();
    r.engine->play (0);
    double left = 0.0, right = 0.0;
    for (const auto& s : r.playStereo (9600))
    {
        left += std::fabs (s.left);
        right += std::fabs (s.right);
    }
    CHECK (left > 1.0 && right < 1.0e-3 * left);
}

// A short click sent to the wave guide rings at its pitch: a string with every harmonic, a tube with the odd ones.
void theWaveGuideRings()
{
    const auto heard = [] (bool isString, float decayKnob, double hertz, double engineRate)
    {
        Rig r (engineRate);
        r.settings.sounds[0] = soundOf (highNoise, riseFall, exponential);
        r.settings.layers[0] = { pitchFor (300.0), still, 0.5f, 0.0f, 0.1f };
        r.settings.sends[0] = 1.0f;
        r.settings.isString = isString;
        r.settings.wave = { decayKnob, 0.9f, (float) (std::log (hertz / 5.0) / std::log (400.0)) };
        r.update();
        r.engine->play (0);
        return r.play ((int) (0.8 * engineRate));
    };
    for (const double engineRate : { 88200.0, 96000.0, 192000.0 })
    {
        const auto from = (size_t) (0.1 * engineRate), count = (size_t) (0.4 * engineRate);
        const auto string = heard (true, 0.7f, 200.0, engineRate), tube = heard (false, 0.7f, 200.0, engineRate);
        const auto at = [&] (const std::vector<float>& s, double hz) { return amountOf (s, from, count, hz, engineRate); };
        CHECK (at (string, 200.0) > 6.0 * at (string, 215.0) && at (string, 400.0) > 0.1 * at (string, 200.0));
        CHECK (at (tube, 200.0) > 6.0 * at (tube, 215.0) && at (tube, 400.0) < 0.1 * at (tube, 200.0) && at (tube, 600.0) > 0.05 * at (tube, 200.0));
    }
    const auto longer = heard (true, 0.8f, 200.0, rate), shorter = heard (true, 0.3f, 200.0, rate);
    CHECK (rms (longer, 57600, 9600) > 20.0 * rms (shorter, 57600, 9600));
    // Tuned as low as it goes it is an echo: silence, and then the click again.
    const auto echo = heard (true, 0.8f, 5.0, rate);
    CHECK (rms (echo, 9600, 4800) < 0.02 * rms (echo, 19000, 960));
}

// ---- The sequencer

// Which samples a part is struck on, from one channel of the engine.
std::vector<int> strikes (Rig& r, int part, int samples)
{
    std::vector<int> at;
    r.isHeard = true;
    r.engine->takeStruck();
    for (int i = 0; i < samples; ++i)
    {
        r.engine->tick();
        if ((r.engine->takeStruck() >> part & 1u) != 0)
            at.push_back (i);
    }
    return at;
}

void stepsCanAskForMore()
{
    constexpr int step = 12000; // a sixteenth at 120
    Rig r;
    auto& seq = r.engine->motionSequencer();
    seq.patterns().setHit (0, 0, 0, true);
    seq.patterns().setHit (0, 0, 8, true);
    seq.motion().setMove (0, 0, slices, 8, motionOf (slicesAtFirst)); // four
    seq.patterns().setHit (0, 1, 4, true);
    seq.motion().setMove (0, 1, chance, 4, motionOf (0.0f));
    seq.patterns().setHit (0, 2, 4, true);
    seq.motion().setMove (0, 2, chance, 4, motionOf (0.5f));
    r.settings.steps.run = true;
    r.update();
    const auto first = strikes (r, 0, 16 * step);
    CHECK (first.size() == 5 && first[1] == 8 * step && first[2] - first[1] == step / 4 && first[4] - first[1] == 3 * step / 4);
    r.settings.steps.run = false;
    r.engine->setSettings (r.settings);
    r.engine->tick();
    r.settings.steps.run = true;
    r.engine->setSettings (r.settings);
    int never = 0, sometimes = 0;
    for (int bar = 0; bar < 40; ++bar)
        for (int i = 0; i < 16 * step; ++i)
        {
            r.engine->tick();
            const auto struck = r.engine->takeStruck();
            never += (struck >> 1 & 1u) != 0 ? 1 : 0;
            sometimes += (struck >> 2 & 1u) != 0 ? 1 : 0;
        }
    CHECK (never <= 1 && sometimes > 8 && sometimes < 32); // luck is below the very least once in 128

    // An accent is louder
    const auto loud = [] (bool stressed)
    {
        Rig q;
        q.engine->sequencer().setHit (0, 0, 0, true);
        if (stressed)
            q.engine->motionSequencer().motion().setMove (0, 0, stress, 0, motionOf (1.0f));
        q.settings.steps.run = true;
        q.update();
        return rms (q.play (9600), 0, 9600);
    };
    CHECK (db (loud (true) / loud (false)) > 2.5);
}

// A part that leaves out steps goes round sooner, and its recorded knobs with it.
void partsGoRoundByThemselves()
{
    constexpr int step = 12000;
    Rig r;
    auto& seq = r.engine->motionSequencer();
    seq.patterns().setHit (0, 0, 0, true);
    for (const int i : { 14, 15 })
        seq.patterns().setLeftOut (0, 0, i, true);
    seq.motion().setMove (0, 0, pitch, 0, motionOf (0.9f));
    r.settings.steps.run = true;
    r.update();
    const auto at = strikes (r, 0, 48 * step);
    CHECK (at.size() == 4 && at[1] == 14 * step && at[3] == 42 * step);
    CHECK (seq.knob (0, pitch, 0.1f) > 0.85f || seq.patterns().placeNow (0) != 0);

    // While recording, a knob is written down for as many steps as the part has.
    Rig w;
    auto& s = w.engine->motionSequencer();
    for (int i = 3; i < 16; ++i)
        s.patterns().setLeftOut (0, 2, i, true); // three steps
    w.settings.steps.run = w.settings.steps.recording = true;
    w.settings.steps.recordedKnobs = (1u << chance) - 1u;
    w.update();
    w.play (step / 2);
    s.turn (2, send, 0.6f);
    w.play (10 * step);
    int written = 0;
    for (int i = 0; i < stepCount; ++i)
        written += s.motion().move (0, 2, send, i) != 0 ? 1 : 0;
    CHECK (written == 3);
    w.engine->play (2); // and a pad lands on the step the part is on
    CHECK ((s.patterns().pattern (0).hits[2] & 7u) != 0 && (s.patterns().pattern (0).hits[2] >> 3) == 0);
}

void choking()
{
    Rig r;
    r.settings.choked = 0b110;
    for (int l = 0; l < numLayers; ++l)
        r.settings.layers[(size_t) l][release] = 0.9f;
    r.update();
    r.engine->play (2);
    const auto before = r.play (9600);
    r.engine->play (1);
    r.settings.parts[1][firstLevel] = 0.0f; // so only the other could still be heard
    r.update();
    r.play (4800);
    CHECK (rms (r.play (9600), 0, 9600) < 1.0e-3 * rms (before, 0, 9600));
    r.engine->sequencer().setHit (0, 1, 0, true);
    r.engine->sequencer().setHit (0, 2, 0, true);
    r.settings.steps.run = true;
    r.update();
    CHECK (strikes (r, 2, 2000).empty()); // together, only the first of them
}

// ---- Without clicks

void nothingClicks()
{
    for (const int shape : { linear, exponential }) // four peaks a thousandth of a second high are clicks by themselves
    {
        Rig r;
        r.settings.sounds[0] = soundOf (sine, riseFall, shape);
        r.settings.layers[0] = { pitchFor (55.0), still, 0.5f, 0.25f, 0.85f };
        r.update();
        r.isHeard = true;
        const double click = tests::retriggerClickDb (rate, [&r] { return (double) r.engine->tick().mono(); }, [&r] { r.engine->play (0); });
        std::printf ("new hit over the old one, shape %d: %.1f dB\n", shape, click);
        CHECK (click < -40.0);
    }

    // Switches and knobs flicked while a dark note sounds
    const auto flick = [] (const char* what, auto&& change)
    {
        Rig r;
        r.settings.layers[0] = { pitchFor (55.0), still, 0.5f, 0.3f, 1.0f };
        r.settings.sends[0] = 0.6f;
        r.settings.wave = { 0.5f, 0.0f, 0.45f };
        r.update();
        r.engine->play (0);
        r.play (30000);
        tests::ClickFilter filter (rate);
        double click = 0.0, peak = 1.0e-9;
        for (int i = 0; i < 60000; ++i)
        {
            if (i > 9600 && i % 9600 == 0)
            {
                change (r.settings, i / 9600 % 2 == 0);
                r.engine->setSettings (r.settings);
            }
            const double x = r.engine->tick().mono(), y = filter.process (x);
            peak = std::max (peak, std::fabs (x));
            if (i > 4800)
                click = std::max (click, std::fabs (y));
        }
        const double result = 20.0 * std::log10 (click / peak + 1.0e-12);
        std::printf ("%s: %.1f dB\n", what, result);
        CHECK (result < -36.0);
    };
    flick ("LEVEL", [] (Settings& s, bool on) { s.parts[0][firstLevel] = on ? 0.8f : 0.2f; });
    flick ("PAN", [] (Settings& s, bool on) { s.parts[0][pan] = on ? 0.0f : 1.0f; });
    flick ("SEND", [] (Settings& s, bool on) { s.sends[0] = on ? 0.6f : 0.0f; });
    flick ("MODEL", [] (Settings& s, bool on) { s.isString = on; });
    flick ("TUNE", [] (Settings& s, bool on) { s.wave[waveTune] = on ? 0.45f : 0.55f; });
    flick ("MUTE", [] (Settings& s, bool on) { s.muted = on ? 1u : 0u; });
    flick ("PITCH", [] (Settings& s, bool on) { s.layers[0][pitch] = on ? pitchFor (55.0) : pitchFor (80.0); });
}

// Turned up as far as everything goes it stays within bounds, and with nothing to play it is silent.
void itStaysWithinBounds()
{
    Rig r;
    for (int l = 0; l < numLayers; ++l)
    {
        r.settings.sounds[(size_t) l] = l * 7 % numSounds;
        r.settings.layers[(size_t) l] = { 0.1f * (float) (l % 9), 1.0f, 1.0f, 0.0f, 1.0f };
    }
    for (auto& p : r.settings.parts)
        p = { 1.0f, 1.0f, 0.5f, 1.0f, 1.0f, 0.5f, 1.0f };
    r.settings.sends.fill (1.0f);
    r.settings.wave = { 1.0f, 1.0f, 0.6f };
    r.settings.isString = true;
    r.settings.volume = 1.0f;
    r.update();
    for (int p = 0; p < numParts; ++p)
        r.engine->play (p);
    float most = 0.0f;
    for (const auto& s : r.playStereo (192000))
        most = std::max ({ most, std::fabs (s.left), std::fabs (s.right) });
    CHECK (most <= 1.0f && most > 0.3f);

    Rig quiet;
    float any = 0.0f;
    for (const float s : quiet.play (9600))
        any = std::max (any, std::fabs (s));
    CHECK (any <= 0.0f);
}
} // namespace

int main()
{
    theSourcesSoundAsTheyShould();
    whatMovesThePitch();
    theShapesOfALayer();
    theThreeWaysToSpoilIt();
    theWaveGuideRings();
    stepsCanAskForMore();
    partsGoRoundByThemselves();
    choking();
    nothingClicks();
    itStaysWithinBounds();
    if (failures == 0)
        std::printf ("All Volca Drum engine tests passed\n");
    return failures == 0 ? 0 : 1;
}
