#pragma once

namespace omega
{
// What a drum machine has, for the shell and the panel its kind share (DrumMachineProcessor, DrumPanel).
struct DrumChannel { const char* id; const char* name; }; // a mixer channel: the id begins its parameters' ids, the name is for people

struct DrumMachineInfo
{
    const char* const* voiceNames;
    int numVoices;
    const DrumChannel* channels;
    int numChannels;
    int firstVoice; // the drum a new instrument is working on
    bool sounds = true;    // else it only plays other instruments: it has no filter, and sends nothing to one
    bool playsPads = true; // its step keys can play the drums too, and it has a metronome
    bool accentFirst = false; // the first channel is the accent, which makes no sound of its own
};
} // namespace omega
