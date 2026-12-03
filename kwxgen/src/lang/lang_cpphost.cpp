/////////////////////////////////////////////////////////////////////////////
// Purpose:   C++ host code generator — the kwxApp_* application bridge
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
/////////////////////////////////////////////////////////////////////////////

#include "lang_cpphost.h"

#include "../file_writer.h"
#include "lang_common.h"

#include <array>
#include <filesystem>
#include <print>
#include <string>
#include <string_view>
#include <vector>

namespace fs = std::filesystem;

// The bridge is a fixed transcription of the application contract the six language
// repositories used to vendor.  It is not derived from the parsed model: a kwxApp_* symbol is
// a property of the process's wxApp, not of a wrapped class, so there is nothing to emit per
// declaration.  Every symbol is declared in the header, defined in the source and listed in
// CppHostBridgeSymbols() — the export manifest records exactly that list.
static constexpr std::string_view kHostHeader = R"CPPHOST(// kwxApp — the kwxFFI application bridge.
//
// Every foreign-language binding calls these functions to start wxWidgets, drive its event
// loop and shut it down.  include/kwxapp_host.h and src/kwxapp_host.cpp are emitted together
// by `kwxgen generate-app --lang cpp` and compiled into the kwxFFI library, so a process has
// exactly one definition of each kwxApp_* symbol no matter how many bindings it links.
//
// One wxTheApp per process.  kwxApp_Initialize() creates the single wxApp subclass
// (kwxAppImpl) through wxIMPLEMENT_APP_NO_MAIN, so wxTheApp is this bridge's application
// object for the lifetime of the process.  The console lifecycle (kwxConsoleInitialize in
// src/kwx_console.cpp) installs a wxAppConsole instead, and the two are mutually exclusive:
// a program starts wxWidgets through exactly one of them.  Calling both in one process either
// adopts the application object that already exists or leaves a half-initialized one, so a
// console program must not link a GUI initializer into the same process and call it.
//
// The kwxApp_ prefix is shared with the kwxApp override-hook family
// (include/kwx_hook_exports.h: kwxApp_Create, kwxApp_Delete, kwxApp_SetOn*).  Those act on an
// instance a binding creates; these are the process-wide entry points.  The overlap is
// deliberate and documented in docs/decisions.md.
//
// String ownership: a function returning `const char*` points at a buffer this file caches,
// valid until the next call of the same getter; a function returning `char*` allocates a
// UTF-8 copy the caller releases with kwxApp_FreeString().

#pragma once

#include "kwx_def.h"

// Minimum allowed idle interval in milliseconds.  A smaller interval is treated as "disabled"
// so a binding cannot spin the idle timer and burn a core.
#define KWXAPP_MIN_IDLE_INTERVAL_MS 100

#ifdef __cplusplus
extern "C"
{
#endif

    /*-----------------------------------------------------------------------------
        Application Lifecycle
    -----------------------------------------------------------------------------*/

    /* Initialize wxWidgets. Call once before any other wx function.
     * argc/argv can be passed from main(), or use 0/NULL if not needed.
     * Returns non-zero on success, zero on failure. */
    EXPORT int kwxApp_Initialize(int argc, char** argv);

    /* Run the main event loop. Blocks until the application exits.
     * Returns the application exit code. */
    EXPORT int kwxApp_MainLoop(void);

    /* Exit the main event loop. Call from an event handler to quit. */
    EXPORT void kwxApp_ExitMainLoop(void);

    /* Shutdown wxWidgets and clean up. Optional - called automatically on exit. */
    EXPORT void kwxApp_Shutdown(void);

    /* Returns non-zero if the application is terminating. */
    EXPORT int kwxApp_IsTerminating(void);

    /*-----------------------------------------------------------------------------
        Application Properties
    -----------------------------------------------------------------------------*/

    /* Get/Set application name (used in dialogs, config files, etc.) */
    EXPORT const char* kwxApp_GetAppName(void);
    EXPORT void kwxApp_SetAppName(const char* name);

    /* Get/Set vendor name */
    EXPORT const char* kwxApp_GetVendorName(void);
    EXPORT void kwxApp_SetVendorName(const char* name);

    /* Get/Set the top-level window */
    EXPORT void* kwxApp_GetTopWindow(void);
    EXPORT void kwxApp_SetTopWindow(void* window);

    /* Control whether app exits when last frame is deleted */
    EXPORT void kwxApp_SetExitOnFrameDelete(int flag);
    EXPORT int kwxApp_GetExitOnFrameDelete(void);

    /*-----------------------------------------------------------------------------
        System Information
    -----------------------------------------------------------------------------*/

    /* Get display size in pixels */
    EXPORT void kwxApp_GetDisplaySize(int* width, int* height);

    /* Get current mouse position */
    EXPORT void kwxApp_GetMousePosition(int* x, int* y);

    /* Get OS version. Returns OS type (e.g., wxOS_WINDOWS_NT).
     * major/minor can be NULL if not needed. */
    EXPORT int kwxApp_GetOsVersion(int* major, int* minor);

    /* Get OS description string. Caller must free the returned string. */
    EXPORT char* kwxApp_GetOsDescription(void);

    /* Get user ID. Caller must free the returned string. */
    EXPORT char* kwxApp_GetUserId(void);

    /* Get user name. Caller must free the returned string. */
    EXPORT char* kwxApp_GetUserName(void);

    /*-----------------------------------------------------------------------------
        Event Processing
    -----------------------------------------------------------------------------*/

    /* Process pending events. Returns non-zero if events were pending. */
    EXPORT int kwxApp_Pending(void);

    /* Dispatch the next event. */
    EXPORT void kwxApp_Dispatch(void);

    /* Yield to allow pending events to be processed.
     * Use SafeYield when called from an event handler. */
    EXPORT int kwxApp_Yield(void);
    EXPORT int kwxApp_SafeYield(void* window);

    /*-----------------------------------------------------------------------------
        Post-Dispatch Hook
    -----------------------------------------------------------------------------*/

    /* Install a callback that runs after every dispatched event and after every
     * pending-event drain. A runtime whose own jobs must interleave with wxWidgets events
     * (the QuickJS host's job pump) registers it once at startup; passing NULL clears it and
     * is equivalent to kwxApp_ClearPostDispatchHook(). The hook is never called while no GUI
     * application exists, so a console run is unaffected. */
    EXPORT void kwxApp_SetPostDispatchHook(void (*callback)(void*), void* data);
    EXPORT void kwxApp_ClearPostDispatchHook(void);

    /*-----------------------------------------------------------------------------
        Idle Timer (for periodic background tasks)
    -----------------------------------------------------------------------------*/

    /* Set idle callback interval in milliseconds.
     * Pass 0 to disable. Minimum is KWXAPP_MIN_IDLE_INTERVAL_MS.
     * The callback_func receives callback_data as its argument. */
    typedef void (*kwxApp_IdleCallback)(void* data);
    EXPORT void kwxApp_SetIdleCallback(int interval_ms, kwxApp_IdleCallback callback_func,
                                       void* callback_data);

    /* Get current idle interval, or 0 if disabled. */
    EXPORT int kwxApp_GetIdleInterval(void);

    /*-----------------------------------------------------------------------------
        Utilities
    -----------------------------------------------------------------------------*/

    /* Initialize all image handlers (PNG, JPEG, etc.) */
    EXPORT void kwxApp_InitAllImageHandlers(void);

    /* Enable/disable tooltips globally */
    EXPORT void kwxApp_EnableTooltips(int enable);

    /* Set tooltip delay in milliseconds */
    EXPORT void kwxApp_SetTooltipDelay(int milliseconds);

    /* System bell */
    EXPORT void kwxApp_Bell(void);

    /* Sleep for specified duration */
    EXPORT void kwxApp_Sleep(int seconds);
    EXPORT void kwxApp_MilliSleep(int milliseconds);

    /* Find window by ID, label, or name. Returns window pointer or NULL. */
    EXPORT void* kwxApp_FindWindowById(int id, void* parent);
    EXPORT void* kwxApp_FindWindowByLabel(const char* label, void* parent);
    EXPORT void* kwxApp_FindWindowByName(const char* name, void* parent);

    /* Free a string returned by kwxApp functions */
    EXPORT void kwxApp_FreeString(char* str);

#ifdef __cplusplus
}
#endif
)CPPHOST";

static constexpr std::string_view kHostSource = R"CPPHOST(// kwxApp — the kwxFFI application bridge.
//
// The implementation of include/kwxapp_host.h.  Both files are emitted by
// `kwxgen generate-app --lang cpp` and compiled into the kwxFFI library, so every language
// binding resolves the same definitions instead of compiling its own copy.
//
// One wxTheApp per process.  wxIMPLEMENT_APP_NO_MAIN(kwxAppImpl) below registers this app
// subclass as the object wxEntryStart() adopts, so kwxApp_Initialize() owns wxTheApp until
// kwxApp_Shutdown() releases it.  The console lifecycle (kwxConsoleInitialize in
// src/kwx_console.cpp) creates a wxAppConsole instead, so this bridge and the console path
// are mutually exclusive in one process: a program starts wxWidgets through exactly one of
// them and never calls the other afterwards.

#include "kwxapp_host.h"

#include "kwx_wrapper.h"

#include <wx/cmdline.h>

#include <cstdlib>

/*-----------------------------------------------------------------------------
    Internal state
-----------------------------------------------------------------------------*/
namespace
{
    bool g_initialized = false;
    bool g_terminating = false;

    // Idle timer support
    kwxApp_IdleCallback g_idleCallback = nullptr;
    void* g_idleCallbackData = nullptr;

    // Post-dispatch hook.  A runtime whose own jobs must interleave with wxWidgets events
    // (the QuickJS host's job pump) installs it once at startup; a null hook is the normal
    // case and costs one comparison per dispatch.
    void (*g_postDispatchHook)(void*) = nullptr;
    void* g_postDispatchHookData = nullptr;

    // Cached strings for the Get functions, so a `const char*` result stays valid until the
    // next call of the same getter instead of pointing at a temporary.
    wxString g_cachedAppName;
    wxString g_cachedVendorName;

    // Convert a wxString to a C string the caller releases with kwxApp_FreeString().
    // wxStrdup() copies the UTF-8 bytes into a malloc'd block, which is exactly what free()
    // (and wxCFree()) releases; passing the scoped buffer keeps the conversion in UTF-8.
    char* wxStringToNewCStr(const wxString& str)
    {
        return ::wxStrdup(str.utf8_str());
    }

    // Run the post-dispatch hook.  It is skipped while no GUI application exists, so a
    // console run that links this bridge never calls a GUI runtime's job pump.
    void InvokePostDispatchHook()
    {
        if (g_postDispatchHook != nullptr && wxTheApp != nullptr)
        {
            g_postDispatchHook(g_postDispatchHookData);
        }
    }
}  // namespace

/*-----------------------------------------------------------------------------
    Idle Timer Class
-----------------------------------------------------------------------------*/
class kwxIdleTimer : public wxTimer
{
public:
    void Notify() override
    {
        if (g_idleCallback)
        {
            g_idleCallback(g_idleCallbackData);
        }
    }
};

static kwxIdleTimer* g_idleTimer = nullptr;

/*-----------------------------------------------------------------------------
    The wxApp subclass (hidden from C callers)
-----------------------------------------------------------------------------*/
class kwxAppImpl : public wxApp
{
public:
    bool OnInit() override
    {
        if (!wxApp::OnInit())
        {
            return false;
        }
        g_idleTimer = new kwxIdleTimer();
        return true;
    }

    int OnExit() override
    {
        g_terminating = true;
        if (g_idleTimer)
        {
            g_idleTimer->Stop();
            delete g_idleTimer;
            g_idleTimer = nullptr;
        }
        return wxApp::OnExit();
    }

    // Both entry points call the post-dispatch hook after the base implementation: the event
    // loop drives events through Dispatch(), while a host that pumps events by hand (an
    // embedded runtime without a main loop) drives them through ProcessPendingEvents().
    bool Dispatch() override
    {
        const bool dispatched = wxApp::Dispatch();
        InvokePostDispatchHook();
        return dispatched;
    }

    void ProcessPendingEvents() override
    {
        wxApp::ProcessPendingEvents();
        InvokePostDispatchHook();
    }

    // Prevent wxApp from failing on foreign language command line args
    void OnInitCmdLine(wxCmdLineParser& parser) override { parser.SetCmdLine(""); }

    bool OnCmdLineParsed([[maybe_unused]] wxCmdLineParser& parser) override { return true; }
};

// This is the actual wxApp instance
wxIMPLEMENT_APP_NO_MAIN(kwxAppImpl);

/*-----------------------------------------------------------------------------
    C Interface Implementation
-----------------------------------------------------------------------------*/
extern "C"
{
    /*-------------------------------------------------------------------------
        Application Lifecycle
    -------------------------------------------------------------------------*/
    EXPORT int kwxApp_Initialize(int argc, char** argv)
    {
        if (g_initialized)
        {
            return 1;  // Already initialized
        }

        // wxWidgets requires valid argc/argv
        static char* dummy_argv[] = { const_cast<char*>("kwxApp"), nullptr };
        if (argc <= 0 || argv == nullptr)
        {
            argc = 1;
            argv = dummy_argv;
        }

        if (!wxEntryStart(argc, argv))
        {
            return 0;
        }

        if (!wxTheApp || !wxTheApp->CallOnInit())
        {
            wxEntryCleanup();
            return 0;
        }

        g_initialized = true;
        return 1;
    }

    EXPORT int kwxApp_MainLoop()
    {
        if (!g_initialized || !wxTheApp)
        {
            return -1;
        }
        return wxTheApp->OnRun();
    }

    EXPORT void kwxApp_ExitMainLoop()
    {
        if (wxTheApp)
        {
            wxTheApp->ExitMainLoop();
        }
    }

    EXPORT void kwxApp_Shutdown()
    {
        if (g_initialized)
        {
            g_terminating = true;
            if (wxTheApp)
            {
                wxTheApp->OnExit();
            }
            wxEntryCleanup();
            g_initialized = false;
        }
    }

    EXPORT int kwxApp_IsTerminating()
    {
        return g_terminating ? 1 : 0;
    }

    /*-------------------------------------------------------------------------
        Application Properties
    -------------------------------------------------------------------------*/
    EXPORT const char* kwxApp_GetAppName()
    {
        if (!wxTheApp)
        {
            return "";
        }
        g_cachedAppName = wxTheApp->GetAppName();
        return g_cachedAppName.utf8_str();
    }

    EXPORT void kwxApp_SetAppName(const char* name)
    {
        if (wxTheApp && name)
        {
            wxTheApp->SetAppName(wxString::FromUTF8(name));
        }
    }

    EXPORT const char* kwxApp_GetVendorName()
    {
        if (!wxTheApp)
        {
            return "";
        }
        g_cachedVendorName = wxTheApp->GetVendorName();
        return g_cachedVendorName.utf8_str();
    }

    EXPORT void kwxApp_SetVendorName(const char* name)
    {
        if (wxTheApp && name)
        {
            wxTheApp->SetVendorName(wxString::FromUTF8(name));
        }
    }

    EXPORT void* kwxApp_GetTopWindow()
    {
        return wxTheApp ? wxTheApp->GetTopWindow() : nullptr;
    }

    EXPORT void kwxApp_SetTopWindow(void* window)
    {
        if (wxTheApp)
        {
            wxTheApp->SetTopWindow(static_cast<wxWindow*>(window));
        }
    }

    EXPORT void kwxApp_SetExitOnFrameDelete(int flag)
    {
        if (wxTheApp)
        {
            wxTheApp->SetExitOnFrameDelete(flag != 0);
        }
    }

    EXPORT int kwxApp_GetExitOnFrameDelete()
    {
        return (wxTheApp && wxTheApp->GetExitOnFrameDelete()) ? 1 : 0;
    }

    /*-------------------------------------------------------------------------
        System Information
    -------------------------------------------------------------------------*/
    EXPORT void kwxApp_GetDisplaySize(int* width, int* height)
    {
        wxSize size = wxGetDisplaySize();
        if (width)
        {
            *width = size.GetWidth();
        }
        if (height)
        {
            *height = size.GetHeight();
        }
    }

    EXPORT void kwxApp_GetMousePosition(int* x, int* y)
    {
        wxPoint pos = wxGetMousePosition();
        if (x)
        {
            *x = pos.x;
        }
        if (y)
        {
            *y = pos.y;
        }
    }

    EXPORT int kwxApp_GetOsVersion(int* major, int* minor)
    {
        return static_cast<int>(wxGetOsVersion(major, minor));
    }

    EXPORT char* kwxApp_GetOsDescription()
    {
        return wxStringToNewCStr(wxGetOsDescription());
    }

    EXPORT char* kwxApp_GetUserId()
    {
        return wxStringToNewCStr(wxGetUserId());
    }

    EXPORT char* kwxApp_GetUserName()
    {
        return wxStringToNewCStr(wxGetUserName());
    }

    /*-------------------------------------------------------------------------
        Event Processing
    -------------------------------------------------------------------------*/
    EXPORT int kwxApp_Pending()
    {
        return (wxTheApp && wxTheApp->Pending()) ? 1 : 0;
    }

    EXPORT void kwxApp_Dispatch()
    {
        if (wxTheApp)
        {
            wxTheApp->Dispatch();
        }
    }

    EXPORT int kwxApp_Yield()
    {
        return wxYield() ? 1 : 0;
    }

    EXPORT int kwxApp_SafeYield(void* window)
    {
        return wxSafeYield(static_cast<wxWindow*>(window)) ? 1 : 0;
    }

    /*-------------------------------------------------------------------------
        Post-Dispatch Hook
    -------------------------------------------------------------------------*/
    EXPORT void kwxApp_SetPostDispatchHook(void (*callback)(void*), void* data)
    {
        g_postDispatchHook = callback;
        g_postDispatchHookData = callback != nullptr ? data : nullptr;
    }

    EXPORT void kwxApp_ClearPostDispatchHook()
    {
        g_postDispatchHook = nullptr;
        g_postDispatchHookData = nullptr;
    }

    /*-------------------------------------------------------------------------
        Idle Timer
    -------------------------------------------------------------------------*/
    EXPORT void kwxApp_SetIdleCallback(int interval_ms, kwxApp_IdleCallback callback_func,
                                       void* callback_data)
    {
        g_idleCallback = callback_func;
        g_idleCallbackData = callback_data;

        if (g_idleTimer)
        {
            if (g_idleTimer->IsRunning())
            {
                g_idleTimer->Stop();
            }

            if (callback_func && interval_ms >= KWXAPP_MIN_IDLE_INTERVAL_MS)
            {
                g_idleTimer->Start(interval_ms, false);
            }
        }
    }

    EXPORT int kwxApp_GetIdleInterval()
    {
        if (g_idleTimer && g_idleTimer->IsRunning())
        {
            return g_idleTimer->GetInterval();
        }
        return 0;
    }

    /*-------------------------------------------------------------------------
        Utilities
    -------------------------------------------------------------------------*/
    EXPORT void kwxApp_InitAllImageHandlers()
    {
        wxInitAllImageHandlers();
    }

    EXPORT void kwxApp_EnableTooltips(int enable)
    {
        wxToolTip::Enable(enable != 0);
    }

    EXPORT void kwxApp_SetTooltipDelay(int milliseconds)
    {
        wxToolTip::SetDelay(milliseconds);
    }

    EXPORT void kwxApp_Bell()
    {
        wxBell();
    }

    EXPORT void kwxApp_Sleep(int seconds)
    {
        wxSleep(seconds);
    }

    EXPORT void kwxApp_MilliSleep(int milliseconds)
    {
        wxMilliSleep(milliseconds);
    }

    EXPORT void* kwxApp_FindWindowById(int id, void* parent)
    {
        return wxWindow::FindWindowById(static_cast<long>(id),
                                        static_cast<const wxWindow*>(parent));
    }

    EXPORT void* kwxApp_FindWindowByLabel(const char* label, void* parent)
    {
        if (!label)
        {
            return nullptr;
        }
        return wxFindWindowByLabel(wxString::FromUTF8(label), static_cast<wxWindow*>(parent));
    }

    EXPORT void* kwxApp_FindWindowByName(const char* name, void* parent)
    {
        if (!name)
        {
            return nullptr;
        }
        return wxFindWindowByName(wxString::FromUTF8(name), static_cast<wxWindow*>(parent));
    }

    EXPORT void kwxApp_FreeString(char* str)
    {
        free(str);
    }
}  // extern "C"
)CPPHOST";

// Every C symbol the emitted source defines with EXPORT, in sorted order.
[[nodiscard]] std::vector<std::string_view> CppHostBridgeSymbols()
{
    static constexpr std::array<std::string_view, 37> BRIDGE_SYMBOLS {
        "kwxApp_Bell",
        "kwxApp_ClearPostDispatchHook",
        "kwxApp_Dispatch",
        "kwxApp_EnableTooltips",
        "kwxApp_ExitMainLoop",
        "kwxApp_FindWindowById",
        "kwxApp_FindWindowByLabel",
        "kwxApp_FindWindowByName",
        "kwxApp_FreeString",
        "kwxApp_GetAppName",
        "kwxApp_GetDisplaySize",
        "kwxApp_GetExitOnFrameDelete",
        "kwxApp_GetIdleInterval",
        "kwxApp_GetMousePosition",
        "kwxApp_GetOsDescription",
        "kwxApp_GetOsVersion",
        "kwxApp_GetTopWindow",
        "kwxApp_GetUserId",
        "kwxApp_GetUserName",
        "kwxApp_GetVendorName",
        "kwxApp_InitAllImageHandlers",
        "kwxApp_Initialize",
        "kwxApp_IsTerminating",
        "kwxApp_MainLoop",
        "kwxApp_MilliSleep",
        "kwxApp_Pending",
        "kwxApp_SafeYield",
        "kwxApp_SetAppName",
        "kwxApp_SetExitOnFrameDelete",
        "kwxApp_SetIdleCallback",
        "kwxApp_SetPostDispatchHook",
        "kwxApp_SetTooltipDelay",
        "kwxApp_SetTopWindow",
        "kwxApp_SetVendorName",
        "kwxApp_Shutdown",
        "kwxApp_Sleep",
        "kwxApp_Yield",
    };
    return { BRIDGE_SYMBOLS.begin(), BRIDGE_SYMBOLS.end() };
}

void CppHostEmitter::Generate([[maybe_unused]] const ParsedFFI& parsed_ffi,
                              [[maybe_unused]] const fs::path& out_dir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);
    ReportDiagnostic(DiagnosticSeverity::error,
                     "the 'cpp' backend emits no API tree; run 'generate-app --lang cpp' instead");
}

void CppHostEmitter::GenerateApp([[maybe_unused]] const ParsedFFI& parsed_ffi,
                                 const fs::path& app_dir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);

    const fs::path include_dir = app_dir / "include";
    const fs::path src_dir = app_dir / "src";
    if (!EnsureDirectory(include_dir) || !EnsureDirectory(src_dir))
    {
        return;
    }

    GenerateHostHeader(include_dir);
    GenerateHostSource(src_dir);

    std::println(stderr, "C++ host app: checked include/kwxapp_host.h, src/kwxapp_host.cpp in {}",
                 app_dir.string());
}

VerifyResult CppHostEmitter::Verify(const ParsedFFI& /* parsed_ffi */,
                                    const std::filesystem::path& /* directory */)
{
    // Nothing to verify beyond the byte comparison `--check` performs on the emitted tree.
    VerifyResult result;
    result.success = true;
    result.messages.emplace_back(
        "C++ host verify: the generated bridge is verified by generate-app --check");
    return result;
}

void CppHostEmitter::GenerateHostHeader(const std::filesystem::path& include_dir)
{
    const fs::path path = include_dir / "kwxapp_host.h";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedAppHeader(writer);
    writer << kHostHeader;
}

void CppHostEmitter::GenerateHostSource(const std::filesystem::path& src_dir)
{
    const fs::path path = src_dir / "kwxapp_host.cpp";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedAppHeader(writer);
    writer << kHostSource;
}
