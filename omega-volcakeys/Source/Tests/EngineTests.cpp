// Unit tests for the Volca Keys' oscillators, envelope and echo, and its sequencer of chords. Plain executable, run by CTest.

#include "Audio/VolcaKeysEngine.h"

#include <Sequencer/NoteText.h>
#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace
{
int failures = 0;
using namespace omega;
using namespace omega::volcakeys;
constexpr double rate = 96000.0;

struct Rig
{
    explicit Rig (double sampleRate = rate) : engine (std::make_unique<VolcaKeysEngine>())
    {
        for (size_t i = 0; i < settings.knobs.size(); ++i)
            settings.knobs[i] = knobSpecs[i].defaultValue;
        settings.steps.run = settings.steps.hostSync = false;
        update();
        engine->prepare (sampleRate);
        update();
    }
    void update() { engine->setSettings (settings); }
    void open() { settings.knobs[cutoff] = settings.knobs[sustain] = 1.0f; settings.knobs[cutoffEg] = settings.knobs[peak] = settings.knobs[detune] = 0.0f; update(); }
    std::vector<float> play (int samples)
    {
        std::vector<float> out ((size_t) samples);
        for (auto& s : out)
            s = engine->tick();
        return out;
    }
    std::unique_ptr<VolcaKeysEngine> engine;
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
    const int window = 9600;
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
        for (const int note : { 41, 55, 67 })
        {
            Rig r (sampleRate);
            r.open();
            r.engine->noteOn (note, 100);
            const auto s = r.play ((int) (0.35 * sampleRate));
            CHECK (near (pitchOf (s, 9600, hertz (note) * 0.8, hertz (note) * 1.25, sampleRate), hertz (note), 8.0));
        }
    Rig r;
    r.settings.footage = 0; // 32'
    r.open();
    r.engine->noteOn (69, 100);
    CHECK (near (pitchOf (r.play (40000), 9600, 80.0, 140.0), 110.0, 8.0));
}

std::vector<float> chordOf (Rig& r, std::initializer_list<int> notes, int samples = 96000)
{
    for (const int n : notes)
        r.engine->noteOn (n, 100);
    return r.play (samples);
}

void voicesDoWhatTheKnobSays()
{
    const auto parts = [] (int voicing, std::initializer_list<int> notes)
    {
        Rig r;
        r.settings.voicing = voicing;
        r.open();
        const auto s = chordOf (r, notes);
        return std::array { amountOf (s, 24000, 72000, hertz (45)), amountOf (s, 24000, 72000, hertz (52)), amountOf (s, 24000, 72000, hertz (57)), amountOf (s, 24000, 72000, hertz (61)) };
    };
    const auto chord = parts (poly, { 45, 52, 61 }), last = parts (unison, { 45, 52, 61 }), single = parts (unison, { 45 }), eight = parts (octaves, { 45 }), five = parts (fifth, { 45 });
    std::printf ("  a chord %.3f %.3f %.3f; its last note %.3f %.3f %.3f\n", chord[0], chord[1], chord[3], last[0], last[1], last[3]);
    CHECK (chord[0] > 0.02 && chord[1] > 0.02 && chord[3] > 0.02);
    CHECK (last[3] > 0.05 && last[0] < 0.05 * last[3] && last[1] < 0.05 * last[3]);
    CHECK (single[0] > 0.05 && single[1] < 0.02 * single[0]);
    CHECK (eight[2] / eight[0] > 1.3 * single[2] / single[0]); // an octave more than the sawtooth has
    CHECK (five[1] > 0.2 * five[0]);

    // As a ring modulator, two notes give their sum and difference, which are in neither.
    Rig r;
    r.settings.voicing = polyRing;
    r.open();
    const auto s = chordOf (r, { 57, 64, 64 });
    const double sum = amountOf (s, 24000, 72000, hertz (57) + hertz (64)), difference = amountOf (s, 24000, 72000, hertz (64) - hertz (57));
    std::printf ("  the ring's sum and difference: %.3f, %.3f\n", sum, difference);
    CHECK (sum > 0.01 && difference > 0.01);
}

// A fourth note takes the place of the oldest, and a chord let go together rings on whole.
void chordsShareThreeOscillators()
{
    Rig r;
    r.settings.knobs[decay] = 0.8f;
    r.open();
    chordOf (r, { 45, 52, 57, 61 }, 9600);
    std::vector<int> down;
    for (int i = 0; i < numOscillators; ++i)
        down.push_back (r.engine->noteSounding (i));
    std::sort (down.begin(), down.end());
    CHECK ((down == std::vector<int> { 52, 57, 61 }));
    for (const int n : { 52, 57, 61, 45 })
    {
        r.engine->noteOff (n);
        r.play (300);
    }
    const auto s = r.play (72000);
    const double a = amountOf (s, 9600, 48000, hertz (52)), b = amountOf (s, 9600, 48000, hertz (57)), c = amountOf (s, 9600, 48000, hertz (61));
    CHECK (a > 0.005 && b > 0.005 && c > 0.005);

    // One let go while the others are held goes quiet.
    Rig q;
    q.settings.knobs[decay] = 0.8f;
    q.open();
    chordOf (q, { 45, 52, 61 }, 9600);
    q.engine->noteOff (52);
    q.play (9600);
    const auto left = q.play (48000);
    CHECK (amountOf (left, 0, 48000, hertz (52)) < 0.05 * amountOf (left, 0, 48000, hertz (61)));
}

void theEchoRepeats()
{
    const auto play = [] (bool followsTempo)
    {
        Rig r;
        r.settings.knobs[feedback] = 0.6f;
        r.settings.knobs[tempo] = 120.0f; // a beat is 48000 samples
        r.settings.delayFollowsTempo = followsTempo;
        r.settings.knobs[decay] = 0.0f;
        r.open();
        r.settings.knobs[delayTime] = followsTempo ? 0.55f : (float) (std::log (0.4 / 0.012) / std::log (75.0)); // half a beat, 0.4 s
        r.update();
        r.play (30000);
        r.engine->noteOn (57, 100);
        auto s = r.play (3000);
        r.engine->noteOff (57);
        for (const float x : r.play (120000))
            s.push_back (x);
        return s;
    };
    const auto free = play (false), beats = play (true);
    for (const auto& [s, every] : { std::pair { &free, 38400 }, { &beats, 24000 } })
    {
        const double first = rms (*s, 500, 2500), quiet = rms (*s, (size_t) every - 6000, 4000), echo = rms (*s, (size_t) every + 500, 2500), second = rms (*s, 2 * (size_t) every + 500, 2500);
        std::printf ("  a note at %.3f, silence %.5f, echoes %.3f %.3f\n", first, quiet, echo, second);
        CHECK (quiet < 0.02 * first && echo > 0.3 * first && second > 0.2 * echo && second < 0.9 * echo);
    }
}

void notesDoNotClick()
{
    for (const int voicing : { (int) poly, (int) unison, (int) polyRing })
    {
        Rig r;
        r.settings.voicing = voicing;
        r.settings.knobs[cutoff] = 0.38f;
        r.settings.knobs[peak] = 0.1f;
        r.settings.knobs[cutoffEg] = 0.0f; // or the filter lets the wave's own edges through
        r.update();
        int n = 0, last = 33;
        const double click = tests::retriggerClickDb (rate, [&] { return r.engine->tick(); }, [&] { r.engine->noteOff (last); r.engine->noteOn (last = n % 3 == 0 ? 33 : 38, 100); ++n; });
        std::printf ("  new note, voicing %d: %.1f dB\n", voicing, click);
        CHECK (click < -45.0);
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
            if (k != (size_t) tempo)
                r.settings.knobs[k] = i % 3 == 0 ? std::round (next()) : next();
        r.settings.voicing = std::min ((int) (6.0f * next()), 5);
        r.settings.footage = std::min ((int) (6.0f * next()), 5);
        r.settings.lfoWave = i % 3;
        r.settings.metronome = i % 5 == 0;
        r.update();
        const int note = 20 + (int) (70.0f * next());
        r.engine->noteOn (note, 100);
        for (const float s : r.play (3000))
        {
            isFinite = isFinite && std::isfinite (s);
            most = std::max (most, std::fabs (s));
        }
        if (i % 2 == 0)
            r.engine->noteOff (note);
    }
    CHECK (isFinite && most <= 1.0f && most > 0.1f);
}

// ---- The sequence

Rig playing (const char* line, float bpm = 120.0f, int divide = 1) // at 120 a step is 12000 samples
{
    Rig r;
    r.open();
    r.settings.knobs[tempo] = bpm;
    r.settings.steps.divide = divide;
    r.engine->sequencer().setLength (0, 64);
    writeNotes (r.engine->sequencer(), r.engine->notes(), 0, 0, line);
    r.settings.steps.run = true;
    r.update();
    return r;
}
int countDown (Rig& r)
{
    int n = 0;
    for (int i = 0; i < numOscillators; ++i)
        n += r.engine->noteSounding (i) >= 0;
    return n;
}

void stepsPlayTheirChords()
{
    auto r = playing ("A2+C3+E3 . D3 -");
    std::vector<int> down;
    r.play (3000);
    for (int i = 0; i < 4; ++i, r.play (12000))
        down.push_back (countDown (r));
    CHECK ((down == std::vector<int> { 3, 0, 1, 1 }));

    // A quarter as fast
    auto slow = playing ("A2 . . .", 120.0f, 4);
    slow.play (3000);
    CHECK (countDown (slow) == 1);
    slow.play (24000);
    CHECK (countDown (slow) == 1); // 27000 of a note of 36000
    slow.play (15000);
    CHECK (countDown (slow) == 0);
    slow.play (48000 * 3 + 9000);
    CHECK (countDown (slow) == 1);
}

void chordsAreWrittenDown()
{
    for (const bool flux : { false, true })
    {
        auto r = playing (".");
        r.settings.steps.recording = true;
        r.settings.steps.asPlayed = flux;
        r.update();
        r.play (12000 * 4 + 3000);
        for (const int n : { 50, 54, 57 })
            r.engine->noteOn (n, 100);
        r.play (24000);
        for (const int n : { 50, 54, 57 })
            r.engine->noteOff (n);
        r.play (1000);
        for (int i = 0; i < 3; ++i)
        {
            const auto n = r.engine->notes().note (0, 0, 4, i);
            CHECK (n.note == (i == 0 ? 50 : i == 1 ? 54 : 57) && std::abs (n.length - 32) <= 1 && std::abs (n.lateness - (flux ? 16 : 0)) <= 1);
        }
        // Heard again a round later, where it was played: 76000 samples have gone by, and step 5 comes round at 68 steps
        r.settings.steps.recording = false;
        r.update();
        r.play (12000 * 68 - 76000 + 1500);
        CHECK (countDown (r) == (flux ? 0 : 3));
        r.play (6000);
        CHECK (countDown (r) == 3);
    }
}

void erasingEmptiesWhatItPasses()
{
    auto r = playing ("A2+C3");
    for (int s = 0; s < 64; ++s)
        r.engine->motionSequencer().motion().setMove (0, 0, cutoff, s, 50);
    r.play (12000 * 2 + 500);
    r.settings.steps.erasing = true;
    r.update();
    r.play (12000 * 3);
    r.settings.steps.erasing = false;
    r.update();
    r.play (12000);
    const auto row = r.engine->sequencer().pattern (0).hits[0];
    CHECK ((row & 0xff) == 0xc7);
    CHECK (! r.engine->notes().hasNotes (0, 0, 4) && r.engine->notes().hasNotes (0, 0, 6));
    CHECK (r.engine->motionSequencer().motion().move (0, 0, cutoff, 4) == 0 && r.engine->motionSequencer().motion().move (0, 0, cutoff, 2) == 50);
}

void stepTriggerStartsHeldNotesAgain()
{
    const auto play = [] (bool on)
    {
        auto r = playing (".");
        r.settings.stepTrigger = on;
        r.settings.knobs[sustain] = 0.0f;
        r.settings.knobs[decay] = 0.2f;
        r.update();
        r.engine->noteOn (57, 100);
        r.play (48000);
        return rms (r.play (12000), 0, 12000);
    };
    CHECK (play (true) > 0.02 && play (false) < 0.01 * play (true));
}

void longSequencesRememberKnobs()
{
    auto r = playing ("A2 -", 600.0f); // a step is 2400 samples
    for (int step = 48; step < 64; ++step)
        r.engine->motionSequencer().motion().setMove (0, 0, cutoff, step, motionOf (0.0f));
    r.settings.knobs[cutoff] = 0.8f;
    r.update();
    const auto s = r.play (2400 * 64);
    const double open = rms (s, 2400 * 46, 2000), shut = rms (s, 2400 * 63, 2000);
    std::printf ("  step 47 at %.3f, step 64 with its cutoff shut at %.3f\n", open, shut);
    CHECK (open > 3.0 * shut);
}
} // namespace

int main()
{
    keysAreInTune();
    voicesDoWhatTheKnobSays();
    chordsShareThreeOscillators();
    theEchoRepeats();
    notesDoNotClick();
    everySettingIsSafe();
    stepsPlayTheirChords();
    chordsAreWrittenDown();
    erasingEmptiesWhatItPasses();
    stepTriggerStartsHeldNotesAgain();
    longSequencesRememberKnobs();
    if (failures == 0)
        std::printf ("All Volca Keys engine tests passed\n");
    return failures == 0 ? 0 : 1;
}
