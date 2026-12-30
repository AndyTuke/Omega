#pragma once

// A tiny check macro for omega-core's plain unit-test executables (no framework, no JUCE).
// Each test file defines `int failures` once in an anonymous namespace and ends main with report().

#include "NoDialogs.h"

#include <cstdio>

#define CHECK(cond)                                                                      \
    do                                                                                   \
    {                                                                                    \
        if (! (cond))                                                                    \
        {                                                                                \
            std::printf ("FAIL %s line %d: %s\n", __FILE__, __LINE__, #cond);            \
            ++failures;                                                                  \
        }                                                                                \
    } while (false)
