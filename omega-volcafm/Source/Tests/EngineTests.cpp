// Unit tests for the Volca FM's voices, programs, arpeggiator and effects, and its sequencer of chords. Plain executable, run by CTest.

#include "Audio/VolcaFmEngine.h"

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
using namespace omega::volcafm;
constexpr double rate = 96000.0;

struct Rig
{
    explicit Rig (double sampleRate = rate) : engine (std::make_unique<VolcaFmEngine>())
    {
        for (size_t i = 0; i < settings.knobs.size(); ++i)
            settings.knobs[i] = knobSpecs[i].defaultValue;
        settings.steps.run = settings.steps.hostSync = false;
        update();
        engine->prepare (sampleRate);
        update();
    }
    void update() { engine->setSettings (settings); }
    void plain() { settings.program = 63; update(); } // one sine wave, held
    std::vector<float> play (int samples)
    {
        std::vector<float> out ((size_t) samples);
        for (auto& s : out)
            s = engine->tick().mono();
        return out;
    }
    std::unique_ptr<VolcaFmEngine> engine;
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
double hertz (double note) { return 440.0 * std::exp2 ((note - 69.0) / 12.0); }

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

void keysAreInTune()
{
    for (const double sampleRate : { 88200.0, 96000.0, 192000.0 })
        for (const int note : { 36, 60, 84 })
        {
            Rig r (sampleRate);
            r.plain();
            r.engine->noteOn (note, 100);
            const auto s = r.play ((int) (0.6 * sampleRate));
            const auto from = (size_t) (0.1 * sampleRate), count = (size_t) (0.5 * sampleRate);
            const double right = amountOf (s, from, count, hertz (note), sampleRate);
            std::printf ("  %.0f Hz at %.0f: %.3f\n", hertz (note), sampleRate, right);
            CHECK (right > 0.05 && amountOf (s, from, count, hertz (note) + 6.0, sampleRate) < 0.1 * right && amountOf (s, from, count, 2.0 * hertz (note), sampleRate) < 0.01 * right);
        }
}

// Every program of ours sounds, is not much louder or quieter than the others, and ends when it is let go.
void ourProgramsAreEven()
{
    for (int i = 0; i < 32; ++i)
    {
        Rig r;
        r.settings.program = i;
        r.update();
        const int note = i >= 28 ? 48 : 60;
        r.engine->noteOn (note, 100);
        auto s = r.play (72000);
        r.engine->noteOff (note);
        double loudest = 0.0;
        for (size_t at = 0; at + 9600 <= s.size(); at += 2400)
            loudest = std::max (loudest, rms (s, at, 9600));
        r.play (i == 17 ? 480000 : 288000);
        const auto after = r.play (4800);
        std::printf ("  %2d %-10s loudest %.3f, peak %.3f, three seconds after %.5f\n", i + 1, nameOf (r.engine->programs().stored (i)).c_str(), loudest, peakOf (s), peakOf (after));
        CHECK (loudest > 0.03 && loudest < 0.16 && peakOf (after) < 0.008f);
    }
    CHECK (nameOf (factoryPrograms()[40]) == "PLAIN");
}

// A modulator that is made louder gives the note more overtones, and another algorithm another sound.
void operatorsFeedEachOther()
{
    const auto above = [] (int level, int algorithmKnob)
    {
        Rig r;
        r.plain();
        auto p = plainProgram();
        for (const int o : { 0, 1 })
            for (int i = 0; i < byte::perOperator; ++i)
                p[(size_t) byte::of (o, i)] = p[(size_t) byte::of (0, i)];
        p[(size_t) byte::of (1, byte::level)] = (std::uint8_t) level;
        r.engine->programs().edit (63, p);
        r.settings.knobs[algorithm] = (float) algorithmKnob;
        r.update();
        r.engine->noteOn (57, 100);
        const auto s = r.play (60000);
        return amountOf (s, 12000, 48000, 3.0 * hertz (57)) / amountOf (s, 12000, 48000, hertz (57));
    };
    const double none = above (0, 0), some = above (70, 0), more = above (85, 0), apart = above (85, 32);
    std::printf ("  the third harmonic: %.4f, %.4f, %.4f; side by side %.4f\n", none, some, more, apart);
    CHECK (none < 0.002 && some > 0.005 && more > 2.0 * some && apart < 0.01);
    CHECK (isModulator (0, 1) && ! isModulator (0, 0) && ! isModulator (0, 2) && ! isModulator (31, 5));
}

void sixNotesAtOnce()
{
    Rig r;
    r.plain();
    const int notes[] = { 48, 52, 55, 59, 62, 66, 69 };
    for (const int n : notes)
    {
        r.engine->noteOn (n, 100);
        r.play (960);
    }
    const auto s = r.play (96000);
    for (int i = 0; i < 7; ++i)
        CHECK ((amountOf (s, 9600, 80000, hertz (notes[i])) > 0.03) == (i > 0)); // the first made room

    Rig m;
    m.settings.voiceMode = mono;
    m.plain();
    m.engine->noteOn (48, 100);
    m.engine->noteOn (55, 100);
    CHECK (! m.engine->isSounding (48) && m.engine->isSounding (55));
    m.engine->noteOff (55); // back to the one still down
    CHECK (m.engine->isSounding (48) && ! m.engine->isSounding (55));
    m.engine->noteOff (48);
    CHECK (! m.engine->isSounding (48));

    Rig u;
    u.settings.voiceMode = unison;
    u.plain();
    u.engine->noteOn (57, 100);
    const auto wide = u.play (192000);
    double least = 1.0, most = 0.0;
    for (size_t at = 9600; at + 4800 < wide.size(); at += 4800)
    {
        const double v = rms (wide, at, 4800);
        least = std::min (least, v);
        most = std::max (most, v);
    }
    std::printf ("  unison beats between %.3f and %.3f\n", least, most);
    CHECK (most > 1.5 * least && most < 0.35);
}

void slidersMoveNotes()
{
    const auto pitchFor = [] (int slider, bool byNotes)
    {
        Rig r;
        r.settings.transposeByNotes = byNotes;
        r.settings.knobs[transpose] = (float) slider;
        r.plain();
        r.engine->noteOn (60, 100);
        const auto s = r.play (60000);
        for (int n = 24; n < 97; ++n)
            if (amountOf (s, 9600, 48000, hertz (n)) > 0.05)
                return n;
        return -1;
    };
    CHECK (pitchFor (0, false) == 60 && pitchFor (12, false) == 72 && pitchFor (-20, false) == 36 && pitchFor (7, true) == 67 && pitchFor (-36, true) == 24);

    const auto loudness = [] (int slider)
    {
        Rig r;
        r.settings.knobs[velocity] = (float) slider;
        r.settings.program = 0;
        r.update();
        r.engine->noteOn (60, 64);
        return rms (r.play (24000), 0, 24000);
    };
    CHECK (loudness (63) > 1.2 * loudness (0) && loudness (0) > 1.2 * loudness (-60));
}

// The four knobs make the envelopes longer to the right; the two others the LFO faster and deeper.
void knobsShapeTheProgram()
{
    const auto levelAfter = [] (Knob which, float to, int samples, int number)
    {
        Rig r;
        r.settings.program = number;
        r.settings.knobs[(size_t) which] = to;
        r.update();
        r.engine->noteOn (60, 100);
        const auto s = r.play (samples + 4800);
        return rms (s, (size_t) samples, 4800);
    };
    std::printf ("  25 ms into a slow attack %.4f, a fast one %.4f\n", levelAfter (carAttack, 63.0f, 2400, 0), levelAfter (carAttack, 0.0f, 2400, 0));
    CHECK (levelAfter (carAttack, 63.0f, 2400, 0) < 0.4 * levelAfter (carAttack, 0.0f, 2400, 0));
    CHECK (levelAfter (carDecay, -40.0f, 72000, 0) < 0.3 * levelAfter (carDecay, 0.0f, 72000, 0));

    Rig r;
    r.plain();
    r.settings.knobs[lfoDepth] = 60.0f;
    r.settings.knobs[lfoRate] = 10.0f;
    r.update();
    r.engine->noteOn (60, 100);
    const auto s = r.play (120000);
    CHECK (amountOf (s, 24000, 96000, hertz (60)) < 0.6 * std::sqrt (2.0) * rms (s, 24000, 96000));
}

// ---- The arpeggiator, by when each note begins and which it is
std::vector<std::pair<int, int>> beginnings (Rig& r, int samples)
{
    std::vector<std::pair<int, int>> all;
    std::array<bool, 128> was {};
    for (int i = 0; i < samples; ++i)
    {
        r.engine->tick();
        for (int n = 20; n < 110; ++n)
        {
            const bool is = r.engine->isSounding (n);
            if (is && ! was[(size_t) n])
                all.push_back ({ i, n });
            was[(size_t) n] = is;
        }
    }
    return all;
}

void theArpeggiatorKeepsTime()
{
    Rig r;
    r.settings.arp = true;
    r.settings.knobs[arpType] = 2.0f; // up, two octaves
    r.settings.knobs[arpDiv] = 3.0f;  // a quarter of a beat: 12000 samples
    r.plain();
    for (const int n : { 48, 52, 55 })
        r.engine->noteOn (n, 100);
    const auto up = beginnings (r, 12000 * 7 + 100);
    const int expected[] = { 48, 52, 55, 60, 64, 67, 48, 52 };
    CHECK (up.size() == 8);
    for (size_t i = 0; i < up.size() && i < 8; ++i)
        CHECK (up[i].second == expected[i] && std::abs (up[i].first - 12000 * (int) i) < 20);
    for (const int n : { 48, 52, 55 })
        r.engine->noteOff (n);
    CHECK (beginnings (r, 48000).empty());

    // With the sequence, on its beat: thirds of a beat from chords a step long.
    Rig q;
    q.settings.arp = true;
    q.settings.knobs[arpDiv] = 4.0f;
    q.settings.steps.run = true;
    q.plain();
    writeNotes (q.engine->sequencer(), q.engine->notes(), 0, 0, "C3+E3+G3 - - - - - - - - - - - - - - -");
    const auto thirds = beginnings (q, 192000 + 1000);
    CHECK (thirds.size() == 13);
    for (size_t i = 0; i < thirds.size(); ++i)
        CHECK (std::abs (thirds[i].first - 16000 * (int) i) < 40);
}

// ---- The sequence

void sequencesPlayAndWarp()
{
    const auto count = [] (bool warp)
    {
        Rig r;
        r.settings.steps.run = true;
        r.settings.steps.warp = warp;
        r.plain();
        writeNotes (r.engine->sequencer(), r.engine->notes(), 0, 0, "C3+E3+G3+B3+D4+F4' . . . . . . . . . . . . . . .");
        for (int s = 12; s < 16; ++s)
            r.engine->sequencer().setSkipped (0, s, true);
        std::vector<int> at;
        for (const auto& [when, note] : beginnings (r, 192000 * 3 - 4000))
            if (note == 60 || note == 48)
                at.push_back (when);
        return at;
    };
    const auto plain = count (false), warped = count (true);
    CHECK (plain.size() == 4 && warped.size() == 3); // twelve steps, or twelve as long as sixteen
    if (plain.size() > 1 && warped.size() > 1)
    {
        std::printf ("  round in %d samples, warped in %d\n", plain[1] - plain[0], warped[1] - warped[0]);
        CHECK (std::abs (plain[1] - plain[0] - 144000) < 40 && std::abs (warped[1] - warped[0] - 192000) < 40);
    }
}

void recordedKnobsReachEveryStep()
{
    Rig r;
    r.settings.steps.run = true;
    r.settings.transposeByNotes = true;
    r.plain();
    r.engine->sequencer().setLength (0, 64);
    std::string line;
    for (int i = 0; i < 64; ++i)
        line += "C3 ";
    writeNotes (r.engine->sequencer(), r.engine->notes(), 0, 0, line);
    r.engine->motionSequencer().motion().setMove (0, 0, transpose, 63, motionOf (shareOf (transpose, 12.0f)));
    const auto s = r.play (64 * 12000 + 100);
    const auto last = (size_t) (63 * 12000);
    CHECK (amountOf (s, last + 1000, 7000, hertz (60)) > 0.05 && amountOf (s, last - 11000, 7000, hertz (48)) > 0.05);
}

// ---- Effects, clicks, files

void effectsAddToTheSound()
{
    Rig r;
    r.settings.program = 5;
    r.settings.reverb = true;
    r.settings.knobs[reverbDepth] = 1.0f;
    r.update();
    r.engine->noteOn (72, 110);
    r.play (4800);
    r.engine->noteOff (72);
    r.play (96000);
    const double tail = rms (r.play (9600), 0, 9600);
    r.play (672000);
    const double later = rms (r.play (9600), 0, 9600);
    std::printf ("  the reverb after a second %.5f, after eight %.6f\n", tail, later);
    CHECK (tail > 0.0008 && later < 0.02 * tail);

    Rig c;
    c.settings.chorus = true;
    c.settings.knobs[chorusDepth] = 1.0f;
    c.plain();
    c.engine->noteOn (60, 100);
    float apart = 0.0f;
    for (int i = 0; i < 96000; ++i)
    {
        const auto s = c.engine->tick();
        apart = std::max (apart, std::fabs (s.left - s.right));
    }
    CHECK (apart > 0.02f);
}

void nothingClicks()
{
    for (const int mode : { (int) poly, (int) mono, (int) unison })
    {
        Rig r;
        r.settings.voiceMode = mode;
        r.plain();
        auto p = plainProgram(); // which begins and ends softly, so that only a click is heard as one
        p[(size_t) byte::of (0, byte::rate1)] = 70;
        p[(size_t) byte::of (0, byte::rate4)] = 62;
        r.engine->programs().edit (63, p);
        int n = 0, last = 33;
        const double click = tests::retriggerClickDb (rate, [&] { return r.engine->tick().mono(); }, [&] { r.engine->noteOff (last); r.engine->noteOn (last = n % 3 == 0 ? 33 : 38, 100); ++n; });
        std::printf ("  new note, mode %d: %.1f dB\n", mode, click);
        CHECK (click < -45.0);
    }

    // Another algorithm and the effects, one after the other, under a held note
    for (const char* what : { "algorithm", "chorus", "reverb" })
    {
        Rig r;
        r.plain();
        auto p = plainProgram();
        for (int o = 0; o < 6; ++o)
        {
            for (int i = 0; i < byte::perOperator; ++i)
                p[(size_t) byte::of (o, i)] = p[(size_t) byte::of (0, i)];
            p[(size_t) byte::of (o, byte::level)] = 70;
        }
        r.engine->programs().edit (63, p);
        r.engine->noteOn (33, 100);
        r.play (48000);
        bool on = false;
        const double click = tests::retriggerClickDb (rate, [&] { return r.engine->tick().mono(); }, [&]
        {
            on = ! on;
            r.settings.knobs[algorithm] = what[0] == 'a' && on ? 5.0f : 32.0f;
            r.settings.chorus = what[0] == 'c' && on;
            r.settings.reverb = what[0] == 'r' && on;
            r.update();
        });
        std::printf ("  %s: %.1f dB\n", what, click);
        CHECK (click < -36.0);
    }
}

void filesGoBothWays()
{
    auto bank = std::make_unique<ProgramBank>();
    const auto was = bank->stored (3);
    const auto one = ProgramBank::sysExOf (was);
    CHECK (one.size() == 163 && one[0] == 0xf0 && one[3] == 0 && one[4] == 1 && one[5] == 0x1b && one.back() == 0xf7);
    CHECK (bank->takeSysEx (one.data(), one.size(), 50, 0) == ProgramBank::Taken::one);
    CHECK (bank->editedIndex() == 50 && bank->heard (50) == was && bank->stored (50) != was);
    bank->store (50, bank->heard (50));
    CHECK (bank->editedIndex() < 0 && bank->stored (50) == was);

    const auto all = bank->bankSysEx (0);
    CHECK (all.size() == 4104 && all[3] == 9);
    int sum = 0;
    for (size_t i = 6; i < all.size() - 1; ++i)
        sum += all[i];
    CHECK ((sum & 0x7f) == 0);
    CHECK (bank->takeSysEx (all.data(), all.size(), 0, 32) == ProgramBank::Taken::bank);
    for (int i = 0; i < 32; ++i)
        CHECK (bank->stored (32 + i) == factoryPrograms()[(size_t) i]);
    // What is no sound, or cut short, changes nothing
    const auto version = bank->version();
    CHECK (bank->takeSysEx (all.data(), 2000, 0, 0) == ProgramBank::Taken::nothing && bank->takeSysEx (one.data(), 0, 0, 0) == ProgramBank::Taken::nothing);
    const std::uint8_t other[] = { 0xf0, 0x42, 0x30, 0x00, 0x01, 0x2f, 0x12, 0xf7 };
    CHECK (bank->takeSysEx (other, sizeof other, 0, 0) == ProgramBank::Taken::nothing && bank->version() == version);
    // and a byte too big for its place is brought inside it
    auto wild = one;
    for (size_t i = 6; i < wild.size() - 2; ++i)
        wild[i] = 127;
    CHECK (bank->takeSysEx (wild.data(), wild.size(), 1, 0) == ProgramBank::Taken::one);
    const auto tamed = bank->heard (1);
    for (int i = 0; i < byte::count; ++i)
        CHECK (tamed[(size_t) i] <= mostOf (i));
    auto r = std::make_unique<VolcaFmEngine>(); // and sounds without harm
    r->programs().edit (0, tamed);
    r->noteOn (60, 127);
    float loudest = 0.0f;
    for (int i = 0; i < 48000; ++i)
        loudest = std::max (loudest, std::fabs (r->tick().left));
    CHECK (loudest <= 1.0f && loudest == loudest);
}
} // namespace

int main()
{
    ourProgramsAreEven();
    keysAreInTune();
    operatorsFeedEachOther();
    sixNotesAtOnce();
    slidersMoveNotes();
    knobsShapeTheProgram();
    theArpeggiatorKeepsTime();
    sequencesPlayAndWarp();
    recordedKnobsReachEveryStep();
    effectsAddToTheSound();
    nothingClicks();
    filesGoBothWays();
    std::printf (failures == 0 ? "all passed\n" : "%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
