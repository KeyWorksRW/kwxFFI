# The application bridge: bootstrap contract

`include/kwxapp_host.h` and `src/kwxapp_host.cpp` are the kwxFFI application bridge. Both files
are **generated**: `kwxgen generate-app --lang cpp` writes them from the `cpp` host backend, into
this repository's root (`kwxgen.config.json` declares `"lang": "cpp"` and `app_out_path: "."`), and
kwxFFI compiles them into the library. Every language binding calls these symbols, so a process
has exactly one definition of each `kwxApp_*` symbol no matter how many bindings it links.

Never edit either file by hand. Change the emitter, then run `generate-app` (and
`generate-app --check` is the drift gate that proves the checked-in bytes match it).

## GUI bootstrap sequence

A GUI program starts wxWidgets through the bridge and drives its own event loop:

```c
#include "kwxapp_host.h"

int main(int argc, char** argv)
{
    // 1. Initialize wxWidgets. Call once, before any other wx function.
    if (!kwxApp_Initialize(argc, argv))
    {
        return 1;
    }

    // 2. Application properties.
    kwxApp_SetAppName("MyApp");
    kwxApp_InitAllImageHandlers();

    // 3. Create the UI with the generated class wrappers (arguments abbreviated).
    void* frame = wxFrame_Create(NULL, ...);
    kwxApp_SetTopWindow(frame);    /* so the app quits with its last frame */
    wxWindow_Show(frame);

    // 4. Run the event loop. Blocks until the application exits.
    return kwxApp_MainLoop();
}
```

- `kwxApp_Initialize` returns non-zero on success, zero on failure; `argc`/`argv` may be
  `0`/`NULL` when the binding has no real arguments. It calls `wxEntryStart` and then
  `wxTheApp->CallOnInit()`; on failure the library is already cleaned up and the function returns
  zero, so a caller never has to call `kwxApp_Shutdown` after a failed initialize.
- `kwxApp_MainLoop` returns the application exit code (and `-1` if the bridge was never
  initialized).
- `kwxApp_ExitMainLoop` is the way to quit from inside an event handler;
  `kwxApp_IsTerminating` reports whether the application is already shutting down.
- `kwxApp_Shutdown` is optional: it runs `OnExit` and `wxEntryCleanup`, and wxWidgets does the
  same on normal process exit.

Two details of the class wrappers the sequence relies on: a widget that takes text (`wxFrame_Create`,
`wxButton_Create`, ...) takes an opaque `wxString*` from `wxString_CreateUTF8`, not a `const char*`,
and the wrapper does not adopt it — delete it with `wxString_Delete` once the widget exists; and a
position/size pair is passed as four separate ints. Event binding goes through `wxClosure_Create`
plus `wxEvtHandler_Connect`, with event ids from the `exp_wxEVT_*()` accessors.

There is one `wxTheApp` per process. `kwxApp_Initialize` creates the single `wxApp` subclass
(`kwxAppImpl`) through `wxIMPLEMENT_APP_NO_MAIN`, so `wxTheApp` is this bridge's application object
for the lifetime of the process. A second `kwxApp_Initialize` returns success without doing
anything.

## The console path, and why it is mutually exclusive

The FFI also exposes a `wxAppConsole` lifecycle for programs that are not GUI applications —
command-line tools, batch utilities and headless workers. It starts wxWidgets with a
`wxAppConsole` even in a build whose GUI libraries are linked, so no display or toolkit connection
is made.

```c
#include "kwx_classes.h"

int main(int argc, char** argv)
{
    // Optional: create the console app when command-line callbacks are needed.
    void* app = kwxAppConsole_Create(NULL);
    kwxAppConsole_SetOnOnInitCmdLine(app, on_init_cmd_line);
    kwxAppConsole_SetOnOnCmdLineParsed(app, on_cmd_line_parsed);

    kwxMessageOutputUseStderr();          // usage/errors -> stderr
    if (!kwxConsoleInitialize(argc, argv))
    {
        return 1;
    }

    /* do the work here, or call kwxConsoleRun() for an event loop */
    int result = 0;
    kwxConsoleShutdown();
    return result;
}
```

The two lifecycles are **mutually exclusive**: a program starts wxWidgets through exactly one of
them. Calling both in one process either adopts the application object that already exists or
leaves a half-initialized one, so a console program must not link a GUI initializer into the same
process and call it.

- `kwxConsoleInitialize` starts wxWidgets and calls the console `OnInit`. Passing `argc <= 0` with
  a null `argv` uses a synthetic program name; `kwxConsoleInitializeFromArgs` takes an argument
  list a binding has already split into strings (element 0 must be the program name).
- **Ownership:** once `kwxConsoleInitialize` has been called, wxWidgets owns the application
  object. Do not call `kwxAppConsole_Delete` on it; `kwxConsoleShutdown` destroys it through
  `wxEntryCleanup`.
- The default `OnInit` parses the command line through `wxCmdLineParser`, and help output or syntax
  errors are written to the active `wxMessageOutput` — call `kwxMessageOutputUseStderr`
  (`include/kwx_log.h`) so they reach stderr.
- **Logging:** a console application's traits install `wxLogStderr`, so `LogError()` /
  `LogWarning()` use wx log formatting. Do not hand-write to stderr yourself.

### Build subsystem rules

A console program must be linked with the console subsystem. This is the consumer's job — the
executable rule of the sample or application must get it right:

- **MSVC:** link with `/SUBSYSTEM:CONSOLE`.
- **CMake:** use `add_executable()` without the `WIN32` keyword.
- **MinGW / clang:** do not pass `-mwindows`.
- **Go:** `go build` without `-ldflags "-H windowsgui"` (the default is the console subsystem).

The kwxFFI library itself is subsystem-neutral; only the final executable's link chooses the
subsystem. If a GUI-subsystem executable is used for a console program anyway, stdout/stderr are
inherited only when the process was launched from an existing console.

## String ownership

The bridge returns two kinds of C string, and the distinction is the header's, not a convention:

- A function returning **`const char*`** (for example `kwxApp_GetAppName`,
  `kwxApp_GetVendorName`) returns a pointer into a buffer the bridge caches. Do not free it. The
  pointer is valid until the next call of the same getter, so copy the text if it has to outlive
  that call.
- A function returning **`char*`** (for example `kwxApp_GetOsDescription`, `kwxApp_GetUserId`,
  `kwxApp_GetUserName`) allocates a new UTF-8 copy. The caller owns it and releases it with
  `kwxApp_FreeString`.

## The idle floor: `KWXAPP_MIN_IDLE_INTERVAL_MS`

`kwxApp_SetIdleCallback(interval_ms, callback, data)` drives a periodic background callback from a
`wxTimer`:

```c
void my_idle_handler(void* data)
{
    /* called every N milliseconds */
}

kwxApp_SetIdleCallback(200, my_idle_handler, NULL);   /* start, 200 ms */
kwxApp_SetIdleCallback(0, NULL, NULL);                /* disable */
```

`KWXAPP_MIN_IDLE_INTERVAL_MS` (`include/kwxapp_host.h:33`) is **100 ms**. An interval below that
is treated as "disabled" — the timer is stopped rather than started — so a binding cannot spin the
idle timer and burn a core. `kwxApp_GetIdleInterval` returns the running interval, or 0 when the
timer is disabled.

## The post-dispatch hook

`kwxApp_SetPostDispatchHook(callback, data)` installs a callback that runs after every dispatched
event and after every pending-event drain. A runtime whose own jobs must interleave with wxWidgets
events (the QuickJS host's job pump) registers it once at startup. Passing `NULL` clears it and is
equivalent to `kwxApp_ClearPostDispatchHook()`. The hook is never called while no GUI application
exists, so a console run is unaffected.

## The `kwxApp_` prefix is shared by design

`include/kwx_hook_exports.h` declares a second, unrelated family with the same prefix:
`kwxApp_Create`, `kwxApp_Delete` and the `kwxApp_SetOn*` override hooks. Those act on a `wxApp`
instance that a binding creates and hands back; the functions in `include/kwxapp_host.h` are the
**process-wide entry points**. The overlap is deliberate — recorded in
[decisions.md](decisions.md#decision-the-cpp-host-backend-owns-the-kwxapp_-application-bridge) — and
none of those symbols may be renamed or re-signed.

## Declaring the bridge from a binding

Every binding declares the subset it calls as plain C externs; nothing is generated per language
for these, because the definitions are inside the kwxFFI library. For Fortran that is an
`interface` block with `bind(C)` (ISO_C_BINDING), for LuaJIT it is `ffi.cdef`, for Rust an
`extern "C"` block — the declarations are a transcription of the header, whose `EXPORT` macro is a
no-op outside the library build.
