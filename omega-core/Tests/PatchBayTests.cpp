// Unit tests for the JUCE-free parts of omega-core: the patch bay and the edge detector.
// A plain executable with a tiny check macro, run by CTest.

#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>

#include <cstdio>

namespace
{
int failures = 0;

#define CHECK(cond)                                                                      \
    do                                                                                   \
    {                                                                                    \
        if (! (cond))                                                                    \
        {                                                                                \
            std::printf ("FAIL line %d: %s\n", __LINE__, #cond);                         \
            ++failures;                                                                  \
        }                                                                                \
    } while (false)

// Two outputs and four inputs, enough to cover normalling, cables and mults.
omega::PatchBay makeBay()
{
    using omega::JackDef;
    using omega::JackKind;
    return omega::PatchBay ({ { "eg", "EG", JackKind::cv }, { "clock", "CLOCK", JackKind::clock } },
                            { { "fold", "FOLD", JackKind::cv },
                              { "cutoff", "CUTOFF", JackKind::cv },
                              { "clock1", "CLOCK 1", JackKind::clock },
                              { "clock2", "CLOCK 2", JackKind::clock } });
}

void openInputReadsZeroVolts()
{
    auto bay = makeBay();
    bay.write (0, 3.0f);
    CHECK (bay.read (0) == 0.0f);
}

void normalledInputFollowsItsOutputAndACableReplacesIt()
{
    auto bay = makeBay();
    bay.setNormalSource (0, omega::PatchBay::sourceOfOutput (0));
    bay.write (0, 2.0f);
    bay.write (1, 7.0f);
    CHECK (bay.read (0) == 2.0f);

    bay.setCable (0, omega::PatchBay::sourceOfOutput (1) + 1);
    bay.resolveIfChanged();
    CHECK (bay.read (0) == 7.0f);
    CHECK (bay.isCabled (0));

    bay.setCable (0, 0);
    bay.resolveIfChanged();
    CHECK (bay.read (0) == 2.0f);
    CHECK (! bay.isCabled (0));
}

void railsAreAvailableAndZeroVoltsOpensANormalledInput()
{
    auto bay = makeBay();
    bay.setNormalSource (0, omega::PatchBay::sourceOfOutput (0));
    bay.write (0, 2.0f);

    bay.setCable (0, omega::PatchBay::fiveVoltSource + 1);
    bay.resolveIfChanged();
    CHECK (bay.read (0) == 5.0f);

    bay.setCable (0, omega::PatchBay::groundSource + 1);
    bay.resolveIfChanged();
    CHECK (bay.read (0) == 0.0f);
}

void oneOutputCanFeedManyInputs()
{
    auto bay = makeBay();
    bay.setCable (0, omega::PatchBay::sourceOfOutput (0) + 1);
    bay.setCable (1, omega::PatchBay::sourceOfOutput (0) + 1);
    bay.resolveIfChanged();
    bay.write (0, 1.5f);
    CHECK (bay.read (0) == 1.5f);
    CHECK (bay.read (1) == 1.5f);
}

void inputNormalledFromAnotherInputFollowsItsCable()
{
    auto bay = makeBay();
    const int clockOut = omega::PatchBay::sourceOfOutput (1);
    bay.setNormalSource (2, clockOut);
    bay.setNormalFromInput (3, 2);
    bay.write (1, 4.0f);
    CHECK (bay.read (3) == 4.0f);

    bay.setCable (2, omega::PatchBay::fiveVoltSource + 1);
    bay.resolveIfChanged();
    CHECK (bay.read (2) == 5.0f);
    CHECK (bay.read (3) == 5.0f);

    bay.setCable (3, omega::PatchBay::sourceOfOutput (0) + 1);
    bay.resolveIfChanged();
    bay.write (0, 9.0f);
    CHECK (bay.read (3) == 9.0f);
}

void aLoopOfNormalsFallsBackToZeroVolts()
{
    auto bay = makeBay();
    bay.setNormalFromInput (0, 1);
    bay.setNormalFromInput (1, 0);
    CHECK (bay.read (0) == 0.0f);
    CHECK (bay.read (1) == 0.0f);
}

void feedbackReadsTheLastSample()
{
    auto bay = makeBay();
    bay.setCable (0, omega::PatchBay::sourceOfOutput (0) + 1);
    bay.resolveIfChanged();
    bay.write (0, 1.0f);
    const float readBeforeWrite = bay.read (0);
    bay.write (0, 2.0f);
    CHECK (readBeforeWrite == 1.0f);
    CHECK (bay.read (0) == 2.0f);
}

void outOfRangeChoiceReadsZeroVolts()
{
    auto bay = makeBay();
    bay.setCable (0, 999);
    bay.resolveIfChanged();
    CHECK (bay.read (0) == 0.0f);
}

void choiceListMatchesTheCableNumbering()
{
    auto bay = makeBay();
    const auto names = bay.cableChoiceNames();
    CHECK (names.size() == 3 + 2);
    CHECK (names[0] == "Normalled");
    CHECK (names[3] == "EG");
    CHECK (bay.findOutput ("clock") == 1);
    CHECK (bay.findInput ("clock2") == 3);
    CHECK (bay.findInput ("nope") == -1);
}

void hiddenSourcesAreNormalsButNotCableChoices()
{
    using omega::JackKind;
    omega::PatchBay bay ({ { "a", "A", JackKind::cv }, { "ring", "RING", JackKind::audio, true } },
                         { { "in", "IN", JackKind::audio } });
    CHECK (bay.cableChoiceNames().size() == 3 + 1); // normalled, the two rails, A
    bay.setNormalSource (0, omega::PatchBay::sourceOfOutput (1));
    bay.write (1, 3.5f);
    CHECK (bay.read (0) == 3.5f);
}

void clearSilencesOutputsButNotTheRails()
{
    auto bay = makeBay();
    bay.write (0, 3.0f);
    bay.clear();
    CHECK (bay.readOutput (0) == 0.0f);
    bay.setCable (0, omega::PatchBay::fiveVoltSource + 1);
    bay.resolveIfChanged();
    CHECK (bay.read (0) == 5.0f);
}

void edgeDetectorFiresOnceAndHasHysteresis()
{
    omega::EdgeDetector edge;
    CHECK (! edge.process (0.0f));
    CHECK (! edge.process (2.0f));   // between thresholds: still low
    CHECK (edge.process (3.0f));     // rising edge
    CHECK (! edge.process (5.0f));   // held high: no second edge
    CHECK (! edge.process (2.0f));   // between thresholds: still high
    CHECK (edge.isHigh());
    CHECK (! edge.process (0.5f));   // falls below the low threshold
    CHECK (! edge.isHigh());
    CHECK (edge.process (4.0f));     // fires again
}
} // namespace

int main()
{
    openInputReadsZeroVolts();
    normalledInputFollowsItsOutputAndACableReplacesIt();
    railsAreAvailableAndZeroVoltsOpensANormalledInput();
    oneOutputCanFeedManyInputs();
    inputNormalledFromAnotherInputFollowsItsCable();
    aLoopOfNormalsFallsBackToZeroVolts();
    feedbackReadsTheLastSample();
    outOfRangeChoiceReadsZeroVolts();
    choiceListMatchesTheCableNumbering();
    hiddenSourcesAreNormalsButNotCableChoices();
    clearSilencesOutputsButNotTheRails();
    edgeDetectorFiresOnceAndHasHysteresis();

    std::printf (failures == 0 ? "All patch bay tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
