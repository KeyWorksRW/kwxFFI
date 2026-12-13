// Base-utility thread, synchronization and dynamic-library wrappers: the kwxThread callback
// subclass, wxSemaphore, wxDynamicLibrary, and the methods missing from the wxMutex,
// wxCriticalSection and wxCondition blocks.
// Licensed under Apache 2.0. This file is not subject to copyright.

#include "kwx_wrapper.h"

#include <wx/dynlib.h>

#include <bit>
#include <cstdint>
#include <memory>
#include <tuple>
#include <unordered_map>

// wxDynamicLibrary has no accessor for the name it was loaded from, so the wrappers remember
// the name of the most recent successful Load() per object. The map is keyed by the object
// pointer and guarded by a critical section because Load() may be called from any thread.
//
// wxCriticalSection is safe as a static global: its constructor does not allocate memory.
static wxCriticalSection s_library_names_crit_section;
static std::unordered_map<const wxDynamicLibrary*, wxString> s_library_names;

static void RememberLibraryName(const wxDynamicLibrary* library, const wxString& library_name)
{
    const wxCriticalSectionLocker locker(s_library_names_crit_section);
    s_library_names[library] = library_name;
}

static wxString LookupLibraryName(const wxDynamicLibrary* library)
{
    const wxCriticalSectionLocker locker(s_library_names_crit_section);
    const std::unordered_map<const wxDynamicLibrary*, wxString>::const_iterator iter =
        s_library_names.find(library);
    if (iter == s_library_names.end())
    {
        return wxString();
    }
    return iter->second;
}

static void ForgetLibraryName(const wxDynamicLibrary* library)
{
    const wxCriticalSectionLocker locker(s_library_names_crit_section);
    std::ignore = s_library_names.erase(library);
}

// ---------------------------------------------------------------------------
// kwxThread
// ---------------------------------------------------------------------------

kwxThread::kwxThread(void* pObject, void* entryFunc, wxThreadKind kind) : wxThread(kind)
{
    m_object = pObject;
    m_entry_func = std::bit_cast<kwxThreadEntryFunc>(entryFunc);
    m_test_destroy_func = nullptr;
    m_on_exit_func = nullptr;
}

wxThread::ExitCode kwxThread::Entry()
{
    if (!m_entry_func)
    {
        return nullptr;
    }
    return m_entry_func(m_object);
}

bool kwxThread::TestDestroy()
{
    // A registered callback decides whether the thread should stop; that is what makes Pause()
    // and Delete() work, because the base implementation only reports a cancellation the thread
    // already observed. Without a callback the wxWidgets default behavior applies.
    m_hook_result.publish = false;
    m_hook_result.value = 0;
    if (!m_test_destroy_func)
    {
        return wxThread::TestDestroy();
    }
    const int callback_result = m_test_destroy_func(m_object);
    if (m_hook_result.publish)
    {
        return m_hook_result.value != 0;
    }
    return callback_result != 0;
}

void kwxThread::OnExit()
{
    if (m_on_exit_func)
    {
        m_on_exit_func(m_object);
    }
}

// ---------------------------------------------------------------------------
// kwxDynamicLibraryList
//
// wxDynamicLibrary::ListLoaded() returns its entries by value in a wxBaseArray, which
// cannot cross the C boundary. The helper owns that array for its whole lifetime and
// lends each entry out, so an entry pointer stays valid until the helper is deleted.
// ---------------------------------------------------------------------------

class kwxDynamicLibraryList
{
private:
    wxDynamicLibraryDetailsArray m_array;

public:
    kwxDynamicLibraryList() : m_array(wxDynamicLibrary::ListLoaded()) {}

    size_t GetCount() const { return m_array.GetCount(); }

    wxDynamicLibraryDetails* GetDetails(size_t index)
    {
        if (index >= m_array.GetCount())
        {
            return nullptr;
        }
        // The array is never modified after construction, so the address stays valid
        // for as long as this object lives.
        return &m_array[index];
    }
};

extern "C"
{
    // -----------------------------------------------------------------------
    // wxThread
    // -----------------------------------------------------------------------

    EXPORT wxThread* wxThread_Create(void* pObject, void* entryFunc, int flags)
    {
        const wxThreadKind kind =
            (flags == wxTHREAD_JOINABLE) ? wxTHREAD_JOINABLE : wxTHREAD_DETACHED;
        return new kwxThread(pObject, entryFunc, kind);
    }

    EXPORT void wxThread_Delete(wxThread* self)
    {
        if (self == nullptr)
        {
            return;
        }

        // Delete() asks the thread to stop and, for a detached thread, also destroys the
        // wxThread object itself. A joinable thread stays owned by the caller and is deleted
        // below.
        const bool is_detached = self->IsDetached();
        std::ignore = self->Delete();
        if (!is_detached)
        {
            delete self;
        }
    }

    EXPORT int wxThread_Start(wxThread* self)
    {
        return static_cast<int>(self->Run());
    }

    EXPORT int wxThread_Run(wxThread* self)
    {
        return static_cast<int>(self->Run());
    }

    EXPORT void* wxThread_Wait(wxThread* self)
    {
        return self->Wait();
    }

    EXPORT int wxThread_Pause(wxThread* self)
    {
        return static_cast<int>(self->Pause());
    }

    EXPORT int wxThread_Resume(wxThread* self)
    {
        return static_cast<int>(self->Resume());
    }

    EXPORT int wxThread_IsAlive(wxThread* self)
    {
        return self->IsAlive();
    }

    EXPORT int wxThread_IsRunning(wxThread* self)
    {
        return self->IsRunning();
    }

    EXPORT int wxThread_TestDestroy(wxThread* self)
    {
        return self->TestDestroy();
    }

    EXPORT uint32_t wxThread_GetId(wxThread* self)
    {
        return static_cast<uint32_t>(self->GetId());
    }

    EXPORT void wxThread_SetPriority(wxThread* self, int priority)
    {
        // Valid values are 0..100; wxWidgets asserts on anything outside that range.
        self->SetPriority(static_cast<unsigned int>(priority));
    }

    EXPORT int wxThread_GetPriority(wxThread* self)
    {
        return static_cast<int>(self->GetPriority());
    }

    EXPORT void wxThread_SetOnTestDestroy(wxThread* self, void* pFunction)
    {
        kwxThread* thread = static_cast<kwxThread*>(self);
        thread->SetOnTestDestroy(pFunction);
    }

    EXPORT void wxThread_SetOnExit(wxThread* self, void* pFunction)
    {
        kwxThread* thread = static_cast<kwxThread*>(self);
        thread->SetOnExit(pFunction);
    }

    EXPORT void wxThread_SetHookResult(wxThread* self, void* result)
    {
        static_cast<kwxThread*>(self)->SetHookResult(result);
    }

    EXPORT int wxThread_SetName(wxThread* self, wxString* name)
    {
        // Only the kwxThread subclass carries the public accessor; a wxThread built elsewhere
        // has no entry callback and is never handed to this export in practice. Returning 0
        // keeps a null receiver from crashing, matching the other guarded exports here.
        if (self == nullptr || name == nullptr)
        {
            return 0;
        }
        return static_cast<kwxThread*>(self)->SetName(*name) ? 1 : 0;
    }

    // -----------------------------------------------------------------------
    // wxSemaphore
    // -----------------------------------------------------------------------

    EXPORT wxSemaphore* wxSemaphore_Create(int initial, int maxCount)
    {
        return new wxSemaphore(initial, maxCount);
    }

    EXPORT void wxSemaphore_Delete(wxSemaphore* self)
    {
        delete self;
    }

    EXPORT int wxSemaphore_Wait(wxSemaphore* self)
    {
        return static_cast<int>(self->Wait());
    }

    EXPORT int wxSemaphore_WaitTimeout(wxSemaphore* self, int milliseconds)
    {
        return static_cast<int>(self->WaitTimeout(static_cast<unsigned long>(milliseconds)));
    }

    EXPORT int wxSemaphore_Post(wxSemaphore* self)
    {
        return static_cast<int>(self->Post());
    }

    // -----------------------------------------------------------------------
    // wxDynamicLibrary
    // -----------------------------------------------------------------------

    EXPORT wxDynamicLibrary* wxDynamicLibrary_Create()
    {
        return new wxDynamicLibrary();
    }

    EXPORT void wxDynamicLibrary_Delete(wxDynamicLibrary* self)
    {
        if (self == nullptr)
        {
            return;
        }
        ForgetLibraryName(self);
        delete self;
    }

    EXPORT int wxDynamicLibrary_Load(wxDynamicLibrary* self, wxString* name, int flags)
    {
        const bool loaded = self->Load(*name, flags);
        if (loaded)
        {
            RememberLibraryName(self, *name);
        }
        return loaded ? 1 : 0;
    }

    EXPORT void wxDynamicLibrary_Unload(wxDynamicLibrary* self)
    {
        self->Unload();
        ForgetLibraryName(self);
    }

    EXPORT int wxDynamicLibrary_IsLoaded(wxDynamicLibrary* self)
    {
        return self->IsLoaded();
    }

    EXPORT int wxDynamicLibrary_HasSymbol(wxDynamicLibrary* self, wxString* name)
    {
        return self->HasSymbol(*name);
    }

    EXPORT void* wxDynamicLibrary_GetSymbol(wxDynamicLibrary* self, wxString* name)
    {
        return self->GetSymbol(*name);
    }

    EXPORT void* wxDynamicLibrary_Detach(wxDynamicLibrary* self)
    {
        return self->Detach();
    }

    EXPORT wxString* wxDynamicLibrary_GetName(wxDynamicLibrary* self)
    {
        return new wxString(LookupLibraryName(self));
    }

    // -----------------------------------------------------------------------
    // wxDynamicLibraryDetails
    // -----------------------------------------------------------------------

    EXPORT wxString* wxDynamicLibraryDetails_GetName(wxDynamicLibraryDetails* self)
    {
        return new wxString(self->GetName());
    }

    EXPORT wxString* wxDynamicLibraryDetails_GetPath(wxDynamicLibraryDetails* self)
    {
        return new wxString(self->GetPath());
    }

    EXPORT wxString* wxDynamicLibraryDetails_GetVersion(wxDynamicLibraryDetails* self)
    {
        return new wxString(self->GetVersion());
    }

    EXPORT void* wxDynamicLibraryDetails_GetAddress(wxDynamicLibraryDetails* self)
    {
        // wxWidgets reports the address and the length together; each getter reads both
        // and returns its own half. A null result means the platform does not report
        // the mapping.
        void* address = nullptr;
        size_t length = 0;
        std::ignore = self->GetAddress(&address, &length);
        return address;
    }

    EXPORT size_t wxDynamicLibraryDetails_GetLength(wxDynamicLibraryDetails* self)
    {
        void* address = nullptr;
        size_t length = 0;
        std::ignore = self->GetAddress(&address, &length);
        return length;
    }

    // -----------------------------------------------------------------------
    // kwxDynamicLibraryList
    // -----------------------------------------------------------------------

    EXPORT kwxDynamicLibraryList* kwxDynamicLibraryList_Create()
    {
        return new kwxDynamicLibraryList();
    }

    EXPORT void kwxDynamicLibraryList_Delete(kwxDynamicLibraryList* self)
    {
        delete self;
    }

    EXPORT size_t kwxDynamicLibraryList_GetCount(kwxDynamicLibraryList* self)
    {
        return self->GetCount();
    }

    EXPORT wxDynamicLibraryDetails* kwxDynamicLibraryList_GetDetails(kwxDynamicLibraryList* self,
                                                                     size_t index)
    {
        return self->GetDetails(index);
    }

    EXPORT kwxDynamicLibraryList* wxDynamicLibrary_ListLoaded()
    {
        return new kwxDynamicLibraryList();
    }

    EXPORT void* wxDynamicLibrary_MSWGetModuleHandle([[maybe_unused]] wxString* name,
                                                     [[maybe_unused]] void* address)
    {
#if defined(__WINDOWS__)
        if (name == nullptr)
        {
            return nullptr;
        }
        return wxDynamicLibrary::MSWGetModuleHandle(*name, address);
#else
        return nullptr;
#endif
    }

    // -----------------------------------------------------------------------
    // wxMutex
    // -----------------------------------------------------------------------

    EXPORT int wxMutex_IsOk(wxMutex* self)
    {
        return self->IsOk();
    }

    EXPORT int wxMutex_LockTimeout(wxMutex* self, int milliseconds)
    {
        return static_cast<int>(self->LockTimeout(static_cast<unsigned long>(milliseconds)));
    }

    // -----------------------------------------------------------------------
    // wxCriticalSection
    // -----------------------------------------------------------------------

    EXPORT int wxCriticalSection_TryEnter(wxCriticalSection* self)
    {
        return self->TryEnter();
    }

    // -----------------------------------------------------------------------
    // wxCondition
    // -----------------------------------------------------------------------

    EXPORT int wxCondition_IsOk(wxCondition* self)
    {
        return self->IsOk();
    }

    EXPORT int wxCondition_WaitTimeout(wxCondition* self, int milliseconds)
    {
        return static_cast<int>(self->WaitTimeout(static_cast<unsigned long>(milliseconds)));
    }

    // ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
    EXPORT int wxThread_GetCPUCount()
    {
        return wxThread::GetCPUCount();
    }

    EXPORT int wxThread_GetCurrentId()
    {
        return (int) wxThread::GetCurrentId();
    }

    EXPORT int wxThread_GetMainId()
    {
        return (int) wxThread::GetMainId();
    }

    EXPORT int wxThread_IsPaused(void* pObject)
    {
        return ((wxThread*) pObject)->IsPaused();
    }

    EXPORT void wxThread_Sleep(unsigned long milliseconds)
    {
        wxThread::Sleep(milliseconds);
    }
    // ---- Phase 6 residual wave R8a -----------------------------------------

    EXPORT int wxThread_GetKind(wxThread* self)
    {
        return self == nullptr ? 0 : static_cast<int>(self->GetKind());
    }

    EXPORT int wxThread_IsDetached(wxThread* self)
    {
        return self != nullptr && self->IsDetached();
    }

    EXPORT int wxThread_Kill(wxThread* self)
    {
        return self == nullptr ? 0 : static_cast<int>(self->Kill());
    }

    EXPORT void* wxThread_MSWGetHandle(wxThread* self)
    {
#if defined(__WXMSW__)
        return self == nullptr ? nullptr : static_cast<void*>(self->MSWGetHandle());
#else
        std::ignore = self;
        return nullptr;
#endif
    }

    EXPORT int wxThread_IsMain()
    {
        return wxThread::IsMain() ? 1 : 0;
    }

    EXPORT int wxThread_SetConcurrency(size_t level)
    {
        return wxThread::SetConcurrency(level) ? 1 : 0;
    }

    EXPORT int wxThread_SetNameForCurrent(wxString* name)
    {
        return (name != nullptr && wxThread::SetNameForCurrent(*name)) ? 1 : 0;
    }

    EXPORT wxThread* wxThread_This()
    {
        return wxThread::This();
    }

    EXPORT void wxThread_Yield()
    {
        wxThread::Yield();
    }

    EXPORT int wxSemaphore_IsOk(wxSemaphore* self)
    {
        return self != nullptr && self->IsOk();
    }

    EXPORT int wxSemaphore_TryWait(wxSemaphore* self)
    {
        return self == nullptr ? 0 : static_cast<int>(self->TryWait());
    }

    EXPORT wxDynamicLibrary* wxDynamicLibrary_CreateFromName(wxString* libname, int flags)
    {
        if (libname == nullptr)
        {
            return nullptr;
        }
        std::unique_ptr<wxDynamicLibrary> library =
            std::make_unique<wxDynamicLibrary>(*libname, flags);
        if (library->IsLoaded())
        {
            RememberLibraryName(library.get(), *libname);
        }
        return library.release();
    }

    EXPORT void* wxDynamicLibrary_GetByOrdinal(wxDynamicLibrary* self, int ordinal)
    {
        return self == nullptr ? nullptr : self->GetByOrdinal(ordinal);
    }

    EXPORT void* wxDynamicLibrary_GetLibHandle(wxDynamicLibrary* self)
    {
        return self == nullptr ? nullptr : static_cast<void*>(self->GetLibHandle());
    }

    EXPORT void* wxDynamicLibrary_GetSymbolAorW(wxDynamicLibrary* self, wxString* name)
    {
        return (self == nullptr || name == nullptr) ? nullptr : self->GetSymbolAorW(*name);
    }

    EXPORT void* wxDynamicLibrary_RawGetSymbol(wxDynamicLibrary* self, wxString* name)
    {
        return (self == nullptr || name == nullptr) ? nullptr : self->RawGetSymbol(*name);
    }

    EXPORT char* wxDynamicLibrary_GetPluginsDirectory()
    {
        return ::wxStrdup(wxDynamicLibrary::GetPluginsDirectory().utf8_str());
    }

    EXPORT void* wxDynamicLibrary_GetProgramHandle()
    {
        return static_cast<void*>(wxDynamicLibrary::GetProgramHandle());
    }

    EXPORT void* wxDynamicLibrary_RawLoad(wxString* libname, int flags)
    {
        return libname == nullptr ? nullptr :
                                    static_cast<void*>(wxDynamicLibrary::RawLoad(*libname, flags));
    }
}
