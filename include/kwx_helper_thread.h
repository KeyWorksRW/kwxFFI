#pragma once

// kwxThread — callback-based wxThread implementation.
//
// wxThread::Entry() is pure virtual and protected, so a foreign language cannot derive from
// wxThread to supply the thread body. kwxThread stores the foreign object pointer and an entry
// callback; Entry() calls that callback in the context of the new thread and returns its result
// as the wxThread exit code.
//
// TestDestroy() and OnExit() are virtual hooks as well:
//   * wxWidgets polls the TestDestroy callback while the thread runs, and a non-zero result
//     asks the thread to stop. This is also what makes Pause() and Delete() work, because the
//     base implementation never returns true unless the thread called TestDestroy() itself.
//   * the OnExit callback runs on the exiting thread before it terminates.
// Both callbacks are optional; a null callback keeps the wxWidgets default behavior.
//
// Portability contract: Entry() runs on the new OS thread, so a runtime can host this helper
// only if it can execute a callback on a thread other than the one that owns its interpreter.
// A single-interpreter runtime whose callbacks must run on the GUI thread (for example one
// QuickJS context driving a wx event loop) cannot supply a thread body. The sample whose
// subject is that concurrency is then out of scope for that port; it is not a missing binding.
//
// A runtime that can host it (Go, through the cgo trampoline the Go backend emits as
// kwxGoDispatchThreadEntry) supplies the entry callback and starts the thread with Run().
//
// wxThread::Create() is not exported. C has no overloads, so the instance factory would collide
// with the wxThread_Create constructor export (see docs/non_goals.md). Run() creates the thread
// itself when Create() was not called first. SetPriority() before Run() is honoured because
// wxThreadInternal stores the priority and applies it when the thread is created; a call after
// Run() also reaches the live thread, so the ordering only decides what the entry body sees in
// its first GetPriority().
//
// The callbacks arrive as void* from the foreign runtime and are cast to the typedefs below,
// following the same convention as include/kwx_helper_accessible.h.

#include <wx/thread.h>

#include "kwx_helper_hooks.h"

// Entry callback: receives the foreign object, returns the thread exit code.
typedef void* (*kwxThreadEntryFunc)(void* pObject);

// TestDestroy callback: a non-zero result asks the thread to stop.
typedef int (*kwxThreadTestDestroyFunc)(void* pObject);

// OnExit callback: runs in the context of the exiting thread.
typedef void (*kwxThreadOnExitFunc)(void* pObject);

class kwxThread : public wxThread
{
private:
    void* m_object;
    kwxThreadEntryFunc m_entry_func;
    kwxThreadTestDestroyFunc m_test_destroy_func;
    kwxThreadOnExitFunc m_on_exit_func;
    // Scratch slot the SetHookResult publisher fills; see kwxAppConsole.
    mutable kwxHookResult m_hook_result;

public:
    kwxThread(void* pObject, void* entryFunc, wxThreadKind kind = wxTHREAD_DETACHED);
    ~kwxThread() override = default;

    void SetHookResult(void* result)
    {
        m_hook_result.value = static_cast<std::int64_t>(reinterpret_cast<std::intptr_t>(result));
        m_hook_result.publish = true;
    }

    void SetOnTestDestroy(void* pFunction)
    {
        m_test_destroy_func = (kwxThreadTestDestroyFunc) pFunction;
    }
    void SetOnExit(void* pFunction) { m_on_exit_func = (kwxThreadOnExitFunc) pFunction; }

    // wxThread::SetName() is protected, so a foreign caller cannot reach it. It re-checks
    // that the caller really is the named thread (wxThread::SetName starts with
    // wxCHECK_MSG(this == This(), ...)), so this accessor keeps that contract instead of
    // bypassing it: call it from the entry callback, never from the thread that created it.
    bool SetName(const wxString& name) { return wxThread::SetName(name); }

    ExitCode Entry() override;
    bool TestDestroy() override;

protected:
    void OnExit() override;
};
