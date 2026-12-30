// Unit tests for the Volca Beats' drums, its stutter and its recorded knobs. Plain executable, run by CTest.
// With "levels" as argument it prints how loud and how long each part is.

#include "Audio/VolcaBeatsEngine.h"

#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>
#include <string_view>
#include <vector>

namespace
{
int failures = 0;
using namespace omega::volcabeats;
constexpr double rate = 96000.0;

struct Rig
{
    explicit Rig (double sampleRate = rate) : engine (std::make_unique<VolcaBeatsEngine>())
    {
        for (size_t i = 0; i < settings.knobs.size(); ++i)
            settings.knobs[i] = knobSpecs[i].defaultValue;
        settings.times.fill (0.5f);
        settings.speeds.fill (0.5f);
        settings.steps.run = settings.steps.hostSync = false;
        update();
        engine->prepare (sampleRate);
        update();
    }
    void update() { engine->setSettings (settings); }
    std::vector<float> play (int samples)
    {
        std::vector<float> out ((size_t) samples);
        for (auto& s : out)
            s = engine->tick();
        return out;
    }
    std::unique_ptr<VolcaBeatsEngine> engine;
    Settings settings;
};

float peak (const std::vector<float>& s, size_t from = 0, size_t to = ~size_t { 0 })
{
    float m = 0.0f;
    for (size_t i = from; i < std::min (to, s.size()); ++i)
        m = std::max (m, std::fabs (s[i]));
    return m;
}
double rms (const std::vector<float>& s, size_t from, size_t count)
{
    double sum = 0.0;
    for (size_t i = from; i < std::min (from + count, s.size()); ++i)
        sum += (double) s[i] * s[i];
    return std::sqrt (sum / (double) count);
}
double db (double ratio) { return 20.0 * std::log10 (ratio + 1.0e-12); }

// How often the wave goes up through the middle, in hertz.
double pitchOf (const std::vector<float>& s, size_t from, size_t count, double sampleRate = rate)
{
    size_t first = 0, last = 0;
    int crossings = 0;
    for (size_t i = from + 1; i < from + count; ++i)
        if (s[i - 1] < 0.0f && s[i] >= 0.0f)
        {
            (crossings++ == 0 ? first : last) = i;
        }
    return crossings < 2 ? 0.0 : sampleRate * (crossings - 1) / (double) (last - first);
}
// How bright: the share of it in the steps from one sample to the next.
double brightness (const std::vector<float>& s)
{
    double steps = 0.0, all = 1.0e-20;
    for (size_t i = 1; i < s.size(); ++i)
    {
        steps += (double) (s[i] - s[i - 1]) * (s[i] - s[i - 1]);
        all += (double) s[i] * s[i];
    }
    return std::sqrt (steps / all);
}

std::vector<float> hit (int part, std::initializer_list<std::pair<int, float>> knobs = {}, int samples = 48000, double sampleRate = rate)
{
    Rig r (sampleRate);
    for (const auto& [k, v] : knobs)
        r.settings.knobs[(size_t) k] = v;
    r.update();
    r.play (4000);
    r.engine->play (part);
    return r.play (samples);
}

// ---- The drums

void everyPartSoundsAndEnds()
{
    for (const double sampleRate : { 88200.0, 96000.0, 192000.0 })
        for (int p = 0; p < numParts; ++p)
        {
            const auto s = hit (p, {}, (int) (4.0 * sampleRate), sampleRate);
            CHECK (peak (s) > 0.05f && peak (s) <= 1.0f);
            CHECK (peak (s, s.size() - 4800) < 1.0e-3f);
        }
}

void theyAreAlikeAtEveryRate()
{
    for (int p = 0; p < numParts; ++p)
    {
        const auto slow = hit (p, {}, 22050, 88200.0), fast = hit (p, {}, 48000, 192000.0);
        CHECK (std::fabs (db (rms (slow, 0, 22050) / rms (fast, 0, 48000))) < 1.0);
    }
}

void knobsDoWhatTheySay()
{
    const auto note = [] (int part, int knob, float v) { return pitchOf (hit (part, { { knob, v }, { click, 0.0f }, { snappy, 0.0f }, { kickDecay, 0.8f }, { snareDecay, 1.0f }, { tomDecay, 1.0f } }), 9600, 19200); };
    for (const auto& [part, knob] : { std::pair { kick, kickPitch }, { snare, snarePitch }, { loTom, loPitch }, { hiTom, hiPitch } })
    {
        const double low = note (part, knob, 0.0f), high = note (part, knob, 1.0f);
        std::printf ("  %s: %.0f to %.0f Hz\n", partNames[part], low, high);
        CHECK (low > 30.0 && high > 2.0 * low && high < 450.0);
    }
    CHECK (note (hiTom, hiPitch, 0.5f) > note (loTom, loPitch, 0.5f));
    for (const auto& [part, knob] : { std::pair { kick, kickDecay }, { snare, snareDecay }, { loTom, tomDecay }, { closedHat, closedDecay }, { openHat, openDecay } })
    {
        const std::pair<int, float> dry { snappy, 0.0f };
        CHECK (rms (hit (part, { { knob, 1.0f }, dry }), 7200, 4800) > 4.0 * rms (hit (part, { { knob, 0.0f }, dry }), 7200, 4800));
    }
    CHECK (brightness (hit (kick, { { click, 1.0f } })) > 1.5 * brightness (hit (kick, { { click, 0.0f } })));
    CHECK (brightness (hit (snare, { { snappy, 1.0f } })) > 3.0 * brightness (hit (snare, { { snappy, 0.0f } })));
    // A slow clock leaves few, tall steps: rougher, though no quieter.
    const auto rough = hit (openHat, { { grain, 0.0f } }), fine = hit (openHat, { { grain, 1.0f } });
    CHECK (peak (rough) / rms (rough, 0, 9600) > 1.3 * peak (fine) / rms (fine, 0, 9600));
    CHECK (std::fabs (db (rms (rough, 0, 9600) / rms (fine, 0, 9600))) < 4.0);
}

void aClosedHatShutsTheOpenOne()
{
    Rig r;
    r.settings.knobs[openDecay] = 1.0f;
    r.settings.knobs[closedDecay] = 0.0f;
    r.update();
    r.engine->play (openHat);
    r.play (4800);
    r.engine->play (closedHat);
    const auto s = r.play (9600);
    CHECK (peak (s, 6000) < 0.02f * peak (s));
}

void speedTurnsTheRecordings()
{
    const auto note = [] (float knob)
    {
        Rig r;
        r.settings.speeds.fill (knob);
        r.update();
        r.engine->play (claves);
        return pitchOf (r.play (4800), 400, 1400);
    };
    const double middle = note (0.5f);
    CHECK (std::fabs (middle - 2480.0) < 60.0);
    CHECK (std::fabs (note (0.25f) / middle - 0.5) < 0.05);
    CHECK (std::fabs (note (0.75f) / middle - 2.0) < 0.15);
}

void newHitsDoNotClick()
{
    // Dark sounds only: the hats and the recordings are all above what the check listens for.
    for (const int part : { (int) kick, (int) snare, (int) loTom, (int) hiTom })
    {
        Rig r;
        for (const int k : { (int) click, (int) snappy, (int) kickPitch, (int) snarePitch, (int) loPitch, (int) hiPitch })
            r.settings.knobs[(size_t) k] = 0.0f;
        for (const int k : { (int) kickDecay, (int) snareDecay, (int) tomDecay })
            r.settings.knobs[(size_t) k] = 0.8f;
        r.update();
        const double sound = omega::tests::retriggerClickDb (rate, [&] { return (double) r.engine->tick(); }, [&] { r.engine->play (part); });
        std::printf ("  a new %s over the old one: %.1f dB\n", partNames[part], sound);
        CHECK (sound < -45.0);
    }
}

void levelsMutesAndTheSocket()
{
    const double full = peak (hit (kick, { { firstLevel + kick, 1.0f }, { volume, 0.2f } })), half = peak (hit (kick, { { firstLevel + kick, 0.5f }, { volume, 0.2f } }));
    CHECK (full > 2.5 * half && half > 0.0);
    Rig r;
    r.settings.muted = 1u << kick;
    r.update();
    r.play (2000);
    r.engine->play (kick);
    CHECK (peak (r.play (9600)) < 1.0e-4f);
    r.engine->play (snare);
    CHECK (peak (r.play (9600)) > 0.05f);
}

// ---- The stutter

std::vector<int> strikes (Rig& r, int part, int samples)
{
    std::vector<int> at;
    r.engine->takeStruck();
    r.engine->play (part);
    for (int i = 0; i < samples; ++i)
    {
        if ((r.engine->takeStruck() >> part & 1u) != 0)
            at.push_back (i);
        r.engine->tick();
    }
    return at;
}

void aStutterStrikesAgain()
{
    Rig r;
    CHECK (strikes (r, clap, 96000).size() == 1); // DEPTH all the way down: none
    r.settings.depths[clap] = 0.5f;
    r.settings.times[clap] = 0.5f;
    r.update();
    const auto at = strikes (r, clap, 3 * 96000);
    CHECK (at.size() > 5 && at.size() < 25);
    const double wanted = stutterSeconds (0.5f) * rate;
    for (size_t i = 1; i < at.size(); ++i)
        CHECK (std::fabs (at[i] - at[i - 1] - wanted) < 3.0);
    CHECK (strikes (r, kick, 96000).size() == 1); // the clap's alone

    // Each is softer than the one before.
    r.settings.times[clap] = 1.0f;
    r.update();
    r.play (4 * 96000);
    r.engine->play (clap);
    const int gap = (int) (stutterSeconds (1.0f) * rate);
    const auto s = r.play (3 * gap);
    const float first = peak (s, 0, (size_t) gap), second = peak (s, (size_t) gap, 2 * (size_t) gap), third = peak (s, 2 * (size_t) gap);
    CHECK (second < 0.9f * first && third < 0.9f * second && third > 0.0f);

    // Global: every part has the one for all.
    r.settings.stutterAll = true;
    r.settings.depths[allParts] = 0.3f;
    r.update();
    CHECK (strikes (r, kick, 96000).size() > 2);
    r.engine->play (kick);
    r.engine->stopStutter();
    r.engine->takeStruck();
    r.play (96000);
    CHECK (r.engine->takeStruck() == 0);
}

// ---- The sequencer

// A knob turned while recording is written into all 64 steps, and only the knobs that are to be recorded are.
void motionIsWrittenOverSixtyFourSteps()
{
    Rig r;
    auto pattern = r.engine->sequencer().pattern (0);
    pattern.length = 64;
    r.engine->sequencer().setPattern (0, pattern);
    r.settings.knobs[tempo] = 600.0f;
    r.settings.steps.run = r.settings.steps.recording = true;
    r.settings.steps.recordedKnobs = 1u << speed;
    r.update();
    auto& motion = r.engine->motionSequencer().motion();
    const int step = (int) (rate * 60.0 / 600.0 / 4.0);
    r.play (step / 2);
    for (int i = 0; i < 64; ++i)
    {
        r.engine->motionSequencer().turn (agogo, speed, (float) i / 63.0f);
        r.engine->motionSequencer().turn (agogo, stutterDepth, 0.5f);
        r.play (step);
    }
    int written = 0;
    for (int i = 0; i < 64; ++i)
        written += motion.move (0, agogo, speed, i) != 0 ? 1 : 0;
    CHECK (written == 64);
    CHECK (motion.move (0, agogo, speed, 50) > motion.move (0, agogo, speed, 20));
    CHECK (! motion.hasMoves (0, agogo, stutterDepth));
}

void aRecordedStutterPlays()
{
    Rig r;
    r.engine->sequencer().setHit (0, clap, 0, true);
    r.engine->sequencer().setHit (0, clap, 8, true);
    r.engine->motionSequencer().motion().setMove (0, clap, stutterDepth, 8, omega::motionOf (0.6f));
    r.settings.times[clap] = 0.2f;
    r.settings.steps.run = true;
    r.update();
    int before = 0, after = 0;
    for (int i = 0; i < 2 * 96000 - 100; ++i)
    {
        r.engine->tick();
        if ((r.engine->takeStruck() >> clap & 1u) != 0)
            ++(i < 96000 ? before : after);
    }
    CHECK (before == 1);
    CHECK (after > 3);
}

int printLevels()
{
    for (int p = 0; p < numParts; ++p)
    {
        const auto s = hit (p, { { firstLevel + p, 0.7f } }, 192000);
        const float top = peak (s);
        size_t end = s.size();
        while (end > 0 && std::fabs (s[end - 1]) < 0.01f * top)
            --end;
        if (p == openHat)
            for (const float g : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f })
            {
                const auto rough = hit (p, { { firstLevel + p, 0.7f }, { grain, g } });
                std::printf ("  grain %.2f: peak %.1f dB, %.1f dB\n", g, db (peak (rough)), db (rms (rough, 0, 9600)));
            }
        std::printf ("%-11s peak %6.1f dB, first 0.1 s %6.1f dB, %.2f s, brightness %.3f\n", partNames[p], db (top), db (rms (s, 0, 9600)), (double) end / rate, brightness (s));
    }
    return 0;
}
} // namespace

int main (int count, char** arguments)
{
    if (count > 1 && std::string_view (arguments[1]) == "levels")
        return printLevels();
    everyPartSoundsAndEnds();
    theyAreAlikeAtEveryRate();
    knobsDoWhatTheySay();
    aClosedHatShutsTheOpenOne();
    speedTurnsTheRecordings();
    newHitsDoNotClick();
    levelsMutesAndTheSocket();
    aStutterStrikesAgain();
    motionIsWrittenOverSixtyFourSteps();
    aRecordedStutterPlays();
    std::printf (failures == 0 ? "All Volca Beats engine tests passed\n" : "%d Volca Beats engine check(s) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
