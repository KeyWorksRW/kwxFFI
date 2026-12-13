#pragma once

// Base-utility thread, synchronization and dynamic-library classes: wxThread (through the
// kwxThread callback helper), wxSemaphore and wxDynamicLibrary, plus the methods missing from
// the existing wxMutex, wxCriticalSection and wxCondition blocks.
//
// These classes are classified `base-utility` in `.private/coverage_expansion_inventory.md`
// and are therefore listed in `GuiExcludedClasses()` (`kwxgen/src/profile.cpp`), so the `gui`
// profile used by the Go and Julia bindings does not emit them.
//
// kwxgen merges repeated `TClassDef`/`TClassDefExtend` blocks, so the wxMutex, wxCriticalSection
// and wxCondition blocks below add methods to the blocks already in `include/kwx_classes.h`
// instead of redefining those classes.

// ---------------------------------------------------------------------------
// wxThread
// ---------------------------------------------------------------------------

// flags is the wxThreadKind value: 0 = wxTHREAD_DETACHED, 1 = wxTHREAD_JOINABLE.
//
// A detached thread deletes itself as soon as it finishes, so the object must not be touched
// after the thread terminates; a runtime that needs to wait for the result or to free the
// object must create a joinable thread instead.
//
// Start() and Run() are synonyms: wxThread creates the operating-system thread on the first
// Run() call if Create() was not called first (wx/msw/thread.cpp:1055-1072), so a port never
// needs the Create() member, which is not exported because its name collides with this
// constructor (docs/non_goals.md). Both return a wxThreadError value.
//
// SetPriority() before Run() is honoured: wxThreadInternal stores the priority while the OS
// handle is still null and applies it when the thread is created
// (wx/msw/thread.cpp:581-591, 654-657), so create -> SetPriority -> Run and
// Create() -> SetPriority() -> Run are equivalent. A call made after Run() is not lost either —
// wxThreadInternal::SetPriority converts and calls ::SetThreadPriority on the live handle
// (:595-614), and POSIX maps to pthread_setschedparam on STATE_RUNNING/STATE_PAUSED — but the
// entry body would already have read the default from GetPriority(), which is why the sample
// sets it first (thread.cpp:551-556 before the Run() loop at :568-570).
//
// Wait() returns the value the entry callback returned, or (void*)-1 when called on a detached
// thread. The TestDestroy and OnExit callbacks are set with the SetOn* functions; see
// include/kwx_helper_thread.h, which also documents why the entry callback cannot be supplied
// by a runtime whose interpreter must stay on one thread, and which runtimes can supply it.
// wxThread_SetName() names the running thread from its own body, and wxThread_SetNameForCurrent()
// does the same without a wxThread pointer -- see the note above the declaration below.
TClassDef(wxThread) TClass(wxThread) wxThread_Create(void* pObject, void* entryFunc, int flags);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
int wxThread_GetCPUCount();
int wxThread_GetCurrentId();
int wxThread_GetMainId();
TBool wxThread_IsPaused(TSelf(wxThread) pObject);
void wxThread_Sleep(unsigned long milliseconds);
void wxThread_Delete(TSelf(wxThread) pObject);
int wxThread_Start(TSelf(wxThread) pObject);
int wxThread_Run(TSelf(wxThread) pObject);
void* wxThread_Wait(TSelf(wxThread) pObject);
int wxThread_Pause(TSelf(wxThread) pObject);
int wxThread_Resume(TSelf(wxThread) pObject);
TBool wxThread_IsAlive(TSelf(wxThread) pObject);
TBool wxThread_IsRunning(TSelf(wxThread) pObject);
TBool wxThread_TestDestroy(TSelf(wxThread) pObject);
TUInt32 wxThread_GetId(TSelf(wxThread) pObject);
void wxThread_SetPriority(TSelf(wxThread) pObject, int priority);
int wxThread_GetPriority(TSelf(wxThread) pObject);
void wxThread_SetOnTestDestroy(TSelf(wxThread) pObject, void* pFunction);
void wxThread_SetOnExit(TSelf(wxThread) pObject, void* pFunction);
// Result publisher for TestDestroy(); a runtime whose callback trampoline cannot return a
// value publishes the answer here instead.
void wxThread_SetHookResult(TSelf(wxThread) pObject, void* result);

// Names the thread, so debuggers and crash dumps list it by name. wxThread::SetName() is
// protected because it is meant to be called by the thread itself, from its own entry body;
// this export keeps that contract -- wxWidgets asserts when the caller is not the named
// thread (wx/msw/thread.cpp:1204-1210) -- instead of naming whichever thread happens to call
// it. It must therefore be called from the entry callback, not from the thread that created
// the worker. wxThread_SetNameForCurrent() is the equivalent call for a body that wants to
// name itself without holding a wxThread pointer.
TBool wxThread_SetName(TSelf(wxThread) pObject, TClass(wxString) name);

// ---------------------------------------------------------------------------
// wxSemaphore
// ---------------------------------------------------------------------------

// A maxCount of 0 means the semaphore has no upper limit. WaitTimeout() takes a timeout in
// milliseconds and returns wxSEMA_TIMEOUT when it elapses; all methods return a wxSemaError
// value.
TClassDef(wxSemaphore) TClass(wxSemaphore) wxSemaphore_Create(int initial, int maxCount);
void wxSemaphore_Delete(TSelf(wxSemaphore) pObject);
int wxSemaphore_Wait(TSelf(wxSemaphore) pObject);
int wxSemaphore_WaitTimeout(TSelf(wxSemaphore) pObject, int milliseconds);
int wxSemaphore_Post(TSelf(wxSemaphore) pObject);

// ---------------------------------------------------------------------------
// wxDynamicLibrary
// ---------------------------------------------------------------------------

// flags is a combination of the wxDLFlags values. GetSymbol() returns the resolved address of
// the named symbol, or nullptr when it is not found. Detach() gives up ownership of the
// platform handle and returns it as an opaque pointer.
//
// wxDynamicLibrary has no name accessor, so GetName() returns the name most recently passed to
// Load() on this object (an empty string when the library was never loaded).
TClassDef(wxDynamicLibrary) TClass(wxDynamicLibrary) wxDynamicLibrary_Create();
void wxDynamicLibrary_Delete(TSelf(wxDynamicLibrary) pObject);
int wxDynamicLibrary_Load(TSelf(wxDynamicLibrary) pObject, TClass(wxString) name, int flags);
void wxDynamicLibrary_Unload(TSelf(wxDynamicLibrary) pObject);
TBool wxDynamicLibrary_IsLoaded(TSelf(wxDynamicLibrary) pObject);
TBool wxDynamicLibrary_HasSymbol(TSelf(wxDynamicLibrary) pObject, TClass(wxString) name);
void* wxDynamicLibrary_GetSymbol(TSelf(wxDynamicLibrary) pObject, TClass(wxString) name);
void* wxDynamicLibrary_Detach(TSelf(wxDynamicLibrary) pObject);
TClass(wxString) wxDynamicLibrary_GetName(TSelf(wxDynamicLibrary) pObject);
// ListLoaded() returns a wxDynamicLibraryDetailsArray by value; the owning helper is declared
// below and is the returned object.
TClassOwned(kwxDynamicLibraryList) wxDynamicLibrary_ListLoaded();
// MSW-only in wxWidgets; the body is guarded and returns null on the other platforms.
void* wxDynamicLibrary_MSWGetModuleHandle(TClass(wxString) name, void* address);

// ---------------------------------------------------------------------------
// wxDynamicLibraryDetails / kwxDynamicLibraryList
// ---------------------------------------------------------------------------

/* wxDynamicLibrary::ListLoaded() returns a wxDynamicLibraryDetailsArray (a
 * wxBaseArray of value objects) which cannot cross the C boundary, so the list
 * is an owning helper object and each entry is a borrowed
 * wxDynamicLibraryDetails* owned by it.  An entry pointer is valid only while
 * its kwxDynamicLibraryList is alive; never Delete() it. */

TClassDef(wxDynamicLibraryDetails) TClassOwned(wxString)
    wxDynamicLibraryDetails_GetName(TSelf(wxDynamicLibraryDetails) pObject);
TClassOwned(wxString) wxDynamicLibraryDetails_GetPath(TSelf(wxDynamicLibraryDetails) pObject);
TClassOwned(wxString) wxDynamicLibraryDetails_GetVersion(TSelf(wxDynamicLibraryDetails) pObject);
/* GetAddress() in wxWidgets fills both; these split it.  GetAddress returns
 * null and GetLength returns 0 when the platform does not report the mapping. */
void* wxDynamicLibraryDetails_GetAddress(TSelf(wxDynamicLibraryDetails) pObject);
size_t wxDynamicLibraryDetails_GetLength(TSelf(wxDynamicLibraryDetails) pObject);

TClassDef(kwxDynamicLibraryList) TClass(kwxDynamicLibraryList) kwxDynamicLibraryList_Create();
void kwxDynamicLibraryList_Delete(TSelf(kwxDynamicLibraryList) pObject);
size_t kwxDynamicLibraryList_GetCount(TSelf(kwxDynamicLibraryList) pObject);
// Borrowed pointer owned by the list; null when index is out of range.
TClass(wxDynamicLibraryDetails)
    kwxDynamicLibraryList_GetDetails(TSelf(kwxDynamicLibraryList) pObject, size_t index);

// ---------------------------------------------------------------------------
// wxMutex — methods missing from the block in include/kwx_classes.h
// ---------------------------------------------------------------------------

// LockTimeout() takes a timeout in milliseconds and returns wxMUTEX_TIMEOUT when it elapses.
// All methods return a wxMutexError value.
TClassDef(wxMutex) TBool wxMutex_IsOk(TSelf(wxMutex) pObject);
int wxMutex_LockTimeout(TSelf(wxMutex) pObject, int milliseconds);

// ---------------------------------------------------------------------------
// wxCriticalSection — method missing from the block in include/kwx_classes.h
// ---------------------------------------------------------------------------

// TryEnter() returns non-zero when the section was entered and the caller must then call
// wxCriticalSection_Leave().
TClassDef(wxCriticalSection) TBool wxCriticalSection_TryEnter(TSelf(wxCriticalSection) pObject);

// ---------------------------------------------------------------------------
// wxCondition — methods missing from the block in include/kwx_classes.h
// ---------------------------------------------------------------------------

// The associated mutex must be locked before Wait() and WaitTimeout(); WaitTimeout() takes a
// timeout in milliseconds and returns wxCOND_TIMEOUT when it elapses. All methods return a
// wxCondError value.
TClassDef(wxCondition) TBool wxCondition_IsOk(TSelf(wxCondition) pObject);
int wxCondition_WaitTimeout(TSelf(wxCondition) pObject, int milliseconds);

// ---------------------------------------------------------------------------
// Phase 6 residual wave R8a: the remaining public wxThread members.  The instance factory
// Create(unsigned stackSize) cannot cross under its own name (C has no overloads, and the
// constructor export wxThread_Create already owns that C name), so a port starts a thread
// with the existing wxThread_Start / wxThread_Run exports.
// ---------------------------------------------------------------------------
int wxThread_GetKind(TSelf(wxThread) pObject);
TBool wxThread_IsDetached(TSelf(wxThread) pObject);
int wxThread_Kill(TSelf(wxThread) pObject);
// MSW-only in wxWidgets; the body is guarded and returns null on the other platforms.
void* wxThread_MSWGetHandle(TSelf(wxThread) pObject);
TBool wxThread_IsMain();
TBool wxThread_SetConcurrency(size_t level);
TBool wxThread_SetNameForCurrent(TClass(wxString) name);
TClass(wxThread) wxThread_This();
void wxThread_Yield();

// ---------------------------------------------------------------------------
// Phase 6 residual wave R8a: the remaining wxSemaphore members.
// ---------------------------------------------------------------------------
TBool wxSemaphore_IsOk(TSelf(wxSemaphore) pObject);
int wxSemaphore_TryWait(TSelf(wxSemaphore) pObject);

// ---------------------------------------------------------------------------
// Phase 6 residual wave R8a: the remaining wxDynamicLibrary members.  CreateFromName takes
// the library name and the wxDLFlags combination the constructor defaults to wxDL_DEFAULT.
// The raw handle/symbol accessors return opaque addresses; GetPluginsDirectory returns the
// platform plugin directory as a dup'ed UTF-8 string.
// ---------------------------------------------------------------------------
TClass(wxDynamicLibrary) wxDynamicLibrary_CreateFromName(TClass(wxString) libname, int flags);
void* wxDynamicLibrary_GetByOrdinal(TSelf(wxDynamicLibrary) pObject, int ordinal);
void* wxDynamicLibrary_GetLibHandle(TSelf(wxDynamicLibrary) pObject);
void* wxDynamicLibrary_GetSymbolAorW(TSelf(wxDynamicLibrary) pObject, TClass(wxString) name);
void* wxDynamicLibrary_RawGetSymbol(TSelf(wxDynamicLibrary) pObject, TClass(wxString) name);
TString wxDynamicLibrary_GetPluginsDirectory();
void* wxDynamicLibrary_GetProgramHandle();
void* wxDynamicLibrary_RawLoad(TClass(wxString) libname, int flags);
