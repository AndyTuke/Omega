// Renders single hits of the RD-8's voices, for tools/recordings/compare-rd8.py. JUCE-free.
// Each line read says: file voice strength accentLevel switch [knob value]... ; the hit is written as 32-bit floats at 48 kHz.
#include "Audio/Rd8Engine.h"

#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

using namespace omega::rd8;

int main()
{
    for (std::string line; std::getline (std::cin, line);)
    {
        std::istringstream words (line);
        std::string file;
        int voice = 0, knob = 0;
        float strength = 1.0f, accentKnob = 0.5f, value = 0.0f;
        int turned = 0;
        words >> file >> voice >> strength >> accentKnob >> turned; // turned: the strip's switch, for a conga, claves or maracas
        Settings s;
        for (int i = 0; i < numKnobs; ++i)
            s.knobs[(size_t) i] = knobSpecs[i].defaultValue;
        s.run = s.hostSync = false;
        s.knobs[firstLevel + accent] = accentKnob;
        for (int i = 0; i < numSwitches; ++i)
            s.switches[(size_t) i] = turned != 0 && switchedVoice[i] == voice;
        while (words >> knob >> value)
            s.knobs[(size_t) knob] = value;
        auto e = std::make_unique<Rd8Engine>();
        e->setSettings (s);
        e->prepare (96000.0);
        e->setSettings (s);
        for (int i = 0; i < 9600; ++i)
            e->tick();
        e->hit (voice, strength);
        // Half the samples are left out after a plain low-pass: what is measured ends at 16 kHz.
        std::vector<float> out;
        omega::circuit::Filter one, two;
        one.tune (96000.0, 21000.0, 0.54);
        two.tune (96000.0, 21000.0, 1.31);
        for (int i = 0; i < 96000 * 5; ++i)
        {
            e->tick();
            const float v = two.process (one.process (e->voiceValue (voice)).low).low;
            if (i % 2 == 0)
                out.push_back (v);
        }
        std::ofstream (file, std::ios::binary).write (reinterpret_cast<const char*> (out.data()), (std::streamsize) (out.size() * sizeof (float)));
    }
    return 0;
}
