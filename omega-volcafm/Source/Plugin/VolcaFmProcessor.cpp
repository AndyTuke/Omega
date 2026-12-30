#include "Plugin/VolcaFmProcessor.h"

#include "Plugin/VolcaFmFactoryPresets.h"
#include "Plugin/VolcaFmLines.h"
#include "UI/VolcaFmEditor.h"

#include <Persistence/DrumPatternState.h>
#include <Persistence/MotionState.h>
#include <Persistence/StepNoteState.h>

namespace omega::volcafm
{
namespace
{
const juce::Identifier stateType { "OmegaVolcaFm" }, programsType { "PROGRAMS" }, storedId { "stored" }, editedId { "edited" }, editingId { "editing" };

const juce::StringArray& laneNames()
{
    // The knobs, and then where each of them ends its step
    static const auto all = []
    {
        juce::StringArray names;
        for (const char* end : { "", "End" })
            for (int i = 0; i < numMotionKnobs; ++i)
                names.add (juce::String (knobSpecs[i].id) + end);
        return names;
    }();
    return all;
}

juce::String asText (const std::vector<std::uint8_t>& bytes) { return juce::Base64::toBase64 (bytes.data(), bytes.size()); }
std::vector<std::uint8_t> fromText (const juce::String& text)
{
    juce::MemoryOutputStream out;
    juce::Base64::convertFromBase64 (out, text);
    const auto* d = static_cast<const std::uint8_t*> (out.getData());
    return { d, d + out.getDataSize() };
}
Program programAt (const std::vector<std::uint8_t>& bytes, size_t from)
{
    Program p;
    std::copy_n (bytes.begin() + (std::ptrdiff_t) from, p.size(), p.begin());
    return p;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout VolcaFmProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    addSequenceParameters (layout, numSequences, false);
    addChainParameter (layout, numSequences);
    addFluxParameters (layout);
    addWarpParameter (layout);
    juce::StringArray places;
    for (int i = 1; i <= ProgramBank::size; ++i)
        places.add (juce::String (i));
    addChoice (layout, "program", "Program", places, 0);
    addChoice (layout, "voiceMode", "Voice Mode", { "Poly", "Mono", "Unison" }, poly);
    addToggle (layout, "chorus", "Chorus", false);
    addToggle (layout, "reverb", "Reverb", false);
    addToggle (layout, "arp", "Arpeggiator", false);
    addToggle (layout, "transposeNotes", "Transpose By Notes", false);
    addChoice (layout, "keyOctave", "Keyboard Octave", { "-3", "-2", "-1", "0", "+1", "+2", "+3" }, 3);
    addCableParameters (layout, VolcaFmEngine::makePatchBay());
    return layout;
}

VolcaFmProcessor::VolcaFmProcessor() : MotionProcessor (product, stateType, createLayout())
{
    attach (engine.motionSequencer());
    std::vector<MotionKnob> turned;
    for (int i = 0; i < numKnobs; ++i)
    {
        knobParameters[(size_t) i] = parameterPointer (knobSpecs[i].id);
        if (i < numMotionKnobs)
            turned.push_back ({ knobSpecs[i].id, 0, i });
    }
    cacheMotionKnobs (turned);
    program = parameterPointer ("program");
    voiceMode = parameterPointer ("voiceMode");
    chorusOn = parameterPointer ("chorus");
    reverbOn = parameterPointer ("reverb");
    arpOn = parameterPointer ("arp");
    byNotes = parameterPointer ("transposeNotes");
    cacheCableParameters (engine.patchBay());
    playLines ("Init", sequencer(), notes(), motion());
    captureDefaultState();
}

juce::AudioProcessorEditor* VolcaFmProcessor::createEditor() { return new VolcaFmEditor (*this); }
const std::vector<omega::FactoryPreset>& VolcaFmProcessor::presetTable() const { return factoryPresets(); }

// ---- Audio thread

void VolcaFmProcessor::readPanel()
{
    const auto isOn = [] (const std::atomic<float>* p) { return p->load() > 0.5f; };
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.sequence = juce::jmin (chosenSequence(), numSequences - 1);
    s.program = juce::roundToInt (program->load());
    s.steps = sequenceSettings();
    s.voiceMode = juce::roundToInt (voiceMode->load());
    s.chorus = isOn (chorusOn);
    s.reverb = isOn (reverbOn);
    s.arp = isOn (arpOn);
    s.transposeByNotes = isOn (byNotes);
    engine.setSettings (s);
    recordTurns();
    applyCables (engine.patchBay());
    takeKeys ([this] (int note, bool down) { down ? engine.noteOn (note, 100) : engine.noteOff (note); });
}

// A sound, or 32 of them, from another machine or a librarian: a bank goes where the chosen program is, 1 to 32 or 33 to 64.
void VolcaFmProcessor::handleLongMidi (const juce::uint8* bytes, int length)
{
    const int chosen = juce::roundToInt (program->load());
    programs().takeSysEx (bytes, (size_t) length, chosen, chosen < 32 ? 0 : 32);
}

void VolcaFmProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (handleClock (m))
        return;
    if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isNoteOn())                      engine.noteOn (m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff())                     engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())                  engine.setBend ((float) (m.getPitchWheelValue() - 8192) / 4096.0f);
}

void VolcaFmProcessor::endBlock()
{
    MotionProcessor::endBlock();
    std::uint64_t halves[2] = {};
    for (int note = 0; note < 128; ++note)
        if (engine.isSounding (note))
            halves[note / 64] |= std::uint64_t { 1 } << note % 64;
    showSounding (halves[0], halves[1]);
}

// ---- States and presets

void VolcaFmProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeDrumPatterns (state, sequencer(), 1);
    writeStepNotes (state, engine.notes());
    writeMotion (state, motion(), laneNames());

    auto& bank = engine.programs();
    std::vector<std::uint8_t> bytes;
    for (int i = 0; i < ProgramBank::size; ++i)
    {
        const auto p = bank.stored (i);
        bytes.insert (bytes.end(), p.begin(), p.end());
    }
    juce::ValueTree programs (programsType);
    programs.setProperty (storedId, asText (bytes), nullptr);
    if (const int now = bank.editedIndex(); now >= 0)
    {
        const auto p = bank.heard (now);
        programs.setProperty (editingId, now, nullptr);
        programs.setProperty (editedId, asText ({ p.begin(), p.end() }), nullptr);
    }
    state.removeChild (state.getChildWithName (programsType), nullptr);
    state.appendChild (programs, nullptr);
}

void VolcaFmProcessor::readExtraState (const juce::ValueTree& state)
{
    readDrumPatterns (state, sequencer(), 1);
    readStepNotes (state, engine.notes());
    readMotion (state, motion(), laneNames());

    auto& bank = engine.programs();
    const auto programs = state.getChildWithName (programsType);
    const auto bytes = fromText (programs[storedId].toString());
    bank.restoreFactory();
    for (size_t i = 0; i < (size_t) ProgramBank::size && (i + 1) * (size_t) byte::count <= bytes.size(); ++i)
        bank.store ((int) i, programAt (bytes, i * (size_t) byte::count));
    if (const auto edited = fromText (programs[editedId].toString()); edited.size() == (size_t) byte::count)
        bank.edit (juce::jlimit (0, ProgramBank::size - 1, (int) programs[editingId]), programAt (edited, 0));
}

void VolcaFmProcessor::applyPresetExtras (const omega::FactoryPreset& preset)
{
    programs().restoreFactory();
    playLines (preset.name, sequencer(), notes(), motion());
}
} // namespace omega::volcafm
