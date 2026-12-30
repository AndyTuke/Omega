#pragma once

// For every test program.

#include <cstdlib>
#include <initializer_list>

#if defined (_MSC_VER)
 #include <crtdbg.h>
extern "C" __declspec (dllimport) unsigned int __stdcall SetErrorMode (unsigned int);

// A failed assertion ends the test with a message; it never opens a window that waits for a click.
inline const bool failsWithoutWindows = []
{
    for (const int kind : { _CRT_WARN, _CRT_ERROR, _CRT_ASSERT })
    {
        (void) kind; // unused in a release build
        _CrtSetReportMode (kind, _CRTDBG_MODE_FILE);
        _CrtSetReportFile (kind, _CRTDBG_FILE_STDERR);
    }
    _set_abort_behavior (0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    SetErrorMode (0x0001 | 0x0002); // no box for a critical error or a crash
    return true;
}();
#endif
