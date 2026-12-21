// Unit tests for the generative sequencer model, checked against the behaviour in the manual.
// Plain executable, run by CTest.

#include "Sequencer/GenerativeSequencer.h"

#include <Tests/TestSupport.h>

#include <cmath>
#include <string>
#include <vector>

namespace
{
int failures = 0;

using omega::labyrinth::GenerativeSequencers;

// Which steps sounded over n clocks of one sequencer, as a string of 1 and 0.
std::string soundedOver (GenerativeSequencers& seq, int k, int n, float corrupt = 0.0f)
{
    std::string out;
    for (int i = 0; i < n; ++i)
        out += seq.tick (k, corrupt, false).trigger ? '1' : '0';
    return out;
}

void factoryPatternPlaysTheSimpleStart()
{
    GenerativeSequencers seq;
    CHECK (soundedOver (seq, 0, 8) == "00111010");   // steps 3, 4, 5, 7
    CHECK (soundedOver (seq, 1, 8) == "01111010");   // steps 2, 3, 4, 5, 7
    CHECK (soundedOver (seq, 0, 8) == "00111010");   // and it loops
}

void everyStoredVoltageIsInRange()
{
    GenerativeSequencers seq;
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i < 8; ++i)
        {
            CHECK (seq.voltsAt (k, i) >= -5.0f && seq.voltsAt (k, i) <= 5.0f);
        }
}

void lengthShortensAndWrapsBackToEight()
{
    GenerativeSequencers seq;
    seq.shortenLength (0);
    CHECK (seq.ringSize (0) == 7);
    CHECK (soundedOver (seq, 0, 7) == "0011101");
    for (int i = 0; i < 6; ++i)
        seq.shortenLength (0);
    CHECK (seq.ringSize (0) == 1);
    seq.shortenLength (0);
    CHECK (seq.ringSize (0) == 8);
    CHECK (seq.ringSize (1) == 8); // the other sequencer is untouched
}

void resetAndAdvanceMoveThePlayHeads()
{
    GenerativeSequencers seq;
    seq.tick (0, 0.0f, false);
    seq.tick (0, 0.0f, false);
    CHECK (seq.playHead (0) == 2);
    seq.resetPlayHeads();
    CHECK (seq.playHead (0) == 0);
    seq.advance();
    CHECK (seq.playHead (0) == 1);
    CHECK (seq.playHead (1) == 1);
}

void bitShiftRotatesRightWithinTheLength()
{
    GenerativeSequencers seq;
    seq.rotate (0);
    CHECK (soundedOver (seq, 0, 8) == "00011101"); // 00111010 shifted right by one wraps its last bit round to the front
    seq.resetPlayHeads();
    seq.rotate (0);
    seq.rotate (0);
    seq.rotate (0);
    seq.rotate (0);
    seq.rotate (0);
    seq.rotate (0);
    seq.rotate (0); // eight shifts in all returns it to where it started
    CHECK (soundedOver (seq, 0, 8) == "00111010");
}

void bitShiftOnAShortSequenceOnlyTouchesItsLength()
{
    GenerativeSequencers seq;
    seq.shortenLength (0); // length 7: steps 1..7 are 0 0 1 1 1 0 1, step 8 is outside
    seq.rotate (0);
    CHECK (seq.bitAt (0, 0) == true);   // the seventh bit wrapped to the front
    CHECK (seq.bitAt (0, 1) == false);
}

void flippingABitOnStoresAFreshVoltageAndOffTurnsItOff()
{
    GenerativeSequencers seq;
    seq.resetPlayHeads();
    const float before = seq.voltsAt (0, 0);
    CHECK (! seq.bitAt (0, 0));
    seq.flipNow (0);
    CHECK (seq.bitAt (0, 0));
    CHECK (seq.voltsAt (0, 0) != before);
    CHECK (std::fabs (seq.voltsAt (0, 0)) <= 5.0f);
    seq.flipNow (0);
    CHECK (! seq.bitAt (0, 0));
}

void holdingFlipWhileRunningInvertsEveryBit()
{
    GenerativeSequencers seq;
    std::string played;
    for (int i = 0; i < 8; ++i)
        played += seq.tick (0, 0.0f, true).trigger ? '1' : '0';
    CHECK (played == "11000101"); // 00111010 inverted
}

void corruptOffChangesNothing()
{
    GenerativeSequencers seq;
    const auto before = soundedOver (seq, 0, 8);
    GenerativeSequencers other;
    for (int i = 0; i < 2000; ++i)
        other.tick (0, 0.0f, false);
    CHECK (soundedOver (other, 0, 8) == before);
    CHECK (other.voltsAt (0, 3) == GenerativeSequencers().voltsAt (0, 3));
}

void corruptBelowHalfDriftsVoltagesButNeverTheBits()
{
    GenerativeSequencers seq;
    GenerativeSequencers reference;
    int changed = 0;
    for (int i = 0; i < 4000; ++i)
        seq.tick (0, 0.45f, false);
    for (int step = 0; step < 8; ++step)
    {
        CHECK (seq.bitAt (0, step) == reference.bitAt (0, step));
        if (seq.bitAt (0, step) && seq.voltsAt (0, step) != reference.voltsAt (0, step))
            ++changed;
    }
    CHECK (changed >= 3);
}

void corruptAboveHalfAlsoFlipsBits()
{
    GenerativeSequencers seq;
    GenerativeSequencers reference;
    for (int i = 0; i < 4000; ++i)
        seq.tick (0, 1.0f, false);
    int differing = 0;
    for (int step = 0; step < 8; ++step)
        if (seq.bitAt (0, step) != reference.bitAt (0, step))
            ++differing;
    CHECK (differing >= 1);
}

void chainedSequencersShareOneRingOfSteps()
{
    GenerativeSequencers seq;
    seq.setChained (true);
    CHECK (seq.ringSize (0) == 16);
    CHECK (seq.ringSize (1) == 16);
    CHECK (soundedOver (seq, 0, 16) == "0011101001111010"); // SEQ1's eight then SEQ2's eight
    seq.resetPlayHeads();
    CHECK (soundedOver (seq, 1, 16) == "0011101001111010"); // the second head walks the same ring

    seq.setChained (false);
    CHECK (seq.ringSize (0) == 8);
}

void chainedSecondPlayHeadCanBeOffset()
{
    GenerativeSequencers seq;
    seq.setChained (true);
    seq.offsetSecondPlayHead();
    CHECK (seq.playHead (0) == 0);
    CHECK (seq.playHead (1) == 1);
    seq.resetPlayHeads();
    CHECK (seq.playHead (1) == 0);
}

void bufferSavesAndRecalls()
{
    GenerativeSequencers seq;
    seq.saveBuffer();
    for (int i = 0; i < 4000; ++i)
        seq.tick (0, 1.0f, false);
    seq.recallBuffer();
    seq.resetPlayHeads();
    CHECK (soundedOver (seq, 0, 8) == "00111010");
}

void recallWithNothingSavedDoesNothing()
{
    GenerativeSequencers seq;
    seq.flipNow (0);
    seq.recallBuffer();
    CHECK (seq.bitAt (0, 0)); // still flipped on
}

void clearEmptiesTheSequences()
{
    GenerativeSequencers seq;
    seq.clear();
    CHECK (soundedOver (seq, 0, 8) == "00000000");
    CHECK (soundedOver (seq, 1, 8) == "00000000");
}

void writeHeadOffsetFlipsAheadOfThePlayHead()
{
    GenerativeSequencers seq;
    seq.resetPlayHeads();
    seq.shiftWriteHead (0);
    seq.flipNow (0); // play head 0, write head 1: step index 1 turns on
    CHECK (! seq.bitAt (0, 0));
    CHECK (seq.bitAt (0, 1));
}

void sameStateGivesTheSameFuture()
{
    GenerativeSequencers a;
    for (int i = 0; i < 100; ++i)
        a.tick (0, 0.9f, false);

    GenerativeSequencers b;
    b.setState (a.state());

    for (int i = 0; i < 200; ++i)
    {
        const auto ra = a.tick (0, 0.9f, false);
        const auto rb = b.tick (0, 0.9f, false);
        CHECK (ra.trigger == rb.trigger);
        CHECK (ra.volts == rb.volts);
    }
}

void aBadSavedStateIsMadeSafe()
{
    omega::labyrinth::SequencerState bad;
    bad.live.length = { 99, -3 };
    bad.play = { 500, -9 };
    GenerativeSequencers seq;
    seq.setState (bad);
    CHECK (seq.ringSize (0) == 8);
    CHECK (seq.ringSize (1) == 1);
    seq.tick (0, 0.5f, false);
    seq.tick (1, 0.5f, false);
    CHECK (seq.playHead (0) >= 0 && seq.playHead (0) < 8);
}
} // namespace

int main()
{
    factoryPatternPlaysTheSimpleStart();
    everyStoredVoltageIsInRange();
    lengthShortensAndWrapsBackToEight();
    resetAndAdvanceMoveThePlayHeads();
    bitShiftRotatesRightWithinTheLength();
    bitShiftOnAShortSequenceOnlyTouchesItsLength();
    flippingABitOnStoresAFreshVoltageAndOffTurnsItOff();
    holdingFlipWhileRunningInvertsEveryBit();
    corruptOffChangesNothing();
    corruptBelowHalfDriftsVoltagesButNeverTheBits();
    corruptAboveHalfAlsoFlipsBits();
    chainedSequencersShareOneRingOfSteps();
    chainedSecondPlayHeadCanBeOffset();
    bufferSavesAndRecalls();
    recallWithNothingSavedDoesNothing();
    clearEmptiesTheSequences();
    writeHeadOffsetFlipsAheadOfThePlayHead();
    sameStateGivesTheSameFuture();
    aBadSavedStateIsMadeSafe();

    std::printf (failures == 0 ? "All sequencer model tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
