#pragma once

#include <wx/access.h>
#include <wx/activityindicator.h>
#include <wx/animate.h>
#include <wx/anybutton.h>
#include <wx/apptrait.h>
#include <wx/artprov.h>
#include <wx/aui/auibar.h>
#include <wx/aui/auibook.h>
#include <wx/aui/dockart.h>
#include <wx/aui/floatpane.h>
#include <wx/aui/framemanager.h>
#include <wx/aui/serializer.h>
#include <wx/aui/tabmdi.h>
#include <wx/bannerwindow.h>
#include <wx/base64.h>
#include <wx/bmpbndl.h>
#include <wx/bmpcbox.h>
#include <wx/calctrl.h>
#include <wx/checklst.h>
#include <wx/choicdlg.h>
#include <wx/choicebk.h>
#include <wx/clipbrd.h>
#include <wx/clrpicker.h>
#include <wx/collheaderctrl.h>
#include <wx/collpane.h>
#include <wx/colordlg.h>
#include <wx/combo.h>
#include <wx/commandlinkbutton.h>
#include <wx/config.h>
#include <wx/creddlg.h>
#include <wx/dataview.h>
#include <wx/datectrl.h>
#include <wx/dcgraph.h>
#include <wx/dirctrl.h>
#include <wx/display.h>
#include <wx/dnd.h>

#include <wx/docmdi.h>
#include <wx/docview.h>
#include <wx/evtloop.h>
#include <wx/filectrl.h>
#include <wx/filedlgcustomize.h>
#include <wx/filepicker.h>
#include <wx/filesys.h>
#include <wx/fontdlg.h>
#include <wx/fontpicker.h>
#include <wx/gbsizer.h>
#include <wx/generic/aboutdlgg.h>
#include <wx/generic/dirctrlg.h>
#include <wx/generic/gridctrl.h>
#include <wx/generic/grideditors.h>
#include <wx/generic/helpext.h>
#include <wx/generic/logg.h>
#include <wx/grid.h>
#include <wx/headerctrl.h>
#include <wx/html/helpctrl.h>
#include <wx/html/helpdata.h>
#include <wx/html/helpwnd.h>
#include <wx/html/htmlwin.h>
#include <wx/html/htmprint.h>
#include <wx/htmllbox.h>
#include <wx/iconloc.h>
#include <wx/image.h>
#include <wx/imaggif.h>
#include <wx/imagjpeg.h>
#include <wx/imaglist.h>
#include <wx/imagpng.h>
#include <wx/infobar.h>
#include <wx/laywin.h>
#include <wx/listbook.h>
#include <wx/listctrl.h>
#include <wx/log.h>
#include <wx/minifram.h>
#include <wx/mstream.h>
#include <wx/nonownedwnd.h>
#include <wx/notebook.h>
#include <wx/notifmsg.h>
#include <wx/numdlg.h>
#include <wx/odcombo.h>
#include <wx/persist.h>
#include <wx/persist/window.h>
#include <wx/platinfo.h>
#include <wx/popupwin.h>
#include <wx/preferences.h>
#include <wx/print.h>
#include <wx/propdlg.h>
#include <wx/propgrid/advprops.h>
#include <wx/propgrid/editors.h>
#include <wx/propgrid/manager.h>
#include <wx/propgrid/propgridiface.h>
#include <wx/propgrid/propgridpagestate.h>
#include <wx/propgrid/props.h>
#include <wx/rearrangectrl.h>
#include <wx/ribbon/art.h>
#include <wx/ribbon/bar.h>
#include <wx/ribbon/buttonbar.h>
#include <wx/ribbon/control.h>
#include <wx/ribbon/gallery.h>
#include <wx/ribbon/page.h>
#include <wx/ribbon/panel.h>
#include <wx/ribbon/toolbar.h>
#include <wx/richtext/richtextbuffer.h>
#include <wx/richtext/richtextctrl.h>
#include <wx/richtext/richtextformatdlg.h>
#include <wx/richtext/richtexthtml.h>
#include <wx/richtext/richtextimagedlg.h>
#include <wx/richtext/richtextprint.h>
#include <wx/richtext/richtextstyledlg.h>
#include <wx/richtext/richtextstyles.h>
#include <wx/richtext/richtextsymboldlg.h>
#include <wx/richtext/richtextxml.h>
#include <wx/richtooltip.h>
#include <wx/sashwin.h>
#include <wx/sckipc.h>
#include <wx/secretstore.h>
#include <wx/simplebook.h>
#include <wx/sizer.h>
#include <wx/socket.h>
#include <wx/sound.h>
#include <wx/spinctrl.h>
#include <wx/splash.h>
#include <wx/splitter.h>
#include <wx/srchctrl.h>
#include <wx/statline.h>
#include <wx/strconv.h>
#include <wx/taskbarbutton.h>
#include <wx/textdlg.h>
#include <wx/timectrl.h>
#include <wx/toolbook.h>
#include <wx/tooltip.h>
#include <wx/treebook.h>
#include <wx/treectrl.h>
#include <wx/treelist.h>
#include <wx/uiaction.h>
#include <wx/valnum.h>
#include <wx/vlbox.h>
#include <wx/vscroll.h>
#include <wx/webview.h>
#include <wx/wizard.h>
#include <wx/wrapsizer.h>
#include <wx/wx.h>
#include <wx/xml/xml.h>
#include <wx/zstream.h>

#include "kwx_msw_aliases.h"

#if !wxCHECK_VERSION(3, 3, 2)
    #error "This code requires wxWidgets 3.3.2 or later"
#endif

#if !wxUSE_UNICODE_UTF8
    #error "This code requires wxWidgets built with UTF-8 Unicode support"
#endif

#include "kwx_def.h"

// kwxHookResult, the scratch slot every value-returning hook override fills; the classes below
// (kwxConnection) and the helper headers at the bottom of this file use it.
#include "kwx_helper_hooks.h"

#define MAKE_EVENT_WRAPPER(evt)      \
    WXFFI_EXPORT(int, exp_wx##evt)() \
    {                                \
        return (int) wx##evt;        \
    }
#define MAKE_EVT_WRAPPER(evt)          \
    WXFFI_EXPORT(int, exp_EVT_##evt)() \
    {                                  \
        return (int) wx##evt;          \
    }
// Must export the same symbol name as MAKE_EVENT_WRAPPER: the generated constants
// table calls exp_wxEVT_xxx unconditionally, so a build where the feature is
// disabled would otherwise fail to link.
#define MAKE_UNDEF_EVENT_WRAPPER(evt) \
    WXFFI_EXPORT(int, exp_wx##evt)()  \
    {                                 \
        return (int) wxEVT_NULL;      \
    }

extern "C"
{
    typedef void (*ClosureFun)(void* closureFun, void* data, void* event);

    typedef bool (*AppInitFunc)(void);

    typedef void (*kwxFunc)(void* pObject, void* event);
    typedef int (*TextDropFunc)(void* pObject, long x, long y, void* text);
    typedef int (*FileDropFunc)(void* pObject, long x, long y, void* files, int count);
    typedef void (*DragZeroFunc)(void* pObject);
    typedef int (*DragTwoFunc)(void* pObject, long x, long y);
    typedef int (*DragThreeFunc)(void* pObject, long x, long y, int def);

    // Uniform three-argument hook shape. The TypeScript runtime owns exactly one
    // thunk of this form, so every hook a scripted subclass must install is
    // republished in this shape. Integers travel as (void*)(intptr_t)value.
    typedef void (*DragWithDataFunc)(void* data, void* arg1, void* arg2);

    typedef void* (*TGetText)(void* pObject, void* text);

    typedef int (*DataGetDataSize)(void* pObject);
    typedef int (*DataGetDataHere)(void* pObject, void* buffer);
    typedef int (*DataSetData)(void* pObject, int size, const void* buffer);

    typedef int (*ValidateFunc)(void* pObject);

    typedef int (*TCPAdviseFunc)(void* pObject, void* topic, void* item, void* data, int size,
                                 int format);
    typedef int (*TCPExecuteFunc)(void* pObject, void* topic, void* data, int size, int format);
    typedef char* (*TCPRequestFunc)(void* pObject, void* topic, void* item, void* size, int format);
    typedef int (*TCPPokeFunc)(void* pObject, void* topic, void* item, void* data, int size,
                               int format);
    typedef int (*TCPStartAdviseFunc)(void* pObject, void* topic, void* item);
    typedef int (*TCPStopAdviseFunc)(void* pObject, void* topic, void* item);
    typedef void* (*TCPOnConnection)(void* pObject, void* count);
    typedef int (*TCPOnDisconnect)(void* pObject);

    typedef int (*PrintBeginDocument)(void* pObject, int start, int endVal);
    typedef void (*PrintCommon)(void* pObject);
    typedef int (*PrintBeginPage)(void* pObject, int page);
    typedef void (*PrintPageInfo)(void* pObject, int* minVal, int* maxVal, int* from, int* to);

    typedef int (*PreviewFrameFunc)(void* pObject);

    typedef int (*TreeCompareFunc)(void* pObject, void* item1, void* item2);
}

// Miscellaneous helper functions

// Copies the contents of a wxString to a buffer and returns the length of the
// string
int copyStrToBuf(void* dst, wxString& src);

/*
    A Closure is used to call foreign functions. They are closures
    because they don't just contain a function pointer but also some
    local data supplied at creation time. The closures are reference counted
    by 'Callbacks'. Each event handler uses callbacks to react to primitive
    events like EVT_LEFT_CLICK and EVT_MOTION. These callbacks invoke the
    corresponding closure. Due to reference counting, a single closure can
    handle a range of events.

    m_refcount counts the live wxCallback bindings.

    UNOWNED -- wxClosure_Create() returns a port-owned handle.  Dropping the last
    binding delivers the null-event notification (m_fun(m_fun, m_data, nullptr))
    and then PARKS the handle in KwxClosureRegistry (src/kwx_wrapper.cpp) so the
    port may bind it again later.  The null event is the only signal a port gets
    that the owning wxEvtHandler has been destroyed.

    OWNED -- a closure created with wxClosure_CreateOwned(), or any closure passed
    to wxEvtHandler_BindOwned()/wxEvtHandler_ConnectOwned(), delivers the
    null-event notification FIRST and then deletes itself inside DecRef() when
    its refcount reaches 0 (it is never parked, never handed to the registry).
    The order is part of the contract: ports reclaim their own data inside the
    null-event branch, so the notification must arrive before the free.

    Deleting a closure that still has live bindings is a use-after-free; call
    wxObject_Delete only on an unbound, unowned closure.  That call is legal now
    because wxClosure derives from wxObject.
*/
class wxClosure : public wxObject
{
protected:
    int m_refcount;    // live wxCallback bindings
    bool m_notified;   // null-event notification sent for this binding group
    bool m_parked;     // currently in the idle list (see KwxClosureRegistry)
    bool m_owned;      // deletes itself at refcount 0 instead of parking
    ClosureFun m_fun;  // the foreign function to call
    void* m_data;      // the associated data, passed along with the function call

    // Sends the null-event notification once per group of bindings.
    void NotifyDestroyed();

public:
    wxClosure(ClosureFun fun, void* data, bool owned = false);
    ~wxClosure();

    // Marks the handle owned.  wxEvtHandler_BindOwned()/ConnectOwned() set it
    // before the first binding so a closure made by wxClosure_Create() can also
    // take the owned, self-deleting path.
    void SetOwned() { m_owned = true; }

    virtual void IncRef();
    virtual void DecRef();

    virtual void Invoke(wxEvent* event);
    virtual void* GetData();
};

class wxCallback : public wxObject
{
private:
    wxClosure* m_closure;  // the closure to invoke
public:
    wxCallback(wxClosure* closure);
    ~wxCallback();

    void Invoke(wxEvent* event);
    wxClosure* GetClosure();
};

/*
    kwxEventHandler provides a generic event routing mechanism for all
    language ports. Its HandleEvent method extracts the wxCallback from
    the event's user data and invokes the associated closure. This is
    used by wxEvtHandler_Connect/Disconnect so that language ports never
    need direct access to wxClosure/wxCallback classes.
*/
class kwxEventHandler : public wxEvtHandler
{
public:
    void HandleEvent(wxEvent& evt);
};

class kwxDataObject : public wxObject
{
public:
    kwxDataObject(void* data) : wxObject() { data = data; };
    void* data;
};

// Bookkeeping shared by kwxDropTarget, kwxTextDropTarget and kwxFileDropTarget for
// the uniform …WithData hook form. One instance per helper object; there is one
// data token per hook, and `result` is what the Set<Hook>Result exports publish.
struct kwxDropHook
{
    DragWithDataFunc fn = nullptr;
    void* data = nullptr;
};

struct kwxDropHookState
{
    kwxDropHook on_data, on_drop, on_enter, on_drag_over, on_leave, on_drop_text, on_drop_files;
    int result = 0;  // published by Set<Hook>Result
    int x = 0, y = 0, def = 0;

    wxString text;        // in-flight copy for GetDropText
    wxArrayString files;  // in-flight copy for GetDropFiles

    // Drag-result hooks default to the incoming wxDragResult so a hook that
    // publishes nothing behaves like the base class.
    void BeginDrag(int pos_x, int pos_y, int drag_def)
    {
        x = pos_x;
        y = pos_y;
        def = drag_def;
        result = drag_def;
    }

    // bool-returning hooks default to "not handled".
    void BeginBool(int pos_x, int pos_y)
    {
        x = pos_x;
        y = pos_y;
        result = 0;
    }
};

class kwxDropTarget : public wxDropTarget
{
private:
    DragThreeFunc on_data_func;
    DragTwoFunc on_drop_func;
    DragThreeFunc on_enter_func;
    DragThreeFunc on_drag_func;
    DragZeroFunc on_leave_func;
    void* obj;
    kwxDropHookState m_drop_hook;

public:
    kwxDropTarget(void* pObject) : wxDropTarget()
    {
        on_data_func = nullptr;
        on_drop_func = nullptr;
        on_enter_func = nullptr;
        on_drag_func = nullptr;
        on_leave_func = nullptr;
        obj = pObject;
    };
    wxDragResult OnData(wxCoord x, wxCoord y, wxDragResult def);
    bool OnDrop(wxCoord x, wxCoord y);
    wxDragResult OnEnter(wxCoord x, wxCoord y, wxDragResult def);
    wxDragResult OnDragOver(wxCoord x, wxCoord y, wxDragResult def);
    void OnLeave();

    void SetOnData(DragThreeFunc pFunction) { on_data_func = pFunction; };
    void SetOnDrop(DragTwoFunc pFunction) { on_drop_func = pFunction; };
    void SetOnEnter(DragThreeFunc pFunction) { on_enter_func = pFunction; };
    void SetOnDragOver(DragThreeFunc pFunction) { on_drag_func = pFunction; };
    void SetOnLeave(DragZeroFunc pFunction) { on_leave_func = pFunction; };

    // Uniform …WithData hook form (see kwxDropHookState above).
    void SetOnDataWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_data.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_data.data = data;
    }
    void SetOnDropWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_drop.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_drop.data = data;
    }
    void SetOnEnterWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_enter.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_enter.data = data;
    }
    void SetOnDragOverWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_drag_over.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_drag_over.data = data;
    }
    void SetOnLeaveWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_leave.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_leave.data = data;
    }

    void SetDataResult(int result) { m_drop_hook.result = result; }
    void SetDropResult(int result) { m_drop_hook.result = result; }
    void SetEnterResult(int result) { m_drop_hook.result = result; }
    void SetDragOverResult(int result) { m_drop_hook.result = result; }

    int GetDropResult() const { return m_drop_hook.result; }
};

class kwxDragDataObject : public wxDataObjectSimple
{
private:
    void* obj;
    DataGetDataSize OnGetDataSize;
    DataGetDataHere OnGetDataHere;
    DataSetData OnSetData;

public:
    kwxDragDataObject(void* pObject, const wxString& format, DataGetDataSize fnGetDataSize,
                      DataGetDataHere fnGetDataHere, DataSetData fnSetData) :
        wxDataObjectSimple(format)
    {
        obj = pObject;
        OnGetDataSize = fnGetDataSize;
        OnGetDataHere = fnGetDataHere;
        OnSetData = fnSetData;
    }
    size_t GetDataSize() const { return (size_t) OnGetDataSize(obj); }
    bool GetDataHere(void* buf) const { return OnGetDataHere(obj, buf) != 0; }
    bool SetData(size_t len, const void* buf) { return OnSetData(obj, (int) len, buf) != 0; }
};

class kwxTextDropTarget : public wxTextDropTarget
{
private:
    DragThreeFunc on_data_func;
    DragTwoFunc on_drop_func;
    DragThreeFunc on_enter_func;
    DragThreeFunc on_drag_func;
    DragZeroFunc on_leave_func;
    TextDropFunc func;
    void* obj;
    kwxDropHookState m_drop_hook;

public:
    kwxTextDropTarget(void* pObject, TextDropFunc pFunction) : wxTextDropTarget()
    {
        on_data_func = nullptr;
        on_drop_func = nullptr;
        on_enter_func = nullptr;
        on_drag_func = nullptr;
        on_leave_func = nullptr;
        func = pFunction;
        obj = pObject;
    };

    virtual bool OnDropText(wxCoord x, wxCoord y, const wxString& text);

    wxDragResult OnData(wxCoord x, wxCoord y, wxDragResult def);
    bool OnDrop(wxCoord x, wxCoord y);
    wxDragResult OnEnter(wxCoord x, wxCoord y, wxDragResult def);
    wxDragResult OnDragOver(wxCoord x, wxCoord y, wxDragResult def);
    void OnLeave();

    void SetOnData(DragThreeFunc pFunction) { on_data_func = pFunction; };
    void SetOnDrop(DragTwoFunc pFunction) { on_drop_func = pFunction; };
    void SetOnEnter(DragThreeFunc pFunction) { on_enter_func = pFunction; };
    void SetOnDragOver(DragThreeFunc pFunction) { on_drag_func = pFunction; };
    void SetOnLeave(DragZeroFunc pFunction) { on_leave_func = pFunction; };

    // Uniform …WithData hook form (see kwxDropHookState above).
    void SetOnDataWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_data.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_data.data = data;
    }
    void SetOnDropWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_drop.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_drop.data = data;
    }
    void SetOnEnterWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_enter.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_enter.data = data;
    }
    void SetOnDragOverWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_drag_over.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_drag_over.data = data;
    }
    void SetOnLeaveWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_leave.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_leave.data = data;
    }
    void SetOnDropTextWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_drop_text.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_drop_text.data = data;
    }

    void SetDataResult(int result) { m_drop_hook.result = result; }
    void SetDropResult(int result) { m_drop_hook.result = result; }
    void SetEnterResult(int result) { m_drop_hook.result = result; }
    void SetDragOverResult(int result) { m_drop_hook.result = result; }
    void SetDropTextResult(int result) { m_drop_hook.result = result; }

    int GetDropResult() const { return m_drop_hook.result; }
    const wxString& GetDropText() const { return m_drop_hook.text; }
};

class kwxFileDropTarget : public wxFileDropTarget
{
private:
    DragThreeFunc on_data_func;
    DragTwoFunc on_drop_func;
    DragThreeFunc on_enter_func;
    DragThreeFunc on_drag_func;
    DragZeroFunc on_leave_func;
    FileDropFunc func;
    void* obj;
    kwxDropHookState m_drop_hook;

public:
    kwxFileDropTarget(void* pObject, FileDropFunc pFunction) : wxFileDropTarget()
    {
        on_data_func = nullptr;
        on_drop_func = nullptr;
        on_enter_func = nullptr;
        on_drag_func = nullptr;
        on_leave_func = nullptr;
        func = pFunction;
        obj = pObject;
    };

    virtual bool OnDropFiles(wxCoord x, wxCoord y, const wxArrayString& filenames);

    wxDragResult OnData(wxCoord x, wxCoord y, wxDragResult def);
    bool OnDrop(wxCoord x, wxCoord y);
    wxDragResult OnEnter(wxCoord x, wxCoord y, wxDragResult def);
    wxDragResult OnDragOver(wxCoord x, wxCoord y, wxDragResult def);
    void OnLeave();

    void SetOnData(DragThreeFunc pFunction) { on_data_func = pFunction; };
    void SetOnDrop(DragTwoFunc pFunction) { on_drop_func = pFunction; };
    void SetOnEnter(DragThreeFunc pFunction) { on_enter_func = pFunction; };
    void SetOnDragOver(DragThreeFunc pFunction) { on_drag_func = pFunction; };
    void SetOnLeave(DragZeroFunc pFunction) { on_leave_func = pFunction; };

    // Uniform …WithData hook form (see kwxDropHookState above).
    void SetOnDataWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_data.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_data.data = data;
    }
    void SetOnDropWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_drop.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_drop.data = data;
    }
    void SetOnEnterWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_enter.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_enter.data = data;
    }
    void SetOnDragOverWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_drag_over.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_drag_over.data = data;
    }
    void SetOnLeaveWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_leave.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_leave.data = data;
    }
    void SetOnDropFilesWithData(void* pFunction, void* data)
    {
        m_drop_hook.on_drop_files.fn = (DragWithDataFunc) pFunction;
        m_drop_hook.on_drop_files.data = data;
    }

    void SetDataResult(int result) { m_drop_hook.result = result; }
    void SetDropResult(int result) { m_drop_hook.result = result; }
    void SetEnterResult(int result) { m_drop_hook.result = result; }
    void SetDragOverResult(int result) { m_drop_hook.result = result; }
    void SetDropFilesResult(int result) { m_drop_hook.result = result; }

    int GetDropResult() const { return m_drop_hook.result; }
    const wxArrayString& GetDropFiles() const { return m_drop_hook.files; }
};

class kwxTextValidator : public wxTextValidator
{
public:
    kwxTextValidator(void* pObject, void* pFunction, void* text, long style) :
        wxTextValidator(style, &buf)
    {
        obj = pObject;
        fnc = (ValidateFunc) pFunction;
        buf = (const char*) text;
    };

    kwxTextValidator(const kwxTextValidator& other)
    {
        Copy(other);
        obj = other.obj;
        fnc = other.fnc;
        buf = other.buf;
    };

    virtual wxObject* Clone(void) const { return new kwxTextValidator(*this); }
    virtual bool Validate(wxWindow* parent);

private:
    wxString buf;
    void* obj;
    ValidateFunc fnc;
};

class kwxConnection : public wxTCPConnection
{
private:
    TCPAdviseFunc DoOnAdvise;
    TCPExecuteFunc DoOnExecute;
    TCPRequestFunc DoOnRequest;
    TCPPokeFunc DoOnPoke;
    TCPStartAdviseFunc DoOnStartAdvise;
    TCPStopAdviseFunc DoOnStopAdvise;
    TCPOnDisconnect DoOnDisconnect;
    void* kwxObject;
    // Scratch slot the SetHookResult publisher fills; see kwxAppConsole.
    mutable kwxHookResult m_hook_result;

public:
    kwxConnection() : wxTCPConnection()
    {
        DoOnAdvise = nullptr;
        DoOnExecute = nullptr;
        DoOnRequest = nullptr;
        DoOnPoke = nullptr;
        DoOnStartAdvise = nullptr;
        DoOnStopAdvise = nullptr;
        DoOnDisconnect = nullptr;
        kwxObject = nullptr;
    }

    kwxConnection(char* buffer, int size) : wxTCPConnection(buffer, size)
    {
        DoOnAdvise = nullptr;
        DoOnExecute = nullptr;
        DoOnRequest = nullptr;
        DoOnPoke = nullptr;
        DoOnStartAdvise = nullptr;
        DoOnStopAdvise = nullptr;
        DoOnDisconnect = nullptr;
        kwxObject = nullptr;
    }

    void SetOnAdvise(void* pFunction) { DoOnAdvise = (TCPAdviseFunc) pFunction; };
    void SetOnExecute(void* pFunction) { DoOnExecute = (TCPExecuteFunc) pFunction; };
    void SetOnRequest(void* pFunction) { DoOnRequest = (TCPRequestFunc) pFunction; };
    void SetOnPoke(void* pFunction) { DoOnPoke = (TCPPokeFunc) pFunction; };
    void SetOnStartAdvise(void* pFunction) { DoOnStartAdvise = (TCPStartAdviseFunc) pFunction; };
    void SetOnStopAdvise(void* pFunction) { DoOnStopAdvise = (TCPStopAdviseFunc) pFunction; };
    void SetOnDisconnect(void* pFunction) { DoOnDisconnect = (TCPOnDisconnect) pFunction; };
    void SetCallbackObject(void* pObject) { kwxObject = pObject; };

    void SetHookResult(void* result)
    {
        m_hook_result.value = static_cast<std::int64_t>(reinterpret_cast<std::intptr_t>(result));
        m_hook_result.publish = true;
    }

    virtual bool OnExecute(const wxString& topic, char* data, int size, wxIPCFormat format)
    {
        m_hook_result.publish = false;
        m_hook_result.value = 0;
        if (!DoOnExecute)
        {
            return false;
        }
        const int callback_result =
            DoOnExecute(kwxObject, (void*) topic.utf8_string().data(), data, size, (int) format);
        if (m_hook_result.publish)
        {
            return m_hook_result.value != 0;
        }
        return callback_result != 0;
    };

    virtual char* OnRequest(const wxString& topic, const wxString& item, int* size,
                            wxIPCFormat format)
    {
        m_hook_result.publish = false;
        m_hook_result.value = 0;
        if (!DoOnRequest)
        {
            return (char*) nullptr;
        }
        char* const callback_result =
            DoOnRequest(kwxObject, (void*) topic.utf8_string().data(),
                        (void*) item.utf8_string().data(), (void*) size, (int) format);
        if (!m_hook_result.publish)
        {
            return callback_result;
        }
        // The published pointer is borrowed from the callback; the callback's own
        // return value keeps its existing ownership rule.
        return reinterpret_cast<char*>(static_cast<std::intptr_t>(m_hook_result.value));
    };

    virtual bool OnPoke(const wxString& topic, const wxString& item, char* data, int size,
                        wxIPCFormat format)
    {
        m_hook_result.publish = false;
        m_hook_result.value = 0;
        if (!DoOnPoke)
        {
            return false;
        }
        const int callback_result =
            DoOnPoke(kwxObject, (void*) topic.utf8_string().data(),
                     (void*) item.utf8_string().data(), data, size, (int) format);
        if (m_hook_result.publish)
        {
            return m_hook_result.value != 0;
        }
        return callback_result != 0;
    };

    virtual bool OnStartAdvise(const wxString& topic, const wxString& item)
    {
        m_hook_result.publish = false;
        m_hook_result.value = 0;
        if (!DoOnStartAdvise)
        {
            return false;
        }
        const int callback_result = DoOnStartAdvise(kwxObject, (void*) topic.utf8_string().data(),
                                                    (void*) item.utf8_string().data());
        if (m_hook_result.publish)
        {
            return m_hook_result.value != 0;
        }
        return callback_result != 0;
    };

    virtual bool OnStopAdvise(const wxString& topic, const wxString& item)
    {
        m_hook_result.publish = false;
        m_hook_result.value = 0;
        if (!DoOnStopAdvise)
        {
            return false;
        }
        const int callback_result = DoOnStopAdvise(kwxObject, (void*) topic.utf8_string().data(),
                                                   (void*) item.utf8_string().data());
        if (m_hook_result.publish)
        {
            return m_hook_result.value != 0;
        }
        return callback_result != 0;
    };

    virtual bool OnAdvise(const wxString& topic, const wxString& item, char* data, int size,
                          wxIPCFormat format)
    {
        m_hook_result.publish = false;
        m_hook_result.value = 0;
        if (!DoOnAdvise)
        {
            return false;
        }
        const int callback_result =
            DoOnAdvise(kwxObject, (void*) topic.utf8_string().data(),
                       (void*) item.utf8_string().data(), data, size, (int) format);
        if (m_hook_result.publish)
        {
            return m_hook_result.value != 0;
        }
        return callback_result != 0;
    };

    virtual bool OnDisconnect()
    {
        m_hook_result.publish = false;
        m_hook_result.value = 0;
        if (!DoOnDisconnect)
        {
            return wxTCPConnection::OnDisconnect();
        }
        const int callback_result = DoOnDisconnect(kwxObject);
        if (m_hook_result.publish)
        {
            return m_hook_result.value != 0;
        }
        return callback_result != 0;
    };
};

class kwxServer : public wxTCPServer
{
private:
    void* kwxObject;
    TCPOnConnection DoOnConnect;

public:
    kwxServer(void* pObject, void* pFunction) : wxTCPServer()
    {
        kwxObject = pObject;
        DoOnConnect = (TCPOnConnection) pFunction;
    };

    virtual wxConnectionBase* OnAcceptConnection(const wxString& topic)
    {
        kwxConnection* result = new kwxConnection();
        result->SetCallbackObject(DoOnConnect(kwxObject, (void*) result));
        return result;
    };
};

class kwxClient : public wxTCPClient
{
private:
    void* kwxObject;
    TCPOnConnection DoOnConnect;

public:
    kwxClient(void* pObject, void* pFunction) : wxTCPClient()
    {
        kwxObject = pObject;
        DoOnConnect = (TCPOnConnection) pFunction;
    };

    virtual wxConnectionBase* OnMakeConnection()
    {
        kwxConnection* result = new kwxConnection();
        result->SetCallbackObject(DoOnConnect(kwxObject, (void*) result));
        return result;
    };
};

class kwxPrintout : public wxPrintout
{
private:
    void* kwxObject;
    PrintBeginDocument DoOnBeginDocument;
    PrintCommon DoOnEndDocument;
    PrintCommon DoOnBeginPrinting;
    PrintCommon DoOnEndPrinting;
    PrintCommon DoOnPreparePrinting;
    PrintBeginPage DoOnPrintPage;
    PrintBeginPage DoOnHasPage;
    PrintPageInfo DoOnPageInfo;

public:
    kwxPrintout(void* title, void* pObject, void* fnBeginDocument, void* fnEndDocument,
                void* fnBeginPrinting, void* fnEndPrinting, void* fnPreparePrinting,
                void* fnPrintPage, void* fnHasPage, void* fnPageInfo) :
        wxPrintout((const char*) title)
    {
        kwxObject = pObject;
        DoOnBeginDocument = (PrintBeginDocument) fnBeginDocument;
        DoOnEndDocument = (PrintCommon) fnEndDocument;
        DoOnBeginPrinting = (PrintCommon) fnBeginPrinting;
        DoOnEndPrinting = (PrintCommon) fnEndPrinting;
        DoOnPreparePrinting = (PrintCommon) fnPreparePrinting;
        DoOnPrintPage = (PrintBeginPage) fnPrintPage;
        DoOnHasPage = (PrintBeginPage) fnHasPage;
        DoOnPageInfo = (PrintPageInfo) fnPageInfo;
    }

    virtual bool OnBeginDocument(int startPage, int endPage)
    {
        return wxPrintout::OnBeginDocument(startPage, endPage) &&
               (DoOnBeginDocument(kwxObject, startPage, endPage) != 0);
    }

    virtual void OnEndDocument()
    {
        wxPrintout::OnEndDocument();
        DoOnEndDocument(kwxObject);
    }

    virtual void OnBeginPrinting() { DoOnBeginPrinting(kwxObject); }

    virtual void OnEndPrinting() { DoOnEndPrinting(kwxObject); }

    virtual void OnPreparePrinting() { DoOnPreparePrinting(kwxObject); }

    virtual bool OnPrintPage(int page) { return DoOnPrintPage(kwxObject, page) != 0; }

    virtual bool HasPage(int page) { return DoOnHasPage(kwxObject, page) != 0; }

    virtual void GetPageInfo(int* minPage, int* maxPage, int* pageFrom, int* pageTo)
    {
        DoOnPageInfo(kwxObject, minPage, maxPage, pageFrom, pageTo);
    }
};

class kwxPreviewFrame : public wxPreviewFrame
{
private:
    void* kwxObject;
    PreviewFrameFunc DoInitialize;
    PreviewFrameFunc DoCreateCanvas;
    PreviewFrameFunc DoCreateControlBar;

public:
    kwxPreviewFrame(void* pObject, void* init, void* createCanvas, void* createToolbar,
                    void* preview, void* parent, void* title, int x, int y, int width, int height,
                    int style) :
        wxPreviewFrame((wxPrintPreviewBase*) preview, (wxFrame*) parent, (const char*) title,
                       wxPoint(x, y), wxSize(width, height), (long) style)
    {
        kwxObject = pObject;
        DoInitialize = (PreviewFrameFunc) init;
        DoCreateCanvas = (PreviewFrameFunc) createCanvas;
        DoCreateControlBar = (PreviewFrameFunc) createToolbar;
    }

    virtual void Initialize()
    {
        if ((DoInitialize) && DoInitialize(kwxObject))
            return;
        wxPreviewFrame::Initialize();
    }

    virtual void CreateCanvas()
    {
        if ((DoCreateCanvas) && DoCreateCanvas(kwxObject))
            return;
        wxPreviewFrame::CreateCanvas();
    }

    virtual void CreateControlBar()
    {
        if ((DoCreateControlBar) && DoCreateControlBar(kwxObject))
            return;
        wxPreviewFrame::CreateControlBar();
    }

    void SetPreviewCanvas(void* pObject) { m_previewCanvas = (wxPreviewCanvas*) pObject; }

    void SetControlBar(void* pObject) { m_controlBar = (wxPreviewControlBar*) pObject; }

    void SetPrintPreview(void* pObject) { m_printPreview = (wxPrintPreviewBase*) pObject; }

    void* GetPreviewCanvas() { return (void*) m_previewCanvas; }

    wxPreviewControlBar* GetControlBar() { return m_controlBar; }

    void* GetPrintPreview() { return (void*) m_printPreview; }
};

class kwxTreeControl : public wxTreeCtrl
{
    wxDECLARE_DYNAMIC_CLASS(kwxTreeControl);

private:
    TreeCompareFunc compare_func;
    void* kwxObject;

public:
    kwxTreeControl() : wxTreeCtrl()
    {
        kwxObject = nullptr;
        compare_func = nullptr;
    };

    kwxTreeControl(void* pObject, void* compareFunc, wxWindow* parent, wxWindowID id = -1,
                   const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxDefaultSize,
                   long style = wxTR_HAS_BUTTONS | wxTR_LINES_AT_ROOT,
                   const wxValidator& validator = wxDefaultValidator,
                   const wxString& name = "wxTreeCtrl") :
        wxTreeCtrl(parent, id, pos, size, style, validator, name)
    {
        kwxObject = pObject;
        compare_func = (TreeCompareFunc) compareFunc;
    };

    virtual int OnCompareItems(const wxTreeItemId& item1, const wxTreeItemId& item2)
    {
        return kwxObject ? compare_func(kwxObject, (void*) &item1, (void*) &item2) :
                           wxTreeCtrl::OnCompareItems(item1, item2);
    }
};

// Helper classes that depend on the wx headers and declarations above.
#include "kwx_helper_accessible.h"
#include "kwx_helper_combo.h"
#include "kwx_helper_eventfilter.h"
#include "kwx_helper_filedlgcustomize.h"
#include "kwx_helper_thread.h"

// Stock-object ids.  wxPen_CreateFromStock, wxBrush_CreateFromStock,
// wxColour_CreateFromStock and wxFont_CreateFromStock all take one of these
// values, and src/kwx_defs.cpp exports each of them as a *_STOCK_* constant so
// a binding can name the value instead of hard-coding an integer.  One
// definition here keeps the switches and the exported ids from drifting apart.
enum kwxStockPenId
{
    kwxStockPen_Red = 0,
    kwxStockPen_Cyan,
    kwxStockPen_Green,
    kwxStockPen_Black,
    kwxStockPen_White,
    kwxStockPen_Transparent,
    kwxStockPen_BlackDashed,
    kwxStockPen_Grey,
    kwxStockPen_MediumGrey,
    kwxStockPen_LightGrey,
};

enum kwxStockBrushId
{
    kwxStockBrush_Blue = 0,
    kwxStockBrush_Green,
    kwxStockBrush_White,
    kwxStockBrush_Black,
    kwxStockBrush_Grey,
    kwxStockBrush_MediumGrey,
    kwxStockBrush_LightGrey,
    kwxStockBrush_Transparent,
    kwxStockBrush_Cyan,
    kwxStockBrush_Red,
};

enum kwxStockColourId
{
    kwxStockColour_Black = 0,
    kwxStockColour_White,
    kwxStockColour_Red,
    kwxStockColour_Blue,
    kwxStockColour_Green,
    kwxStockColour_Cyan,
    kwxStockColour_LightGrey,
};

enum kwxStockFontId
{
    kwxStockFont_Italic = 0,
    kwxStockFont_Normal,
    kwxStockFont_Small,
    kwxStockFont_Swiss,
};
