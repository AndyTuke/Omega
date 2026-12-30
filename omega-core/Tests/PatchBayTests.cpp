// Unit tests for the JUCE-free parts of omega-core: the patch bay and the edge detector.
// A plain executable with a tiny check macro, run by CTest.

#include "NoDialogs.h"
#include <Modulation/EdgeDetector.h>
#include <Modulation/PatchBay.h>

#include <cmath>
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

// --- External sources: a value written from outside the product (another instrument in Omega Rack) ---

void externalSourceAddsToTheCableAndReplacesTheNormal()
{
    auto bay = makeBay();
    bay.setNormalSource (0, omega::PatchBay::sourceOfOutput (0));
    bay.setCable (0, omega::PatchBay::sourceOfOutput (1) + 1);
    bay.resolveIfChanged();
    bay.write (0, 2.0f);
    bay.write (1, 7.0f);
    CHECK (bay.read (0) == 7.0f);

    bay.setExternal (0, true);
    bay.resolveIfChanged();
    bay.writeExternal (0, -6.5f);
    CHECK (bay.isExternal (0));
    CHECK (bay.read (0) == 0.5f);

    // Pulling the outside cable hands the input back to its own cable, then to its normal.
    bay.setExternal (0, false);
    bay.resolveIfChanged();
    CHECK (! bay.isExternal (0));
    CHECK (bay.read (0) == 7.0f);
    bay.setCable (0, 0);
    bay.resolveIfChanged();
    CHECK (bay.read (0) == 2.0f);
}

void externalSourceCountsAsCabled()
{
    auto bay = makeBay();
    CHECK (! bay.isCabled (1));
    bay.setExternal (1, true);
    CHECK (bay.isCabled (1));
    CHECK (! bay.isCabled (0)); // only the input it was plugged into

    // Turning it on twice and off once leaves it off: the flag is a state, not a count.
    bay.setExternal (1, true);
    bay.setExternal (1, false);
    bay.resolveIfChanged();
    CHECK (! bay.isCabled (1));
    CHECK (! bay.isExternal (1));
}

void eachInputReadsItsOwnExternalSource()
{
    auto bay = makeBay();
    for (int i = 0; i < bay.numInputs(); ++i)
        bay.setExternal (i, true);
    bay.resolveIfChanged();

    // Distinct values per input, so a shared or shifted slot shows up as a wrong reading.
    for (int i = 0; i < bay.numInputs(); ++i)
        bay.writeExternal (i, 10.0f + (float) i);
    for (int i = 0; i < bay.numInputs(); ++i)
        CHECK (bay.read (i) == 10.0f + (float) i);
}

void externalSourcesAndOutputsDoNotOverwriteEachOther()
{
    auto bay = makeBay();
    bay.write (0, 1.0f);
    bay.write (1, 2.0f);
    for (int i = 0; i < bay.numInputs(); ++i)
        bay.writeExternal (i, -3.0f);
    CHECK (bay.readOutput (0) == 1.0f);
    CHECK (bay.readOutput (1) == 2.0f);

    bay.setExternal (0, true);
    bay.resolveIfChanged();
    bay.write (0, 4.0f);
    bay.write (1, 5.0f);
    CHECK (bay.read (0) == -3.0f);

    // The rails are untouched by both.
    bay.setCable (1, omega::PatchBay::fiveVoltSource + 1);
    bay.resolveIfChanged();
    CHECK (bay.read (1) == 5.0f);
}

void inputNormalledFromAnotherInputFollowsItsExternalSource()
{
    auto bay = makeBay();
    bay.setNormalSource (2, omega::PatchBay::sourceOfOutput (1));
    bay.setNormalFromInput (3, 2);
    bay.write (1, 4.0f);
    CHECK (bay.read (3) == 4.0f);

    // CLOCK 1 fed from outside: CLOCK 2, uncabled, follows it.
    bay.setExternal (2, true);
    bay.resolveIfChanged();
    bay.writeExternal (2, 8.0f);
    CHECK (bay.read (2) == 8.0f);
    CHECK (bay.read (3) == 8.0f);

    // CLOCK 2's own outside cable replaces the chain.
    bay.setExternal (3, true);
    bay.resolveIfChanged();
    bay.writeExternal (3, 1.0f);
    CHECK (bay.read (3) == 1.0f);
    CHECK (bay.read (2) == 8.0f);

    // Unplugged again, it is back on the chain; CLOCK 1 unplugged, the chain is back on the clock.
    bay.setExternal (3, false);
    bay.resolveIfChanged();
    CHECK (bay.read (3) == 8.0f);
    bay.setExternal (2, false);
    bay.resolveIfChanged();
    CHECK (bay.read (3) == 4.0f);
}

void clearSilencesExternalSourcesButNotTheRails()
{
    auto bay = makeBay();
    bay.setExternal (0, true);
    bay.setCable (1, omega::PatchBay::fiveVoltSource + 1);
    bay.resolveIfChanged();
    bay.writeExternal (0, 3.0f);
    bay.clear();
    CHECK (bay.read (0) == 0.0f);
    CHECK (bay.isExternal (0)); // clear silences values; it does not pull cables
    CHECK (bay.read (1) == 5.0f);
}

void noCableChoiceReachesAnExternalSource()
{
    // The external values sit straight after the outputs, so the first choice past the last
    // output is exactly where an off-by-one in the range check would land.
    auto bay = makeBay();
    for (int i = 0; i < bay.numInputs(); ++i)
        bay.writeExternal (i, 9.0f);

    const int firstPastOutputs = omega::PatchBay::sourceOfOutput (bay.numOutputs()) + 1;
    // Every choice that would index an external slot, and a negative one, reads the 0 V rail.
    for (int choice = firstPastOutputs; choice < firstPastOutputs + bay.numInputs() + 1; ++choice)
    {
        bay.setCable (0, choice);
        bay.resolveIfChanged();
        CHECK (bay.read (0) == 0.0f);
    }
    bay.setCable (0, -1);
    bay.resolveIfChanged();
    CHECK (bay.read (0) == 0.0f);

    // The last real output is still reachable (the range check is not too tight either).
    bay.write (bay.numOutputs() - 1, 2.5f);
    bay.setCable (0, firstPastOutputs - 1);
    bay.resolveIfChanged();
    CHECK (bay.read (0) == 2.5f);
}

// --- Several cables in one input ---

void stackedCablesAdd()
{
    auto bay = makeBay();
    const int second = bay.numInputs(); // input 0's second place
    bay.setNormalSource (0, omega::PatchBay::fiveVoltSource);
    bay.write (0, 2.0f);
    bay.write (1, -3.5f);
    bay.setCable (0, omega::PatchBay::sourceOfOutput (0) + 1);
    bay.setCable (second, omega::PatchBay::sourceOfOutput (1) + 1);
    bay.resolveIfChanged();
    CHECK (bay.read (0) == -1.5f);
    CHECK (bay.read (1) == 0.0f); // only the input they are in

    // The first one pulled: the second still plays, and the normal stays out until it goes too.
    bay.setCable (0, 0);
    bay.resolveIfChanged();
    CHECK (bay.isCabled (0));
    CHECK (bay.read (0) == -3.5f);
    bay.setCable (second, 0);
    bay.resolveIfChanged();
    CHECK (! bay.isCabled (0));
    CHECK (bay.read (0) == 5.0f);

    // One output twice in an input is the one signal; two cables from outside add up in one source.
    bay.setCable (0, omega::PatchBay::sourceOfOutput (0) + 1);
    bay.setCable (second, omega::PatchBay::sourceOfOutput (0) + 1);
    bay.resolveIfChanged();
    CHECK (bay.read (0) == 2.0f);
    bay.setExternal (0, 2);
    bay.resolveIfChanged();
    bay.writeExternal (0, 1.0f);
    bay.addExternal (0, 1.5f);
    CHECK (bay.read (0) == 4.5f);

    // An input normalled from it hears the same sum.
    bay.setNormalFromInput (3, 0);
    CHECK (bay.read (3) == 4.5f);
}

void stackedCablesAreHeldInRange()
{
    auto bay = makeBay();
    bay.setCable (0, omega::PatchBay::sourceOfOutput (0) + 1);
    bay.resolveIfChanged();
    bay.write (0, 40.0f);
    CHECK (bay.read (0) == 40.0f); // a single cable is passed on as it is

    bay.setCable (bay.numInputs(), omega::PatchBay::sourceOfOutput (1) + 1);
    bay.resolveIfChanged();
    float last = 0.0f;
    for (float each = 0.0f; each < 100.0f; each += 0.05f)
    {
        bay.write (0, each);
        bay.write (1, each);
        const float sum = bay.read (0);
        CHECK (sum >= last && sum - last <= 0.1001f); // never folds back, never jumps
        CHECK (sum <= omega::PatchBay::sumLimit);
        if (2.0f * each <= omega::PatchBay::sumBends)
            CHECK (sum == 2.0f * each);
        last = sum;
        bay.write (0, -each);
        bay.write (1, -each);
        CHECK (bay.read (0) == -sum);
    }
    for (const float broken : { std::nanf (""), HUGE_VALF, -HUGE_VALF, 1.0e30f })
    {
        bay.write (0, broken);
        CHECK (bay.read (0) == 0.0f);
    }
}

void leadNamesRoundTrip()
{
    const auto bay = makeBay();
    CHECK (bay.numLeads() == bay.numInputs() * omega::PatchBay::leadsPerInput);
    CHECK (bay.leadId (1) == "cutoff" && bay.leadId (1 + bay.numInputs()) == "cutoff.2");
    for (int lead = 0; lead < bay.numLeads(); ++lead)
        CHECK (bay.findLead (bay.leadId (lead)) == lead);
    for (const char* unknown : { "", "nothing", "cutoff.", "cutoff.1", "cutoff.5", "cutoff.22", "nothing.2" })
        CHECK (bay.findLead (unknown) == -1);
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
    externalSourceAddsToTheCableAndReplacesTheNormal();
    stackedCablesAdd();
    stackedCablesAreHeldInRange();
    leadNamesRoundTrip();
    externalSourceCountsAsCabled();
    eachInputReadsItsOwnExternalSource();
    externalSourcesAndOutputsDoNotOverwriteEachOther();
    inputNormalledFromAnotherInputFollowsItsExternalSource();
    clearSilencesExternalSourcesButNotTheRails();
    noCableChoiceReachesAnExternalSource();
    edgeDetectorFiresOnceAndHasHysteresis();

    std::printf (failures == 0 ? "All patch bay tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
