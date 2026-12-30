// Unit tests for the Volca Kick's resonator, click, amplifier and drive, its sequencer, rolls and touch effects. Plain executable, run by CTest.

#include "Audio/VolcaKickEngine.h"

#include <Sequencer/NoteText.h>
#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace
{
int failures = 0;
using namespace omega;
using namespace omega::volcakick;
constexpr double rate = 96000.0;

struct Rig
{
    explicit Rig (double engineRate = rate) : sampleRate (engineRate), engine (std::make_unique<VolcaKickEngine>())
    {
        for (size_t i = 0; i < settings.knobs.size(); ++i)
            settings.knobs[i] = knobSpecs[i].defaultValue;
        settings.steps.run = settings.steps.hostSync = false;
        update();
    }
    // Before anything is heard the knobs are at once where they are put.
    void update()
    {
        if (! isHeard)
            engine->prepare (sampleRate);
        engine->setSettings (settings);
        if (! isHeard)
            engine->prepare (sampleRate);
    }
    void plain() // the bare note: no bend, click or drive
    {
        settings.knobs[bend] = settings.knobs[pulse] = settings.knobs[drive] = 0.0f;
        settings.knobs[tone] = 1.0f;
        update();
    }
    std::vector<float> play (int samples)
    {
        isHeard = true;
        std::vector<float> out ((size_t) samples);
        for (auto& s : out)
            s = engine->tick();
        return out;
    }
    double sampleRate;
    bool isHeard = false;
    std::unique_ptr<VolcaKickEngine> engine;
    Settings settings;
};

float peakOf (const std::vector<float>& s, size_t from = 0)
{
    float m = 0.0f;
    for (size_t i = from; i < s.size(); ++i)
        m = std::max (m, std::fabs (s[i]));
    return m;
}
double rms (const std::vector<float>& s, size_t from, size_t count)
{
    double sum = 0.0;
    for (size_t i = from; i < from + count; ++i)
        sum += (double) s[i] * s[i];
    return std::sqrt (sum / (double) count);
}
double db (double ratio) { return 20.0 * std::log10 (ratio + 1.0e-12); }

// The pitch, from the shift at which the sound is most like itself.
double pitchOf (const std::vector<float>& s, size_t from, double low, double high, double sampleRate = rate)
{
    const int window = (int) (0.1 * sampleRate);
    double best = -1.0e9, at = 0.0;
    std::vector<double> like;
    const int first = (int) (sampleRate / high), last = (int) (sampleRate / low);
    for (int lag = first; lag <= last; ++lag)
    {
        double sum = 0.0;
        for (int i = 0; i < window; ++i)
            sum += (double) s[from + (size_t) i] * s[from + (size_t) (i + lag)];
        like.push_back (sum);
        if (sum > best) { best = sum; at = lag; }
    }
    const int i = (int) at - first;
    if (i > 0 && i + 1 < (int) like.size())
        at += 0.5 * (like[(size_t) i - 1] - like[(size_t) i + 1]) / (like[(size_t) i - 1] - 2.0 * like[(size_t) i] + like[(size_t) i + 1]);
    return sampleRate / at;
}
bool near (double a, double b, double cents) { return std::fabs (1200.0 * std::log2 (a / b)) < cents; }

// How much of one frequency there is.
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

double hertz (int note) { return 440.0 * std::exp2 ((note - 69) / 12.0); }

void keysAreInTune()
{
    for (const double sampleRate : { 88200.0, 96000.0, 192000.0 })
        for (const int note : { 33, 45, 57 })
        {
            Rig r (sampleRate);
            r.plain();
            r.settings.sustain = true;
            r.update();
            r.engine->noteOn (note, 100);
            const auto s = r.play ((int) (0.35 * sampleRate));
            CHECK (near (pitchOf (s, 9600, hertz (note) * 0.8, hertz (note) * 1.25, sampleRate), hertz (note), 8.0));
        }
    // Fully left, PITCH makes the first key the lowest A; and the octave functions add up.
    const auto heard = [] (float knobAt, bool one, bool two)
    {
        Rig r;
        r.plain();
        r.settings.knobs[decay] = 1.0f;
        r.settings.knobs[pitch] = knobAt;
        r.settings.octave = one;
        r.settings.twoOctaves = two;
        r.update();
        r.engine->noteOn (45, 100);
        const double like = hertz (33) * std::exp2 (3.0 * knobAt + (one ? 1 : 0) + (two ? 2 : 0));
        return pitchOf (r.play (40000), 9600, like * 0.8, like * 1.25) / like;
    };
    CHECK (near (heard (0.0f, false, false), 1.0, 8.0) && near (heard (0.0f, true, true), 1.0, 8.0) && near (heard (1.0f, false, false), 1.0, 8.0));
}

// How many times the wave crosses zero upwards in a stretch, as a pitch.
double crossings (const std::vector<float>& s, size_t from, size_t count)
{
    int n = 0;
    for (size_t i = from + 1; i < from + count; ++i)
        n += s[i - 1] < 0.0f && s[i] >= 0.0f ? 1 : 0;
    return n * rate / (double) count;
}

void theBendFallsOrRises()
{
    const auto play = [] (bool upwards, float timeKnob)
    {
        Rig r;
        r.plain();
        r.settings.knobs[bend] = 0.7f;
        r.settings.knobs[bendTime] = timeKnob;
        r.settings.knobs[decay] = 0.8f;
        r.settings.effects = upwards ? 1u << reverseFx : 0u;
        r.update();
        r.engine->noteOn (57, 100); // 220 Hz
        return r.play (96000);
    };
    const auto down = play (false, 0.7f), up = play (true, 0.7f), quick = play (false, 0.2f);
    const double first = crossings (down, 0, 2400), later = crossings (down, 60000, 24000), low = crossings (up, 480, 9600), quickly = crossings (quick, 4800, 9600);
    std::printf ("  the bend: %.0f Hz at first, %.0f later; reversed %.0f; quick %.0f\n", first, later, low, quickly);
    CHECK (first > 1000.0 && later > 215.0 && later < 226.0 && low < 190.0 && quickly < 240.0 && crossings (up, 60000, 24000) > 210.0);
}

void theAmplifierHasItsShape()
{
    const auto levels = [] (float attackKnob, float decayKnob, bool holds, int down)
    {
        Rig r;
        r.plain();
        r.settings.knobs[attack] = attackKnob;
        r.settings.knobs[decay] = decayKnob;
        r.settings.sustain = holds;
        r.update();
        r.engine->noteOn (57, 100);
        auto s = r.play (down);
        r.engine->noteOff (57);
        const auto more = r.play (96000);
        s.insert (s.end(), more.begin(), more.end());
        return std::array { rms (s, 960, 1920), rms (s, 48000, 4800), rms (s, 90000, 4800) };
    };
    const auto quick = levels (0.0f, 0.3f, false, 60000), slow = levels (0.9f, 0.8f, false, 60000), held = levels (0.0f, 0.3f, true, 60000);
    CHECK (quick[0] > 0.03 && quick[1] < 0.01 * quick[0]); // falls though the key is down
    CHECK (slow[0] < 0.4 * quick[0] && slow[1] > slow[0]);
    CHECK (held[1] > 0.9 * held[0] && held[2] < 0.05 * held[0]); // SUSTAIN: only after the key
}

void theClickHasAColour()
{
    const auto play = [] (float colourKnob, float levelKnob)
    {
        Rig r;
        r.plain();
        r.settings.knobs[colour] = colourKnob;
        r.settings.knobs[pulse] = levelKnob;
        r.update();
        r.engine->noteOn (33, 100);
        const auto s = r.play (4800);
        return amountOf (s, 0, 1000, 4000.0) + amountOf (s, 0, 1000, 6000.0);
    };
    const double none = play (1.0f, 0.0f), bright = play (1.0f, 1.0f), dark = play (0.1f, 1.0f);
    CHECK (bright > 5.0 * none && bright > 4.0 * dark);
}

void driveAndToneWork()
{
    const auto play = [] (float driveKnob, float toneKnob)
    {
        Rig r;
        r.plain();
        r.settings.knobs[drive] = driveKnob;
        r.settings.knobs[tone] = toneKnob;
        r.settings.knobs[decay] = 1.0f;
        r.update();
        r.engine->noteOn (45, 100);
        const auto s = r.play (60000);
        return std::array { amountOf (s, 9600, 48000, 110.0), amountOf (s, 9600, 48000, 550.0) };
    };
    const auto clean = play (0.0f, 1.0f), hard = play (1.0f, 1.0f), dull = play (1.0f, 0.2f);
    std::printf ("  the fifth part of the wave: %.1f dB clean, %.1f dB driven, %.1f dB with TONE down\n", db (clean[1] / clean[0]), db (hard[1] / hard[0]), db (dull[1] / dull[0]));
    CHECK (hard[1] / hard[0] > 3.0 * clean[1] / clean[0] && dull[1] / dull[0] < 0.5 * hard[1] / hard[0]);
}

void notesDoNotClick()
{
    Rig r;
    r.plain();
    r.settings.knobs[decay] = 0.9f;
    r.settings.knobs[tone] = 0.6f;
    r.settings.knobs[bend] = 0.2f;
    r.update();
    int n = 0;
    const double click = tests::retriggerClickDb (rate, [&] { return r.engine->tick(); }, [&] { r.engine->noteOn (n % 3 == 0 ? 33 : 38, 100); ++n; });
    std::printf ("  new note: %.1f dB\n", click);
    CHECK (click < -45.0);

    // The touch effects that switch the sound: silence and the octaves
    for (const int effect : { (int) muteFx, (int) octaveFx, (int) sustainFx })
    {
        Rig q;
        q.plain();
        q.settings.sustain = true;
        q.settings.knobs[tone] = 0.6f;
        q.update();
        q.isHeard = true;
        q.engine->noteOn (33, 100);
        int turn = 0;
        const double switched = tests::retriggerClickDb (rate, [&] { return q.engine->tick(); }, [&] { q.settings.effects = ++turn % 2 != 0 ? 1u << effect : 0u; q.update(); });
        std::printf ("  touch effect %d: %.1f dB\n", effect, switched);
        CHECK (switched < -45.0);
    }
}

// Nothing on the panel, however it is set, makes it run away.
void everySettingIsSafe()
{
    std::uint32_t random = 7;
    const auto next = [&] { random = random * 1664525u + 1013904223u; return (float) (random >> 8) / 16777216.0f; };
    Rig r;
    float most = 0.0f;
    bool isFinite = true;
    for (int i = 0; i < 150; ++i)
    {
        for (size_t k = 0; k < r.settings.knobs.size(); ++k)
            if (k != (size_t) tempo && k != (size_t) swing)
                r.settings.knobs[k] = i % 3 == 0 ? std::round (next()) : next();
        r.settings.sustain = next() > 0.5f;
        r.settings.roll = (int) (next() * 6.99f);
        r.settings.effects = next() > 0.5f ? (std::uint32_t) (65535.0f * next()) & ~(1u << muteFx) : 0u;
        r.settings.steps.run = next() > 0.5f;
        r.update();
        r.engine->noteOn (20 + (int) (70.0f * next()), 100);
        for (const float s : r.play (3000))
        {
            isFinite = isFinite && std::isfinite (s);
            most = std::max (most, std::fabs (s));
        }
    }
    CHECK (isFinite && most <= 1.0f && most > 0.1f);
}

// ---- The sequence

Rig playing (const char* line, float bpm = 120.0f, int length = 64) // at 120 a step is 12000 samples
{
    Rig r;
    r.plain();
    r.settings.knobs[tempo] = bpm;
    r.settings.knobs[decay] = 0.2f;
    r.engine->sequencer().setLength (0, length);
    writeNotes (r.engine->sequencer(), r.engine->notes(), 0, 0, line);
    r.settings.steps.run = true;
    r.update();
    return r;
}

// Where the kick is struck, in samples: where the sound rises out of near silence.
std::vector<int> strikes (Rig& r, int samples)
{
    r.isHeard = true;
    std::vector<int> at;
    float level = 0.0f;
    bool isUp = false;
    for (int i = 0; i < samples; ++i)
    {
        level = std::max (0.9985f * level, std::fabs (r.engine->tick()));
        if (! isUp && level > 0.05f)
            at.push_back (i);
        isUp = isUp ? level > 0.02f : level > 0.05f;
    }
    return at;
}

void stepsPlayTheirNotes()
{
    auto r = playing ("A1 . C2 D2 - .");
    std::vector<int> heard;
    r.play (3000);
    for (int i = 0; i < 6; ++i)
    {
        heard.push_back (r.engine->noteSounding());
        r.play (12000);
    }
    CHECK ((heard == std::vector<int> { 33, -1, 36, 38, 38, -1 }));
}

void rollsAreInTime()
{
    // How many strikes in four steps, from a line with a single note
    for (int roll = 1; roll < numRolls; ++roll)
    {
        auto r = playing ("A3 . . . . . . . . . . . . . . .", 60.0f);
        r.settings.knobs[decay] = 0.0f;
        r.settings.roll = roll;
        r.update();
        const auto at = strikes (r, 24000 * 12 - 200);
        std::printf ("  roll %s: %d strikes in 12 steps, first at %d\n", rollNames[roll], (int) at.size(), at.empty() ? -1 : at[0]);
        CHECK ((int) at.size() == (int) std::lround (12.0 * strikesPerStep[roll]));
        const double gap = 24000.0 / strikesPerStep[roll];
        for (size_t i = 0; i < at.size(); ++i)
            CHECK (std::fabs (at[i] - at[0] - gap * (double) i) < 150.0);
    }
    // Under a key while nothing plays, and over with it
    Rig r;
    r.plain();
    r.settings.knobs[decay] = 0.0f;
    r.settings.knobs[tempo] = 60.0f;
    r.settings.effects = 1u << 4; // 2/1
    r.update();
    r.engine->noteOn (57, 100);
    CHECK (strikes (r, 47000).size() == 4);
    r.engine->noteOff (57);
    r.play (12000);
    CHECK (strikes (r, 48000).empty());
}

void stepsAreStressedAndSlid()
{
    const auto loudness = [] (const char* line)
    {
        auto r = playing (line);
        r.settings.knobs[accent] = 1.0f;
        r.update();
        return rms (r.play (6000), 1000, 3000);
    };
    CHECK (loudness ("A2! . . .") > 1.3 * loudness ("A2 . . ."));

    // A slide carries the pitch on without another strike
    const auto second = [] (const char* line)
    {
        auto r = playing (line);
        r.settings.knobs[decay] = 0.45f;
        r.update();
        const auto s = r.play (48000);
        return std::pair { rms (s, 13000, 4000), pitchOf (s, 20000, 180.0, 260.0) };
    };
    const auto struck = second ("A2 A3 . ."), slid = second ("A2~ A3 . .");
    std::printf ("  the second note: %.4f struck, %.4f slid, at %.0f Hz\n", struck.first, slid.first, slid.second);
    CHECK (slid.first < 0.8 * struck.first && slid.first > 0.001 && std::fabs (slid.second - 220.0) < 8.0);
}

void aLoopGoesRound()
{
    auto r = playing ("A2 . . . . . . . . . . . . . . .", 120.0f);
    r.settings.knobs[decay] = 0.0f;
    r.update();
    r.play (13000); // into the second step
    r.settings.effects = 1u << loopFx;
    r.update();
    CHECK (strikes (r, 12000 * 12).size() >= 2);
}

void playingIsWrittenDown()
{
    auto r = playing ("A1 .");
    r.settings.steps.recording = true;
    r.update();
    r.play (12000 * 4 + 500);
    r.engine->noteOn (50, 100); // on the fifth step, for two and a half
    r.play (30000);
    r.engine->noteOff (50);
    r.play (1000);
    const auto n = r.engine->notes().note (0, 0, 4);
    CHECK (n.note == 50 && std::abs (n.length - 40) <= 1);
}

void longSequencesRememberKnobs()
{
    const auto lastStep = [] (std::uint32_t effects)
    {
        auto r = playing ("A3", 600.0f); // a step is 2400 samples
        for (int step = 48; step < 64; ++step)
            r.engine->motionSequencer().motion().setMove (0, 0, tone, step, motionOf (0.0f));
        r.settings.effects = effects;
        r.update();
        const auto s = r.play (2400 * 64);
        return rms (s, 2400 * 46, 2000) / rms (s, 2400 * 62, 2000);
    };
    CHECK (lastStep (0) > 1.8 && lastStep (1u << noMotionFx) < 1.2);
}
} // namespace

int main()
{
    keysAreInTune();
    theBendFallsOrRises();
    theAmplifierHasItsShape();
    theClickHasAColour();
    driveAndToneWork();
    notesDoNotClick();
    everySettingIsSafe();
    stepsPlayTheirNotes();
    rollsAreInTime();
    stepsAreStressedAndSlid();
    aLoopGoesRound();
    playingIsWrittenDown();
    longSequencesRememberKnobs();
    if (failures == 0)
        std::printf ("All Volca Kick engine tests passed\n");
    return failures == 0 ? 0 : 1;
}
