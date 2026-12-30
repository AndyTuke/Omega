#pragma once

#include "Plugin/Tb303Processor.h"

#include <UI/BassLinePanel.h>

namespace omega::tb303
{
// The front of the bass line machine of 1981, with a strip of its back above it for the sockets (Tb303Print.h has the places).
class Tb303Editor : public omega::bassline::BassLinePanel
{
public:
    explicit Tb303Editor (Tb303Processor&);

private:
    PanelKnob& turning (const char* id, float px, float py, bool big);
    void addSelectors();
    void addBack();
    void addKeys();
};
} // namespace omega::tb303
