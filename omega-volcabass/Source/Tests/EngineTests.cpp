// Unit tests for the Volca Bass's oscillators, filter and envelope, and its note sequencer. Plain executable, run by CTest.

#include "Audio/VolcaBassEngine.h"

#include <Sequencer/NoteText.h>
#include <Tests/RetriggerClick.h>
#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>
#include <vector>

namespace
{
int failures = 0;
using namespace omega;
using namespace omega::volcabass;
constexpr double rate = 96000.0;

struct Rig
{
    explicit Rig (double sampleRate = rate) : engine (std::make_unique<VolcaBassEngine>())
    {
        for (size_t i = 0; i < settings.knobs.size(); ++i)
            settings.knobs[i] = knobSpecs[i].defaultValue;
        settings.steps.run = settings.steps.hostSync = false;
        update();
        engine->prepare (sampleRate);
        update();
    }
    void update() { engine->setSettings (settings); }
    void alone() { settings.muted = { false, true, true }; update(); }
    void open() { settings.knobs[cutoff] = 1.0f; settings.knobs[egInt] = settings.knobs[peak] = 0.0f; update(); }
    std::vector<float> play (int samples)
    {
        std::vector<float> out ((size_t) samples);
        for (auto& s : out)
            s = engine->tick();
        return out;
    }
    std::unique_ptr<VolcaBassEngine> engine;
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
double level (const std::vector<float>& s, size_t from, size_t count, double hz, double sampleRate = rate)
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

void keysAreInTune()
{
    for (const double sampleRate : { 88200.0, 96000.0, 192000.0 })
        for (const int note : { 33, 45, 57 })
        {
            Rig r (sampleRate);
            r.alone();
            r.open();
            r.engine->noteOn (note, 100);
            const auto s = r.play ((int) (0.35 * sampleRate));
            const double hz = 440.0 * std::exp2 ((note - 69) / 12.0);
            CHECK (near (pitchOf (s, 9600, hz * 0.8, hz * 1.25, sampleRate), hz, 6.0));
        }
    // OCTAVE and PITCH
    Rig r;
    r.alone();
    r.open();
    r.settings.knobs[octave] = 0.45f; // the third
    r.settings.knobs[pitch1] = knobOfSemitones (7.0f);
    r.update();
    r.engine->noteOn (33, 100);
    CHECK (near (pitchOf (r.play (40000), 9600, 140.0, 190.0), 55.0 * 2.0 * std::exp2 (7.0 / 12.0), 6.0));
    for (int s = -12; s <= 12; ++s)
        CHECK (std::fabs (semitonesOf (knobOfSemitones ((float) s)) - (float) s) < 0.01f);
}

// The filter alone: how loud a quiet tone comes out, against one far below the corner.
double through (DiodeRingFilter& f, double hz, double corner, float peakKnob, float volts = 0.001f)
{
    double most = 0.0;
    for (int i = 0; i < 96000; ++i)
    {
        const double out = f.process (volts * (float) std::sin (6.283185307179586 * hz * i / rate), corner, peakKnob);
        if (i > 48000)
            most = std::max (most, std::fabs (out));
    }
    return most / volts;
}

void theFilterIsTheCircuits()
{
    const auto gain = [] (double hz, double corner, float peakKnob, float volts = 0.001f) { DiodeRingFilter f; f.prepare (rate); return through (f, hz, corner, peakKnob, volts); };
    const double flat = gain (20.0, 1000.0, 0.0f);
    CHECK (std::fabs (db (flat / DiodeRingFilter::passGain)) < 0.2);
    const double slope = db (gain (8000.0, 1000.0, 0.0f) / gain (4000.0, 1000.0, 0.0f));
    std::printf ("  an octave above the corner: %.1f dB; the peak at 0.4, 0.7: %.1f, %.1f dB\n", slope, db (gain (1000.0, 1000.0, 0.4f) / flat), db (gain (1000.0, 1000.0, 0.7f) / flat));
    CHECK (slope < -10.5 && slope > -13.5);
    CHECK (gain (1000.0, 1000.0, 0.7f) > 1.5 * gain (1000.0, 1000.0, 0.4f));
    // A loud sound damps it, and is clipped.
    CHECK (gain (1000.0, 1000.0, 0.8f, 0.2f) < 0.3 * gain (1000.0, 1000.0, 0.8f));

    // PEAK all the way up whistles, in tune with the corner and no louder than the diodes let it.
    for (const double corner : { 200.0, 1000.0, 5000.0 })
    {
        DiodeRingFilter f;
        f.prepare (rate);
        std::vector<float> s;
        for (int i = 0; i < 96000; ++i)
            s.push_back (f.process (i == 0 ? 0.1f : 0.0f, corner, 1.0f));
        const double hz = pitchOf (s, 48000, corner * 0.6, corner * 1.5);
        std::printf ("  whistles at %.0f Hz for a corner of %.0f, %.2f V\n", hz, corner, (double) peakOf (s, 48000));
        CHECK (peakOf (s, 48000) > 0.1f && peakOf (s, 48000) < 1.2f && near (hz, corner, 500.0));
    }
    // Nothing thrown at it makes it run away.
    DiodeRingFilter f;
    f.prepare (rate);
    float most = 0.0f;
    std::uint32_t random = 1;
    for (int i = 0; i < 200000; ++i)
    {
        random = random * 1664525u + 1013904223u;
        const float x = (float) (random >> 8) / 8388608.0f - 1.0f;
        most = std::max (most, std::fabs (f.process (3.0f * x, 20.0 + 18000.0 * std::fabs (x), (float) (i % 1000) / 999.0f)));
    }
    CHECK (std::isfinite (most) && most < 4.0f);
}

void theEnvelopeHasItsFourWays()
{
    const auto after = [] (bool sustain, bool amp, int heldFor)
    {
        Rig r;
        r.settings.sustain = sustain;
        r.settings.ampEnvelope = amp;
        r.settings.knobs[decay] = 0.45f; // 0.4 s
        r.open();
        r.engine->noteOn (45, 100);
        auto s = r.play (heldFor);
        r.engine->noteOff (45);
        const auto rest = r.play (96000);
        return std::pair { rms (s, s.size() - 4800, 4800), rms (rest, 9600, 4800) };
    };
    const auto organ = after (false, false, 96000), pluck = after (false, true, 96000), heldNote = after (true, true, 96000), shortPluck = after (false, true, 5000);
    CHECK (organ.first > 0.05 && organ.second < 1.0e-4);      // the key is the loudness
    CHECK (pluck.first < 0.05 * organ.first);                 // it dies away under the key
    CHECK (heldNote.first > 0.5 * organ.first && heldNote.second > 0.02 * heldNote.first); // it holds, and rings after
    CHECK (shortPluck.second > 0.02 * shortPluck.first);      // it goes on after a short key
}

void theLfoGoesWhereItIsSent()
{
    // The square to AMP: silent half of the time at full depth
    Rig r;
    r.open();
    r.settings.lfoToAmp = r.settings.lfoSquare = true;
    r.settings.lfoToCutoff = false;
    r.settings.knobs[lfoInt] = 1.0f;
    r.settings.knobs[lfoRate] = (float) (std::log (4.0 / 0.08) / std::log (500.0)); // 4 Hz
    r.update();
    r.engine->noteOn (45, 100);
    const auto s = r.play (96000);
    CHECK (rms (s, 4000, 4000) > 0.05 && rms (s, 16000, 4000) < 0.01 * rms (s, 4000, 4000) && rms (s, 28000, 4000) > 0.05);
}

void groupsShareASequence()
{
    // Three lines a fifth and an octave apart, each heard only while its oscillators play it.
    const auto play = [] (int group)
    {
        Rig r;
        r.open();
        r.settings.group = group;
        r.update();
        auto& e = *r.engine;
        writeNotes (e.sequencer(), e.notes(), 0, 0, "A2 -");
        writeNotes (e.sequencer(), e.notes(), 0, 1, "E3 -");
        writeNotes (e.sequencer(), e.notes(), 0, 2, "B3 -");
        r.settings.steps.run = true;
        r.update();
        r.play (24000);
        const auto s = r.play (48000);
        return std::array { level (s, 0, 48000, 110.0), level (s, 0, 48000, 164.81), level (s, 0, 48000, 246.94) };
    };
    const auto apart = play (separate), pair = play (twoAndOne), one = play (together);
    std::printf ("  separate %.3f %.3f %.3f, 1 with 2 %.3f %.3f %.3f, together %.3f %.3f %.3f\n", apart[0], apart[1], apart[2], pair[0], pair[1], pair[2], one[0], one[1], one[2]);
    CHECK (apart[0] > 0.02 && apart[1] > 0.02 && apart[2] > 0.02);
    CHECK (pair[0] > 0.02 && pair[1] < 0.15 * pair[0] && pair[2] > 0.02);
    CHECK (one[0] > 0.02 && one[1] < 0.15 * one[0] && one[2] < 0.15 * one[0]);
}

void notesDoNotClick()
{
    for (const bool amp : { false, true })
    {
        Rig r;
        r.settings.knobs[cutoff] = 0.38f;
        r.settings.knobs[peak] = 0.1f;
        r.settings.knobs[egInt] = 0.1f;
        r.settings.ampEnvelope = amp;
        r.update();
        int n = 0;
        const double click = tests::retriggerClickDb (rate, [&] { return r.engine->tick(); }, [&] { r.engine->noteOn (n % 3 == 0 ? 33 : 38, 100); ++n; });
        std::printf ("  new note, %s: %.1f dB\n", amp ? "envelope" : "gate", click);
        CHECK (click < -45.0);
    }
}

// ---- The sequence

void stepsPlayTheirNotes()
{
    Rig r;
    auto& e = *r.engine;
    r.settings.knobs[tempo] = 120.0f; // a step is 12000 samples
    e.sequencer().setLength (0, 64);
    writeNotes (e.sequencer(), e.notes(), 0, 0, "A1 . C2~ D2 E2 - - .");
    CHECK (e.notes().note (0, 0, 60).note == 40 && e.notes().note (0, 0, 60).length == 12 + 32 && e.notes().note (0, 0, 58).slide);
    r.settings.steps.run = true;
    r.update();
    std::vector<int> heard;
    for (int i = 0; i < 16; ++i) // twice in every step
    {
        r.play (i == 0 ? 3000 : 6000);
        heard.push_back (e.noteSounding (0));
    }
    //                               A1        .        C2~       D2      E2      -       -        .
    const std::vector<int> wanted { 33, 33,  -1, -1,  36, 36,  38, 38,  40, 40, 40, 40, 40, 40, -1, -1 };
    // A plain note lasts three quarters of a step, so the second look, at 9000 of 12000, is on its very end
    int wrong = 0;
    for (size_t i = 0; i < wanted.size(); ++i)
        if (i != 1 && i != 7 && i != 13 && heard[i] != wanted[i])
            ++wrong;
    CHECK (wrong == 0);
    if (wrong != 0)
        for (const int n : heard)
            std::printf (" %d", n);
}

void slidesGlide()
{
    const auto pitchAfter = [] (const char* line, int samples)
    {
        Rig r;
        r.alone();
        r.open();
        r.settings.knobs[slideTime] = 1.0f;
        r.settings.knobs[tempo] = 60.0f;
        writeNotes (r.engine->sequencer(), r.engine->notes(), 0, 0, line);
        r.settings.steps.run = true;
        r.update();
        const auto s = r.play (24000 + samples + 14000);
        return pitchOf (s, (size_t) (24000 + samples), 116.0, 260.0); // above half of the higher note, which is as much like itself
    };
    CHECK (near (pitchAfter ("A2 A3 . .", 200), 220.0, 30.0));
    const double early = pitchAfter ("A2~ A3 . .", 200), late = pitchAfter ("A2~ A3 - .", 20000);
    std::printf ("  a slide from 110 to 220 Hz: %.0f, then %.0f\n", early, late);
    CHECK (early < 215.0 && early > 112.0 && late > early + 40.0);
}

void playingIsWrittenDown()
{
    Rig r;
    auto& e = *r.engine;
    r.settings.group = separate;
    r.settings.chosen = 1;
    r.settings.steps.run = r.settings.steps.recording = true;
    writeNotes (e.sequencer(), e.notes(), 0, 1, "A1");
    r.update();
    r.play (12000 * 4 + 500);
    e.noteOn (50, 100); // on the fifth step, for two and a half
    r.play (30000);
    e.noteOff (50);
    r.play (3000);
    e.noteOn (52, 100); // on the eighth
    r.play (3000);
    e.noteOff (52);
    const auto n = e.notes().note (0, 1, 4), late = e.notes().note (0, 1, 7);
    CHECK (n.note == 50 && std::abs (n.length - 40) <= 1);
    CHECK (late.note == 52);
    const auto row = e.sequencer().pattern (0).hits[1];
    CHECK ((row >> 4 & 1) != 0 && (row >> 5 & 1) == 0 && (row >> 6 & 1) == 0 && (row >> 7 & 1) != 0 && (row >> 8 & 1) != 0); // the long note goes over the two after it
    CHECK (e.sequencer().pattern (0).hits[0] == 0);
}

void longSequencesRememberKnobs()
{
    Rig r;
    auto& e = *r.engine;
    e.sequencer().setLength (0, 64);
    writeNotes (e.sequencer(), e.notes(), 0, 0, "A1 -");
    for (int step = 48; step < 64; ++step)
        e.motionSequencer().motion().setMove (0, 0, cutoff, step, motionOf (0.0f));
    r.settings.knobs[cutoff] = 0.8f;
    r.settings.knobs[egInt] = 0.0f;
    r.settings.knobs[tempo] = 600.0f; // a step is 2400 samples
    r.settings.steps.run = true;
    r.update();
    const auto s = r.play (2400 * 64);
    const double open = rms (s, 2400 * 46, 2000), shut = rms (s, 2400 * 63, 2000);
    std::printf ("  step 47 at %.3f, step 64 with its cutoff shut at %.3f\n", open, shut);
    CHECK (open > 8.0 * shut);
    // Twice as long carries the notes with it, and WRITE does too.
    e.sequencer().setLength (0, 16);
    CHECK (e.motionSequencer().doublePattern (0) && e.notes().note (0, 0, 16).note == 33 && e.sequencer().lengthOf (0) == 32);
    e.motionSequencer().copyPattern (0, 7);
    CHECK (e.notes().note (7, 0, 30).note == 33);
}
} // namespace

int main()
{
    keysAreInTune();
    theFilterIsTheCircuits();
    theEnvelopeHasItsFourWays();
    theLfoGoesWhereItIsSent();
    groupsShareASequence();
    notesDoNotClick();
    stepsPlayTheirNotes();
    slidesGlide();
    playingIsWrittenDown();
    longSequencesRememberKnobs();
    if (failures == 0)
        std::printf ("All Volca Bass engine tests passed\n");
    return failures == 0 ? 0 : 1;
}
