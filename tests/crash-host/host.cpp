// Loads several CLAPs in one process as Bitwig does: audio on worker threads, editors open, random clicks.
// On a crash or abort it prints the call stack (with names, for a Debug build) and exits with 98 or 99.
//   host.exe <seed> <seconds> <a.clap> [<b.clap> ...]     random session
// Environment: BAR=1 presses the preset arrows and opens the preset list (never SAVE, never a choice from it);
// AUTO=1 adds host automation, value texts, wheel, right and double clicks; FAST=1 closes a window at once after
// opening its list; PROBE=0 with PROBE2=1 does one thing only: opens the list and closes the window under it.
// The plugin is told its window is in front (frontHook), or JUCE would close every menu by itself.
#include <clap/clap.h>
#include <windows.h>
#include <dbghelp.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <vector>
#pragma comment(lib, "dbghelp.lib")
#pragma comment(lib, "user32.lib")

static DWORD mainId; static thread_local bool audioThread = false;
static std::atomic<int> step { 0 }; static char lastAction[300];

static void stack (const char* why, CONTEXT* from = nullptr)
{
    printf ("\n### %s on %s thread; last action: %s\n", why, GetCurrentThreadId() == mainId ? "MAIN" : audioThread ? "AUDIO" : "OTHER", lastAction);
    HANDLE p = GetCurrentProcess();
    SymSetOptions (SYMOPT_UNDNAME | SYMOPT_LOAD_LINES);
    SymInitialize (p, nullptr, TRUE);
    CONTEXT c; if (from) c = *from; else RtlCaptureContext (&c);
    STACKFRAME64 f {}; f.AddrPC = { c.Rip, 0, AddrModeFlat }; f.AddrFrame = { c.Rbp, 0, AddrModeFlat }; f.AddrStack = { c.Rsp, 0, AddrModeFlat };
    for (int i = 0; i < 60 && StackWalk64 (IMAGE_FILE_MACHINE_AMD64, p, GetCurrentThread(), &f, &c, nullptr, SymFunctionTableAccess64, SymGetModuleBase64, nullptr) && f.AddrPC.Offset; ++i)
    {
        HMODULE m = nullptr; char mod[MAX_PATH] = "?";
        GetModuleHandleExA (6, (LPCSTR) f.AddrPC.Offset, &m); GetModuleFileNameA (m, mod, MAX_PATH);
        alignas (SYMBOL_INFO) char buf[sizeof (SYMBOL_INFO) + 600] {}; auto* s = (SYMBOL_INFO*) buf; s->SizeOfStruct = sizeof (SYMBOL_INFO); s->MaxNameLen = 600;
        DWORD64 d = 0; IMAGEHLP_LINE64 l { sizeof (l) }; DWORD ld = 0;
        bool named = SymFromAddr (p, f.AddrPC.Offset, &d, s), lined = SymGetLineFromAddr64 (p, f.AddrPC.Offset, &ld, &l);
        printf ("  %2d %s+0x%llx %s %s:%lu\n", i, strrchr (mod, '\\') ? strrchr (mod, '\\') + 1 : mod, f.AddrPC.Offset - (DWORD64) m, named ? s->Name : "", lined ? l.FileName : "", lined ? l.LineNumber : 0);
    }
    fflush (stdout);
}
static BOOL WINAPI featureHook (DWORD f) { if (f == 0x17) { stack ("ABORT"); TerminateProcess (GetCurrentProcess(), 99); } return IsProcessorFeaturePresent (f); }
static LONG WINAPI unhandled (EXCEPTION_POINTERS* e) { char t[60]; sprintf (t, "EXCEPTION %08lx", e->ExceptionRecord->ExceptionCode); stack (t, e->ContextRecord); TerminateProcess (GetCurrentProcess(), 98); return 1; }
static HWND front = nullptr;
static HWND WINAPI frontHook() { return front ? front : GetForegroundWindow(); }
static void hookImport (HMODULE m, const char* name, void* with)
{
    auto* b = (BYTE*) m; auto* nt = (IMAGE_NT_HEADERS*) (b + ((IMAGE_DOS_HEADER*) b)->e_lfanew);
    auto* d = (IMAGE_IMPORT_DESCRIPTOR*) (b + nt->OptionalHeader.DataDirectory[1].VirtualAddress);
    for (; d->Name; ++d)
        for (auto *o = (IMAGE_THUNK_DATA*) (b + d->OriginalFirstThunk), *t = (IMAGE_THUNK_DATA*) (b + d->FirstThunk); o->u1.AddressOfData; ++o, ++t)
            if (! (o->u1.Ordinal & IMAGE_ORDINAL_FLAG) && ! strcmp (((IMAGE_IMPORT_BY_NAME*) (b + o->u1.AddressOfData))->Name, name))
            { DWORD old; VirtualProtect (t, 8, PAGE_READWRITE, &old); t->u1.Function = (ULONGLONG) with; VirtualProtect (t, 8, old, &old); }
}

struct Inst
{
    const clap_plugin* p = nullptr; std::string name; clap_host host {};
    const clap_plugin_gui* gui = nullptr; const clap_plugin_state* state = nullptr; const clap_plugin_params* params = nullptr;
    HWND wnd = nullptr; std::thread audio; std::atomic<bool> run { false }, callback { false }, flush { false }; std::vector<char> saved; std::vector<clap_param_info> ids; std::vector<uint32_t> outs;
};
static std::vector<std::unique_ptr<Inst>> all;

static clap_host_thread_check threadCheck { [] (const clap_host*) { return GetCurrentThreadId() == mainId; }, [] (const clap_host*) { return audioThread; } };
static clap_host_params hostParams { [] (const clap_host*, clap_param_rescan_flags) {}, [] (const clap_host*, clap_id, clap_param_clear_flags) {},
                                     [] (const clap_host* h) { ((Inst*) h->host_data)->flush = true; } };
static clap_host_gui hostGui { [] (const clap_host*) {}, [] (const clap_host* h, uint32_t w, uint32_t hh) { auto* i = (Inst*) h->host_data; SetWindowPos (i->wnd, 0, 0, 0, w, hh, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); return true; },
                               [] (const clap_host*) { return true; }, [] (const clap_host*) { return true; }, [] (const clap_host*, bool) {} };
static clap_host_state hostState { [] (const clap_host*) {} };
static clap_host_latency hostLatency { [] (const clap_host*) {} };
static const void* ext (const clap_host*, const char* id)
{
    if (! strcmp (id, CLAP_EXT_THREAD_CHECK)) return &threadCheck; if (! strcmp (id, CLAP_EXT_PARAMS)) return &hostParams;
    if (! strcmp (id, CLAP_EXT_GUI)) return &hostGui; if (! strcmp (id, CLAP_EXT_STATE)) return &hostState;
    if (! strcmp (id, CLAP_EXT_LATENCY)) return &hostLatency; return nullptr;
}

static void audioLoop (Inst* i, unsigned seed)
{
    audioThread = true; std::mt19937 r (seed);
    i->p->start_processing (i->p);
    // Every output port the plugin declares, as a host must.
    std::vector<std::array<std::array<float, 512>, 2>> sound (i->outs.size()); std::vector<std::array<float*, 2>> ch (i->outs.size()); std::vector<clap_audio_buffer> o (i->outs.size());
    for (size_t k = 0; k < o.size(); ++k) { ch[k] = { sound[k][0].data(), sound[k][1].data() }; o[k] = {}; o[k].data32 = ch[k].data(); o[k].channel_count = i->outs[k]; }
    int64_t at = 0;
    while (i->run)
    {
        struct Ev { clap_event_note n[2]; int count = 0; clap_event_param_value v; bool hasV = false; } ev;
        if (! i->ids.empty() && r() % 4 == 0) { auto& q = i->ids[r() % i->ids.size()]; ev.v = {}; ev.v.header = { sizeof (ev.v), 511, 0, CLAP_EVENT_PARAM_VALUE, 0 }; ev.v.param_id = q.id; ev.v.cookie = q.cookie; ev.v.note_id = -1; ev.v.port_index = ev.v.channel = ev.v.key = -1; ev.v.value = q.min_value + (q.max_value - q.min_value) * (r() % 1001) / 1000.0; ev.hasV = true; }
        if (r() % 20 == 0) { auto& n = ev.n[ev.count++]; n = {}; n.header = { sizeof (n), r() % 512, 0, uint16_t (r() % 2 ? CLAP_EVENT_NOTE_ON : CLAP_EVENT_NOTE_OFF), 0 }; n.key = int16_t (36 + r() % 40); n.velocity = 0.8; n.note_id = -1; }
        clap_input_events in { &ev, [] (const clap_input_events* e) { auto* q = (Ev*) e->ctx; return (uint32_t) (q->count + (q->hasV ? 1 : 0)); }, [] (const clap_input_events* e, uint32_t k) -> const clap_event_header* { auto* q = (Ev*) e->ctx; return (int) k < q->count ? &q->n[k].header : &q->v.header; } };
        clap_output_events out { nullptr, [] (const clap_output_events*, const clap_event_header*) { return true; } };
        clap_event_transport t {}; t.header = { sizeof (t), 0, 0, CLAP_EVENT_TRANSPORT, 0 }; t.flags = CLAP_TRANSPORT_HAS_TEMPO | CLAP_TRANSPORT_HAS_BEATS_TIMELINE | CLAP_TRANSPORT_IS_PLAYING; t.tempo = 128;
        t.song_pos_beats = (clap_beattime) ((double) at / 48000.0 * 128 / 60 * CLAP_BEATTIME_FACTOR);
        clap_process pr {}; pr.steady_time = at; pr.frames_count = 512; pr.transport = &t; pr.audio_outputs = o.data(); pr.audio_outputs_count = (uint32_t) o.size(); pr.in_events = &in; pr.out_events = &out;
        i->p->process (i->p, &pr); at += 512; Sleep (2);
    }
    i->p->stop_processing (i->p); audioThread = false;
}
static void pump() { MSG m; while (PeekMessageA (&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage (&m); DispatchMessageA (&m); }
    for (auto& i : all) { if (i->callback.exchange (false)) i->p->on_main_thread (i->p); } }
static void act (const char* what, Inst* i) { sprintf (lastAction, "%d: %s %s #%p", ++step, what, i->name.c_str(), (void*) i); }

static void openGui (Inst* i)
{
    act ("open window", i);
    if (i->wnd || ! i->gui) return;
    i->gui->create (i->p, CLAP_WINDOW_API_WIN32, false); i->gui->set_scale (i->p, 1.0);
    uint32_t w = 800, h = 400; i->gui->get_size (i->p, &w, &h);
    i->wnd = CreateWindowExA (WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, "OmegaCrashHost", "test", WS_POPUP | WS_CLIPCHILDREN, -6000, -6000, w, h, 0, 0, GetModuleHandle (0), 0);
    ShowWindow (i->wnd, SW_SHOWNOACTIVATE); front = i->wnd;
    i->gui->set_size (i->p, w, h);
    clap_window cw { CLAP_WINDOW_API_WIN32 }; cw.win32 = i->wnd; i->gui->set_parent (i->p, &cw); i->gui->show (i->p);
}
static void closeGui (Inst* i) { act ("close window", i); if (! i->wnd) return; i->gui->hide (i->p); i->gui->destroy (i->p); if (front == i->wnd) { front = nullptr; for (auto& x : all) if (x.get() != i && x->wnd) front = x->wnd; } DestroyWindow (i->wnd); i->wnd = nullptr; }
static Inst* make (HMODULE m, unsigned seed)
{
    auto* entry = (const clap_plugin_entry*) GetProcAddress (m, "clap_entry");
    auto* f = (const clap_plugin_factory*) entry->get_factory (CLAP_PLUGIN_FACTORY_ID); auto* d = f->get_plugin_descriptor (f, 0);
    auto i = std::make_unique<Inst>(); i->name = d->name;
    i->host = { CLAP_VERSION, i.get(), "test", "test", "", "1", ext, [] (const clap_host*) {}, [] (const clap_host*) {}, [] (const clap_host* h) { ((Inst*) h->host_data)->callback = true; } };
    act ("create", i.get());
    i->p = f->create_plugin (f, &i->host, d->id); i->p->init (i->p);
    i->gui = (const clap_plugin_gui*) i->p->get_extension (i->p, CLAP_EXT_GUI); i->state = (const clap_plugin_state*) i->p->get_extension (i->p, CLAP_EXT_STATE);
    i->params = (const clap_plugin_params*) i->p->get_extension (i->p, CLAP_EXT_PARAMS);
    if (i->params && getenv ("AUTO")) for (uint32_t k = 0; k < i->params->count (i->p); ++k) { clap_param_info q {}; if (i->params->get_info (i->p, k, &q) && (q.flags & CLAP_PARAM_IS_AUTOMATABLE)) i->ids.push_back (q); }
    if (auto* ports = (const clap_plugin_audio_ports*) i->p->get_extension (i->p, CLAP_EXT_AUDIO_PORTS))
        for (uint32_t k = 0; k < ports->count (i->p, false); ++k) { clap_audio_port_info q {}; ports->get (i->p, k, false, &q); i->outs.push_back (std::min (q.channel_count, 2u)); }
    i->p->activate (i->p, 48000, 16, 512); i->run = true; auto* raw = i.get(); i->audio = std::thread (audioLoop, raw, seed);
    all.push_back (std::move (i)); return raw;
}
static void removeAt (size_t n) { auto* i = all[n].get(); if (i->wnd) closeGui (i); act ("destroy", i); i->run = false; i->audio.join(); i->p->deactivate (i->p); i->p->destroy (i->p); all.erase (all.begin() + (long long) n); }

int main (int argc, char** argv)
{
    mainId = GetCurrentThreadId(); setvbuf (stdout, nullptr, _IONBF, 0);
    std::mt19937 r ((unsigned) atoi (argv[1])); const int seconds = atoi (argv[2]);
    AddVectoredExceptionHandler (0, [] (EXCEPTION_POINTERS* e) -> LONG { auto c = e->ExceptionRecord->ExceptionCode; if (c == 0xe06d7363) stack ("C++ throw", nullptr); return 0; });
    SetUnhandledExceptionFilter (unhandled);
    WNDCLASSA wc {}; wc.lpfnWndProc = DefWindowProcA; wc.hInstance = GetModuleHandle (0); wc.lpszClassName = "OmegaCrashHost"; RegisterClassA (&wc);
    std::vector<HMODULE> mods;
    for (int a = 3; a < argc; ++a)
    {
        auto m = LoadLibraryExA (argv[a], nullptr, LOAD_WITH_ALTERED_SEARCH_PATH); if (! m) { printf ("cannot load %s\n", argv[a]); return 2; }
        hookImport (m, "IsProcessorFeaturePresent", (void*) featureHook); hookImport (m, "GetForegroundWindow", (void*) frontHook); SetUnhandledExceptionFilter (unhandled);
        ((const clap_plugin_entry*) GetProcAddress (m, "clap_entry"))->init (argv[a]); mods.push_back (m); make (m, r());
    }
    if (getenv ("PROBE"))
    {
        auto* i = all[0].get(); const int at = atoi (getenv ("PROBE"));
        openGui (i); if (at) SetWindowPos (i->wnd, HWND_TOPMOST, at, at, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
        for (int z = 0; z < 100; ++z) { pump(); Sleep (3); }
        const auto name = [&] { std::string v; clap_ostream s { &v, [] (const clap_ostream* o, const void* b, uint64_t z) -> int64_t { ((std::string*) o->ctx)->append ((const char*) b, z); return (int64_t) z; } }; i->state->save (i->p, &s); auto k = v.find ("presetName=\""); return k == v.npos ? std::string ("(none)") : v.substr (k + 12, v.find ('"', k + 12) - k - 12); };
        const auto windows = [] (const char* when) { printf ("%s:", when); EnumThreadWindows (mainId, [] (HWND w, LPARAM) { char c[100]; GetClassNameA (w, c, 100); RECT q; GetWindowRect (w, &q); if (IsWindowVisible (w)) printf (" [%s %ld,%ld %ldx%ld]", c, q.left, q.top, q.right - q.left, q.bottom - q.top); return TRUE; }, 0); printf ("\n"); };
        HWND c = GetWindow (i->wnd, GW_CHILD); RECT q; GetClientRect (c, &q); const float k = (float) q.right / 1500.0f; printf ("child %ldx%ld preset %s\n", q.right, q.bottom, name().c_str());
        const auto click = [&] (float x) { auto p = MAKELPARAM ((int) (x * k), (int) (20 * k)); if (at) { POINT g { (int) (x * k), (int) (20 * k) }; ClientToScreen (c, &g); SetCursorPos (g.x, g.y); } PostMessageA (c, WM_MOUSEMOVE, 0, p); PostMessageA (c, WM_LBUTTONDOWN, MK_LBUTTON, p); PostMessageA (c, WM_LBUTTONUP, 0, p); pump(); };
        click (863); printf ("after next: %s\n", name().c_str()); click (730); windows ("menu 0 ms"); for (int z = 0; z < 30; ++z) { pump(); Sleep (3); } windows ("menu 100 ms");
        if (atoi (getenv ("PROBE2"))) { closeGui (i); for (int z = 0; z < 60; ++z) { pump(); Sleep (3); } puts ("closed window with list open: survived"); }
        while (! all.empty()) removeAt (0); return 0;
    }
    const auto end = GetTickCount64() + 1000ull * seconds; int made = 0, opened = 0, clicks = 0, saves = 0, bars = 0, menus = 0, menusUp = 0;
    while (GetTickCount64() < end)
    {
        auto n = r() % all.size(); auto* i = all[n].get(); const auto what = r() % 100;
        if (what < 8) { openGui (i); ++opened; }
        else if (what < 13) closeGui (i);
        else if (what < 15 && all.size() < 6) { make (mods[r() % mods.size()], r()); ++made; }
        else if (what < 17 && all.size() > 2) removeAt (n);
        else if (what < 24 && i->state) { act ("save state", i); i->saved.clear(); clap_ostream s { &i->saved, [] (const clap_ostream* o, const void* b, uint64_t z) -> int64_t { auto* v = (std::vector<char>*) o->ctx; v->insert (v->end(), (const char*) b, (const char*) b + z); return (int64_t) z; } }; i->state->save (i->p, &s); ++saves; }
        else if (what < 28 && ! i->saved.empty()) { act ("load state", i); struct R { std::vector<char>* v; size_t at; } rd { &i->saved, 0 }; clap_istream s { &rd, [] (const clap_istream* o, void* b, uint64_t z) -> int64_t { auto* q = (R*) o->ctx; auto k = std::min<size_t> (z, q->v->size() - q->at); memcpy (b, q->v->data() + q->at, k); q->at += k; return (int64_t) k; } }; i->state->load (i->p, &s); }
        else if (what < 33 && i->wnd) { act ("resize", i); uint32_t w = 700 + r() % 1200, h = w * 534 / 1200; i->gui->adjust_size (i->p, &w, &h); if (r() % 2) ++w; SetWindowPos (i->wnd, 0, 0, 0, w, h, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); i->gui->set_size (i->p, w, h); }
        else if (i->wnd && getenv ("BAR") && what < 75)
        {
            if (HWND c = GetWindow (i->wnd, GW_CHILD))
            {
                // Only "<", ">" and the name (which opens the list); never SAVE and never a choice from the list.
                RECT q; GetClientRect (c, &q); const float k = (float) q.right / 1500.0f; const int kind = (int) (r() % 5);
                const float at = kind < 2 ? 613.0f : kind < 4 ? 863.0f : 730.0f; const auto p = MAKELPARAM ((int) (at * k), (int) (20 * k));
                front = i->wnd; act (kind < 2 ? "previous preset" : kind < 4 ? "next preset" : "open preset list", i); ++bars;
                PostMessageA (c, WM_MOUSEMOVE, 0, p); PostMessageA (c, WM_LBUTTONDOWN, MK_LBUTTON, p); PostMessageA (c, WM_LBUTTONUP, 0, p); pump();
                if (kind == 4)
                {
                    int shown = 0; EnumThreadWindows (mainId, [] (HWND w, LPARAM p) { if (IsWindowVisible (w) && ! GetPropA (w, "x")) ++*(int*) p; return TRUE; }, (LPARAM) &shown); int hosts = 0; for (auto& x : all) hosts += x->wnd ? 1 : 0;
                    if (shown > hosts) ++menusUp;
                    if (! getenv ("FAST")) for (int z = 0; z < 25; ++z) { pump(); Sleep (2); }
                    ++menus;
                    if (r() % 2) closeGui (i); else if (all.size() > 1) removeAt (n);
                    for (int z = 0; z < 25; ++z) { pump(); Sleep (2); }
                }
            }
        }
        else if (i->wnd)
        {
            if (HWND c = GetWindow (i->wnd, GW_CHILD))
            {
                RECT q; GetClientRect (c, &q); int x = (int) (r() % (unsigned) std::max (1L, q.right)), y = (int) (r() % (unsigned) std::max (1L, q.bottom));
                if (y > q.bottom / 14) // never the preset bar: a click there could touch saved presets
                {
                    act ("drag", i); ++clicks; const auto pos = [] (int a, int b) { return MAKELPARAM (a, b); };
                    PostMessageA (c, WM_MOUSEMOVE, 0, pos (x, y)); PostMessageA (c, WM_LBUTTONDOWN, MK_LBUTTON, pos (x, y)); pump();
                    for (int k = 0; k < 4; ++k) { x += (int) (r() % 160) - 80; y = std::max<int> (q.bottom / 14 + 1, y + (int) (r() % 160) - 80); PostMessageA (c, WM_MOUSEMOVE, MK_LBUTTON, pos (x, y)); pump(); }
                    PostMessageA (c, WM_LBUTTONUP, 0, pos (x, y));
                }
            }
        }
        i = all[r() % all.size()].get(); // the action above may have destroyed the last one
        for (int k = 0; k < 20 && ! i->ids.empty(); ++k) { auto& q = i->ids[r() % i->ids.size()]; double v = 0; char t[256] {}; i->params->get_value (i->p, q.id, &v); i->params->value_to_text (i->p, q.id, v, t, 256); i->params->text_to_value (i->p, q.id, t, &v); }
        if (i->wnd && getenv ("AUTO") && r() % 2) if (HWND c = GetWindow (i->wnd, GW_CHILD))
        {
            RECT q; GetClientRect (c, &q); const int x = (int) (r() % (unsigned) std::max (1L, q.right)), y = q.bottom / 14 + 1 + (int) (r() % (unsigned) std::max (1L, q.bottom - q.bottom / 14 - 1)); const auto p = MAKELPARAM (x, y);
            act ("wheel / right-click / double-click", i); PostMessageA (c, WM_MOUSEMOVE, 0, p);
            switch (r() % 3) { case 0: { POINT g { x, y }; ClientToScreen (c, &g); PostMessageA (c, WM_MOUSEWHEEL, MAKEWPARAM (0, r() % 2 ? 120 : -120), MAKELPARAM (g.x, g.y)); break; }
                case 1: PostMessageA (c, WM_RBUTTONDOWN, MK_RBUTTON, p); PostMessageA (c, WM_RBUTTONUP, 0, p); break;
                default: for (int z = 0; z < 2; ++z) { PostMessageA (c, WM_LBUTTONDOWN, MK_LBUTTON, p); PostMessageA (c, WM_LBUTTONUP, 0, p); } }
        }
        const auto until = GetTickCount64() + r() % 40; do { pump(); Sleep (1); } while (GetTickCount64() < until);
        for (auto& x : all) if (x->wnd) RedrawWindow (GetWindow (x->wnd, GW_CHILD), 0, 0, RDW_INVALIDATE);
    }
    while (! all.empty()) removeAt (0);
    printf ("finished clean: %d actions, %d opens, %d clicks, %d extra instances, %d saves, %d preset clicks, %d lists closed (%d on screen)\n", step.load(), opened, clicks, made, saves, bars, menus, menusUp);
}
