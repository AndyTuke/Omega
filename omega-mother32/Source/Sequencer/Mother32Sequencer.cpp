#include "Sequencer/Mother32Sequencer.h"

namespace omega::mother32
{
SequencerState makeDefaultState()
{
    SequencerState state;
    for (auto& pattern : state.patterns)
        pattern.length = 8;

    // Pattern 1: an eight-step bass line in C minor with a few accents, a glide and a tie.
    constexpr int notes[8] = { 36, 36, 39, 36, 43, 36, 41, 38 };
    auto& first = state.patterns[0];
    for (int i = 0; i < 8; ++i)
    {
        first.steps[(size_t) i].note = (std::uint8_t) notes[i];
        first.steps[(size_t) i].accent = (i == 0 || i == 4) ? 1 : 0;
    }
    first.steps[2].glide = 1;
    first.steps[5].gateLength = 8;
    first.steps[7].rest = 1;
    return state;
}

PanelAction SequencerPanel::press (PanelButton button, bool shift) noexcept
{
    PanelAction action;
    auto& p = pattern();
    const auto editing = [this, &p] () -> Step* { return editStep >= 0 && editStep < maxSteps ? &p.steps[(size_t) editStep] : nullptr; };

    switch (button)
    {
        case PanelButton::runStop:
            if (shift)
                recording = ! recording;
            else
                action.toggleRun = true;
            break;

        case PanelButton::reset:
            if (shift)
            {
                if (auto* s = editing(); s != nullptr && ! recording)
                    s->accent = s->accent ? 0 : 1;
                else
                    accentArmed = ! accentArmed;
            }
            else
            {
                action.reset = true;
                writeIndex = 0;
            }
            break;

        case PanelButton::pattern:
        {
            const int wanted = shift ? 2 : 1;
            patternSelect = patternSelect == wanted ? 0 : wanted;
            break;
        }

        case PanelButton::kbMode:   stepMode = false; break;
        case PanelButton::stepMode: stepMode = true; break;
        case PanelButton::page1:    page = 0; break;
        case PanelButton::page2:    page = 1; break;
        case PanelButton::page3:    page = 2; break;
        case PanelButton::page4:    page = 3; break;
        case PanelButton::setEnd:   setEndArmed = ! setEndArmed; break;

        case PanelButton::step1: case PanelButton::step2: case PanelButton::step3: case PanelButton::step4:
        case PanelButton::step5: case PanelButton::step6: case PanelButton::step7: case PanelButton::step8:
        {
            const int k = (int) button - (int) PanelButton::step1;
            if (patternSelect == 1)
            {
                state.selected = bank * patternsPerBank + k;
                patternSelect = 0;
            }
            else if (patternSelect == 2)
            {
                bank = k;
                patternSelect = 0;
            }
            else
            {
                const int stepIndex = page * 8 + k;
                if (setEndArmed)
                {
                    p.length = (std::uint8_t) (stepIndex + 1);
                    setEndArmed = false;
                }
                else if (shift)
                    editStep = stepIndex;
                else if (stepMode)
                {
                    p.steps[(size_t) stepIndex].rest ^= 1;
                    editStep = stepIndex;
                }
                else
                    editStep = stepIndex;
            }
            break;
        }

        case PanelButton::noteUp:
            if (auto* s = editing()) s->note = (std::uint8_t) std::min (127, s->note + 1);
            break;
        case PanelButton::noteDown:
            if (auto* s = editing()) s->note = (std::uint8_t) std::max (0, s->note - 1);
            break;
        case PanelButton::gateUp:
            if (auto* s = editing()) s->gateLength = (std::uint8_t) (s->gateLength % 8 + 1);
            break;
        case PanelButton::gateDown:
            if (auto* s = editing()) s->gateLength = (std::uint8_t) (s->gateLength <= 1 ? 8 : s->gateLength - 1);
            break;
        case PanelButton::ratchetUp:
            if (auto* s = editing()) s->ratchet = (std::uint8_t) (s->ratchet % 4 + 1);
            break;
        case PanelButton::ratchetDown:
            if (auto* s = editing()) s->ratchet = (std::uint8_t) (s->ratchet <= 1 ? 4 : s->ratchet - 1);
            break;
        case PanelButton::glide:
            if (auto* s = editing()) s->glide ^= 1;
            break;
        case PanelButton::accent:
            if (auto* s = editing()) s->accent ^= 1;
            break;
        case PanelButton::rest:
            if (auto* s = editing()) s->rest ^= 1;
            break;
        case PanelButton::numButtons:
            break;
    }
    return action;
}

bool SequencerPanel::writeNote (int midiNote, bool running, int playingStep) noexcept
{
    auto& p = pattern();
    midiNote = std::clamp (midiNote, 0, 127);

    if (stepMode && ! recording && editStep >= 0)
    {
        p.steps[(size_t) editStep].note = (std::uint8_t) midiNote;
        p.steps[(size_t) editStep].rest = 0;
        return true;
    }

    if (! stepMode && recording)
    {
        const int index = running ? std::clamp (playingStep, 0, (int) p.length - 1) : writeIndex;
        auto& s = p.steps[(size_t) index];
        s.note = (std::uint8_t) midiNote;
        s.rest = 0;
        s.accent = accentArmed ? 1 : 0;
        if (! running)
        {
            writeIndex = (writeIndex + 1) % std::max<int> (1, p.length);
            editStep = writeIndex;
        }
        return true;
    }
    return false;
}
} // namespace omega::mother32
