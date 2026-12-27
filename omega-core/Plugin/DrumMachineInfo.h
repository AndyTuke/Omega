#pragma once

namespace omega
{
// What a sampled drum machine has, for the shell and the panel its kind share (DrumMachineProcessor, DrumPanel).
struct DrumChannel { const char* id; const char* name; }; // a mixer channel: the id begins its parameters' ids, the name is for people

struct DrumMachineInfo
{
    const char* const* voiceNames;
    int numVoices;
    const DrumChannel* channels;
    int numChannels;
    int firstVoice; // the drum a new instrument is working on
};
} // namespace omega
