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
    bool playsPads = true; // its step keys can play the drums too, and it has a metronome
};
} // namespace omega
